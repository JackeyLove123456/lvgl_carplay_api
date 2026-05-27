/*
 * Ubuntu 端 TCP 音乐播放服务端程序（线程版本）
 * 
 * 功能说明：
 * - 使用 pthread 多线程处理客户端连接
 * - 监听 TCP 端口 8888，接收开发板发送的音乐播放命令
 * - 使用 mplayer 的 Slave 模式控制音乐播放
 * - 通过 FIFO 管道与 mplayer 进程通信
 * - 支持多客户端并发连接（通过互斥锁保护共享资源）
 * 
 * 支持的命令格式：
 * - PLAY:<url>    - 播放指定 URL 的音乐
 * - PAUSE         - 暂停播放
 * - RESUME        - 继续播放
 * - STOP          - 停止播放
 * - NEXT          - 播放下一首
 * - PREV          - 播放上一首
 * - SEEK:<秒数>   - 快进到指定时间
 * - ADD:<url>     - 添加歌曲到播放列表
 * - CLEAR         - 清空播放列表
 * - PLAY_INDEX:<索引> - 播放指定索引的歌曲
 * 
 * 编译命令: gcc -o music_server music_server.c -lpthread
 * 运行命令: ./music_server
 */

#include <stdio.h>      // 标准输入输出
#include <stdlib.h>     // 标准库函数（malloc, exit等）
#include <string.h>     // 字符串处理函数
#include <unistd.h>     // Unix标准函数（fork, pipe等）
#include <signal.h>     // 信号处理
#include <sys/socket.h> // socket编程
#include <netinet/in.h> // 网络地址结构
#include <arpa/inet.h>  // IP地址转换
#include <sys/wait.h>   // 等待子进程
#include <pthread.h>    // 线程支持

// 监听端口号（开发板需连接此端口）
#define PORT 8888
// 缓冲区大小（接收命令用）
#define BUFFER_SIZE 4096

// ==================== 共享资源与互斥锁 ====================
// mplayer进程管理
static int mplayer_pid = -1;   // mplayer进程ID，-1表示未运行
static FILE *mplayer_fp = NULL; // 管道文件指针

// 播放列表管理
#define MAX_SONGS 100           // 最大歌曲数量
static char song_list[MAX_SONGS][BUFFER_SIZE]; // 歌曲列表（存储URL）
static int song_count = 0;        // 当前歌曲数量
static int current_song = -1;     // 当前播放歌曲索引（-1表示没有播放）

// 互斥锁：保护所有共享资源
static pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;

// 函数声明（按功能分类）
// 音乐播放控制
void stop_mplayer(void);      // 停止mplayer
void play_music(const char *url); // 播放指定URL
void pause_music(void);       // 暂停播放
void resume_music(void);      // 继续播放
void seek_music(int seconds); // 快进/快退到指定秒数
// 播放列表管理
void add_song(const char *url);   // 添加歌曲到列表
void clear_songs(void);           // 清空播放列表
void play_next(void);             // 播放下一首
void play_prev(void);             // 播放上一首
void play_index(int index);       // 播放指定索引的歌曲
// 工具函数
void trim_newline(char *str);     // 去除字符串末尾的换行符
void handle_command(const char *cmd); // 处理接收到的命令
void *handle_client(void *arg);   // 客户端处理线程函数

/**
 * @brief 停止 mplayer 进程并清理资源
 * 
 * 功能：
 * 1. 向 mplayer 进程组发送 SIGKILL 信号强制终止
 * 2. 等待子进程结束释放资源
 * 3. 关闭管道文件指针
 * 4. 删除 FIFO 文件
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void stop_mplayer() {
    // 如果 mplayer 正在运行
    if (mplayer_pid > 0) {
        // 向整个进程组发送 SIGKILL（确保所有子进程都被终止）
        kill(-mplayer_pid, SIGKILL);
        // 等待子进程结束，避免僵尸进程
        waitpid(mplayer_pid, NULL, 0);
        mplayer_pid = -1;
        printf("[服务端] mplayer 已停止\n");
    }
    // 关闭管道文件
    if (mplayer_fp) {
        pclose(mplayer_fp);
        mplayer_fp = NULL;
    }
    // 删除 FIFO 文件（避免下次启动时文件已存在）
    unlink("/tmp/mplayer.fifo");
}

/**
 * @brief 播放指定 URL 的音乐
 * 
 * @param url 音乐播放链接（QQ音乐API返回的直链）
 * 
 * 工作流程：
 * 1. 先停止当前正在播放的音乐
 * 2. 创建 FIFO 管道文件
 * 3. 使用 fork 创建子进程运行 mplayer
 * 4. mplayer 以 Slave 模式启动，通过 FIFO 接收命令
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void play_music(const char *url) {
    printf("[服务端] 播放: %s\n", url);
    
    // 先停止当前播放（如果有的话）
    stop_mplayer();
    
    // 创建 FIFO 文件用于与 mplayer 通信（权限 666）
    system("mkfifo -m 666 /tmp/mplayer.fifo");
    
    // 构建 mplayer 命令
    // -quiet: 安静模式，减少输出
    // -slave: 从模式，通过标准输入接收命令
    // -input file=/tmp/mplayer.fifo: 指定命令输入来源为FIFO
    // -ao alsa: 使用 ALSA 音频输出
    // -user-agent: 设置 User-Agent（模拟QQ音乐客户端）
    char cmd[4096];
    snprintf(cmd, sizeof(cmd),
             "/usr/bin/mplayer \"%s\" -quiet -slave -input file=/tmp/mplayer.fifo -ao alsa -user-agent \"QQMusic\"",
             url);
    
    printf("[服务端] 完整命令: %s\n", cmd);
    
    // 创建子进程运行 mplayer
    pid_t pid = fork();
    if (pid == 0) {
        // 子进程：设置为新进程组的组长
        // 这样可以通过进程组ID终止整个进程树
        setpgid(0, 0);
        // 执行 mplayer 命令
        execl("/bin/sh", "/bin/sh", "-c", cmd, NULL);
        exit(0);
    } else if (pid > 0) {
        // 父进程：保存子进程ID
        mplayer_pid = pid;
        // 设置子进程的进程组
        setpgid(pid, pid);
        printf("[服务端] mplayer 启动成功, pid=%d\n", mplayer_pid);
        // 短暂等待 mplayer 启动完成
        usleep(500000); // 500毫秒
    } else {
        printf("[服务端] fork 失败\n");
    }
}

/**
 * @brief 暂停音乐播放
 * 
 * 使用 mplayer 的 Slave 命令 "pause" 暂停播放
 * 通过 FIFO 管道发送命令
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void pause_music() {
    if (mplayer_pid > 0) {
        // 向 FIFO 写入 pause 命令
        // mplayer 的 pause 命令是切换状态（暂停/继续）
        system("echo \"pause\" > /tmp/mplayer.fifo");
        printf("[服务端] 已暂停\n");
    }
}

/**
 * @brief 继续音乐播放
 * 
 * 注意：mplayer 的 pause 命令是切换状态，所以继续播放也用 pause 命令
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void resume_music() {
    if (mplayer_pid > 0) {
        // 同样使用 pause 命令（mplayer 会自动切换状态）
        system("echo \"pause\" > /tmp/mplayer.fifo");
        printf("[服务端] 继续播放\n");
    }
}

/**
 * @brief 快进到指定时间点
 * 
 * @param seconds 目标时间（秒）
 * 
 * 使用 mplayer 的 seek 命令：seek <seconds> 2
 * 参数 2 表示相对于文件开始位置
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void seek_music(int seconds) {
    if (mplayer_pid > 0) {
        char cmd[128];
        // seek 命令格式: seek <位置> <参考点>
        // 参考点: 0=相对当前位置, 1=相对文件开始, 2=绝对位置
        snprintf(cmd, sizeof(cmd), "echo \"seek %d 2\" > /tmp/mplayer.fifo", seconds);
        system(cmd);
        printf("[服务端] 跳转到 %d 秒\n", seconds);
    }
}

/**
 * @brief 添加歌曲到播放列表
 * 
 * @param url 歌曲播放链接
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void add_song(const char *url) {
    if (song_count < MAX_SONGS) {
        strncpy(song_list[song_count], url, BUFFER_SIZE - 1);
        song_count++;
        printf("[服务端] 添加歌曲: %s\n", url);
        printf("[服务端] 当前列表共 %d 首歌曲\n", song_count);
    } else {
        printf("[服务端] 歌曲列表已满\n");
    }
}

/**
 * @brief 清空播放列表
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void clear_songs() {
    song_count = 0;
    current_song = -1;
    printf("[服务端] 歌曲列表已清空\n");
}

/**
 * @brief 播放下一首歌曲
 * 
 * 循环播放：如果已经是最后一首，跳回第一首
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void play_next() {
    if (song_count == 0) {
        printf("[服务端] 歌曲列表为空\n");
        return;
    }
    // 计算下一首索引（循环）
    if (current_song < song_count - 1) {
        current_song++;
    } else {
        current_song = 0;
    }
    printf("[服务端] 下一首: %d/%d\n", current_song + 1, song_count);
    play_music(song_list[current_song]);
}

/**
 * @brief 播放上一首歌曲
 * 
 * 循环播放：如果已经是第一首，跳回最后一首
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void play_prev() {
    if (song_count == 0) {
        printf("[服务端] 歌曲列表为空\n");
        return;
    }
    // 计算上一首索引（循环）
    if (current_song > 0) {
        current_song--;
    } else {
        current_song = song_count - 1;
    }
    printf("[服务端] 上一首: %d/%d\n", current_song + 1, song_count);
    play_music(song_list[current_song]);
}

/**
 * @brief 播放指定索引的歌曲
 * 
 * @param index 歌曲索引（从0开始）
 * 
 * 注意：调用此函数前需要持有互斥锁
 */
void play_index(int index) {
    if (index >= 0 && index < song_count) {
        current_song = index;
        printf("[服务端] 播放第 %d 首\n", current_song + 1);
        play_music(song_list[current_song]);
    } else {
        printf("[服务端] 无效的歌曲索引\n");
    }
}

/**
 * @brief 去除字符串末尾的换行符和回车符
 * 
 * @param str 要处理的字符串
 */
void trim_newline(char *str) {
    int len = strlen(str);
    // 从末尾向前检查，移除换行符和回车符
    while (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r')) {
        str[len-1] = '\0';
        len--;
    }
}

/**
 * @brief 处理接收到的命令
 * 
 * @param cmd 接收到的命令字符串
 * 
 * 命令格式解析：
 * - PLAY:<url>    - 播放音乐
 * - PAUSE/RESUME  - 暂停/继续
 * - STOP          - 停止
 * - NEXT/PREV     - 上下首
 * - SEEK:<秒数>   - 快进
 * - ADD:<url>     - 添加到列表
 * - CLEAR         - 清空列表
 * - PLAY_INDEX:<索引> - 播放指定歌曲
 */
void handle_command(const char *cmd) {
    char cmd_copy[BUFFER_SIZE];
    strncpy(cmd_copy, cmd, BUFFER_SIZE - 1);
    // 去除末尾换行符（网络传输可能带来）
    trim_newline(cmd_copy);
    
    printf("[服务端] 收到命令: [%s]\n", cmd_copy);
    printf("[服务端] 命令长度: %zu\n", strlen(cmd_copy));
    
    // 加锁保护共享资源
    pthread_mutex_lock(&mutex);
    
    // 根据命令前缀分发处理
    if (strncmp(cmd_copy, "PLAY:", 5) == 0) {
        printf("[服务端] 识别到PLAY命令\n");
        // 提取 URL 部分（跳过 "PLAY:"）
        play_music(cmd_copy + 5);
    } else if (strcmp(cmd_copy, "PAUSE") == 0) {
        printf("[服务端] 识别到PAUSE命令\n");
        pause_music();
    } else if (strcmp(cmd_copy, "RESUME") == 0) {
        printf("[服务端] 识别到RESUME命令\n");
        resume_music();
    } else if (strcmp(cmd_copy, "STOP") == 0) {
        printf("[服务端] 识别到STOP命令\n");
        stop_mplayer();
    } else if (strcmp(cmd_copy, "NEXT") == 0) {
        printf("[服务端] 识别到NEXT命令\n");
        play_next();
    } else if (strcmp(cmd_copy, "PREV") == 0) {
        printf("[服务端] 识别到PREV命令\n");
        play_prev();
    } else if (strncmp(cmd_copy, "SEEK:", 5) == 0) {
        // 提取秒数（跳过 "SEEK:"）
        int seconds = atoi(cmd_copy + 5);
        printf("[服务端] 识别到SEEK命令: %d秒\n", seconds);
        seek_music(seconds);
    } else if (strncmp(cmd_copy, "ADD:", 4) == 0) {
        printf("[服务端] 识别到ADD命令\n");
        // 提取 URL 部分（跳过 "ADD:"）
        add_song(cmd_copy + 4);
    } else if (strcmp(cmd_copy, "CLEAR") == 0) {
        printf("[服务端] 识别到CLEAR命令\n");
        clear_songs();
    } else if (strncmp(cmd_copy, "PLAY_INDEX:", 11) == 0) {
        // 提取索引（跳过 "PLAY_INDEX:"）
        int index = atoi(cmd_copy + 11);
        printf("[服务端] 识别到PLAY_INDEX命令: %d\n", index);
        play_index(index);
    } else {
        printf("[服务端] 未知命令: [%s]\n", cmd_copy);
    }
    
    // 解锁
    pthread_mutex_unlock(&mutex);
}

/**
 * @brief 客户端处理线程函数
 * 
 * 每个客户端连接创建一个独立线程处理
 * 
 * @param arg 客户端socket描述符（需要强制转换为int*）
 * @return NULL
 */
void *handle_client(void *arg) {
    int client_fd = *(int*)arg;
    free(arg);  // 释放传入的动态分配内存
    
    char client_ip[INET_ADDRSTRLEN];
    struct sockaddr_in client_addr;
    socklen_t client_len = sizeof(client_addr);
    
    // 获取客户端IP地址
    getpeername(client_fd, (struct sockaddr*)&client_addr, &client_len);
    inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
    printf("[服务端] 客户端连接: %s:%d (线程ID: %lu)\n", 
           client_ip, ntohs(client_addr.sin_port), (unsigned long)pthread_self());
    
    // 设置socket超时（5秒）
    struct timeval timeout = {5, 0};
    setsockopt(client_fd, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));
    
    char buffer[BUFFER_SIZE];
    int n;
    
    // 循环接收客户端命令（支持多次命令）
    while ((n = recv(client_fd, buffer, BUFFER_SIZE - 1, 0)) > 0) {
        buffer[n] = '\0';  // 添加字符串结束符
        handle_command(buffer);  // 处理命令
    }
    
    printf("[服务端] 客户端断开连接: %s:%d (线程ID: %lu)\n", 
           client_ip, ntohs(client_addr.sin_port), (unsigned long)pthread_self());
    
    // 关闭客户端连接
    close(client_fd);
    
    return NULL;
}

/**
 * @brief 主函数：TCP服务端主循环（线程版本）
 * 
 * 工作流程：
 * 1. 创建 socket
 * 2. 设置 socket 选项（允许端口复用）
 * 3. 绑定端口
 * 4. 监听连接
 * 5. 循环接收客户端连接，为每个连接创建独立线程处理
 */
int main() {
    int server_fd;                       // 服务端socket描述符
    struct sockaddr_in server_addr;     // 服务端地址结构
    
    // 设置 SIGCHLD 信号处理（忽略子进程结束信号）
    // 避免 mplayer 子进程结束后变成僵尸进程
    signal(SIGCHLD, SIG_IGN);
    
    // 1. 创建 TCP socket
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");  // 打印错误信息
        exit(1);           // 退出程序
    }
    
    // 2. 设置 socket 选项：允许地址复用
    // 这样服务器重启时可以立即使用之前的端口
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    // 3. 初始化服务端地址结构
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;         // IPv4
    server_addr.sin_addr.s_addr = INADDR_ANY; // 监听所有网卡
    server_addr.sin_port = htons(PORT);       // 端口号（转换为网络字节序）
    
    // 4. 绑定地址和端口
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    
    // 5. 开始监听（最大等待队列长度为10）
    if (listen(server_fd, 10) < 0) {
        perror("listen");
        exit(1);
    }
    
    printf("[服务端] 音乐播放服务已启动（线程版本），监听端口 %d\n", PORT);
    printf("[服务端] 等待开发板连接...\n");
    
    // 6. 主循环：接收客户端连接并创建线程处理
    while (1) {
        struct sockaddr_in client_addr;     // 客户端地址结构
        socklen_t client_len = sizeof(client_addr);
        
        // 接受客户端连接（阻塞等待）
        int *client_fd = malloc(sizeof(int));
        *client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (*client_fd < 0) {
            perror("accept");
            free(client_fd);
            continue;
        }
        
        // 创建线程处理客户端连接
        pthread_t thread_id;
        if (pthread_create(&thread_id, NULL, handle_client, (void*)client_fd) != 0) {
            perror("pthread_create");
            close(*client_fd);
            free(client_fd);
            continue;
        }
        
        // 设置线程为分离状态，不需要主线程等待
        pthread_detach(thread_id);
    }
    
    // 关闭服务端socket（实际上永远不会执行到这里）
    close(server_fd);
    return 0;
}