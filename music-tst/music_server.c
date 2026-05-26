/*
 * Ubuntu 端 TCP 音乐播放服务端
 * 接收开发板发送的命令并控制 mplayer 播放音乐
 * 
 * 编译: gcc -o music_server music_server.c
 * 运行: ./music_server
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/wait.h>

#define PORT 8888
#define BUFFER_SIZE 4096

static int mplayer_pid = -1;
static FILE *mplayer_fp = NULL;

void stop_mplayer(void);
void play_music(const char *url);
void pause_music(void);
void resume_music(void);
void seek_music(int seconds);
void add_song(const char *url);
void clear_songs(void);
void play_next(void);
void play_prev(void);
void play_index(int index);
void trim_newline(char *str);

void stop_mplayer() {
    if (mplayer_pid > 0) {
        // 向整个进程组发送 SIGKILL 信号
        kill(-mplayer_pid, SIGKILL);
        // 等待子进程结束
        waitpid(mplayer_pid, NULL, 0);
        mplayer_pid = -1;
        printf("[服务端] mplayer 已停止\n");
    }
    if (mplayer_fp) {
        pclose(mplayer_fp);
        mplayer_fp = NULL;
    }
    // 删除 FIFO 文件
    unlink("/tmp/mplayer.fifo");
}

void play_music(const char *url) {
    printf("[服务端] 播放: %s\n", url);
    
    stop_mplayer();
    
    // 创建 FIFO 文件用于与 mplayer 通信
    system("mkfifo -m 666 /tmp/mplayer.fifo");
    
    char cmd[4096];
    snprintf(cmd, sizeof(cmd),
             "/usr/bin/mplayer \"%s\" -quiet -slave -input file=/tmp/mplayer.fifo -ao alsa -user-agent \"QQMusic\"",
             url);
    
    printf("[服务端] 完整命令: %s\n", cmd);
    
    pid_t pid = fork();
    if (pid == 0) {
        // 设置子进程为新进程组的组长
        setpgid(0, 0);
        execl("/bin/sh", "/bin/sh", "-c", cmd, NULL);
        exit(0);
    } else if (pid > 0) {
        mplayer_pid = pid;
        // 给子进程设置进程组
        setpgid(pid, pid);
        printf("[服务端] mplayer 启动成功, pid=%d\n", mplayer_pid);
        // 短暂等待 mplayer 启动
        usleep(500000);
    } else {
        printf("[服务端] fork 失败\n");
    }
}

void pause_music() {
    if (mplayer_pid > 0) {
        // 使用 mplayer slave 命令暂停
        system("echo \"pause\" > /tmp/mplayer.fifo");
        printf("[服务端] 已暂停\n");
    }
}

void resume_music() {
    if (mplayer_pid > 0) {
        // 使用 mplayer slave 命令继续（pause 命令是切换状态）
        system("echo \"pause\" > /tmp/mplayer.fifo");
        printf("[服务端] 继续播放\n");
    }
}

void seek_music(int seconds) {
    if (mplayer_pid > 0) {
        char cmd[128];
        snprintf(cmd, sizeof(cmd), "echo \"seek %d 2\" > /tmp/mplayer.fifo", seconds);
        system(cmd);
        printf("[服务端] 跳转到 %d 秒\n", seconds);
    }
}

#define MAX_SONGS 100
static char song_list[MAX_SONGS][BUFFER_SIZE];
static int song_count = 0;
static int current_song = -1;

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

void clear_songs() {
    song_count = 0;
    current_song = -1;
    printf("[服务端] 歌曲列表已清空\n");
}

void play_next() {
    if (song_count == 0) {
        printf("[服务端] 歌曲列表为空\n");
        return;
    }
    if (current_song < song_count - 1) {
        current_song++;
    } else {
        current_song = 0;
    }
    printf("[服务端] 下一首: %d/%d\n", current_song + 1, song_count);
    play_music(song_list[current_song]);
}

void play_prev() {
    if (song_count == 0) {
        printf("[服务端] 歌曲列表为空\n");
        return;
    }
    if (current_song > 0) {
        current_song--;
    } else {
        current_song = song_count - 1;
    }
    printf("[服务端] 上一首: %d/%d\n", current_song + 1, song_count);
    play_music(song_list[current_song]);
}

void play_index(int index) {
    if (index >= 0 && index < song_count) {
        current_song = index;
        printf("[服务端] 播放第 %d 首\n", current_song + 1);
        play_music(song_list[current_song]);
    } else {
        printf("[服务端] 无效的歌曲索引\n");
    }
}

void trim_newline(char *str) {
    int len = strlen(str);
    while (len > 0 && (str[len-1] == '\n' || str[len-1] == '\r')) {
        str[len-1] = '\0';
        len--;
    }
}

void handle_command(const char *cmd) {
    char cmd_copy[BUFFER_SIZE];
    strncpy(cmd_copy, cmd, BUFFER_SIZE - 1);
    trim_newline(cmd_copy);
    
    printf("[服务端] 收到命令: [%s]\n", cmd_copy);
    printf("[服务端] 命令长度: %zu\n", strlen(cmd_copy));
    
    if (strncmp(cmd_copy, "PLAY:", 5) == 0) {
        printf("[服务端] 识别到PLAY命令\n");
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
        int seconds = atoi(cmd_copy + 5);
        printf("[服务端] 识别到SEEK命令: %d秒\n", seconds);
        seek_music(seconds);
    } else if (strncmp(cmd_copy, "ADD:", 4) == 0) {
        printf("[服务端] 识别到ADD命令\n");
        add_song(cmd_copy + 4);
    } else if (strcmp(cmd_copy, "CLEAR") == 0) {
        printf("[服务端] 识别到CLEAR命令\n");
        clear_songs();
    } else if (strncmp(cmd_copy, "PLAY_INDEX:", 11) == 0) {
        int index = atoi(cmd_copy + 11);
        printf("[服务端] 识别到PLAY_INDEX命令: %d\n", index);
        play_index(index);
    } else {
        printf("[服务端] 未知命令: [%s]\n", cmd_copy);
    }
}

int main() {
    int server_fd, client_fd;
    struct sockaddr_in server_addr, client_addr;
    socklen_t client_len = sizeof(client_addr);
    char buffer[BUFFER_SIZE];
    
    signal(SIGCHLD, SIG_IGN);
    
    server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd < 0) {
        perror("socket");
        exit(1);
    }
    
    int opt = 1;
    setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
    
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port = htons(PORT);
    
    if (bind(server_fd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    
    if (listen(server_fd, 5) < 0) {
        perror("listen");
        exit(1);
    }
    
    printf("[服务端] 音乐播放服务已启动，监听端口 %d\n", PORT);
    printf("[服务端] 等待开发板连接...\n");
    
    while (1) {
        client_fd = accept(server_fd, (struct sockaddr*)&client_addr, &client_len);
        if (client_fd < 0) {
            perror("accept");
            continue;
        }
        
        char client_ip[INET_ADDRSTRLEN];
        inet_ntop(AF_INET, &client_addr.sin_addr, client_ip, sizeof(client_ip));
        printf("[服务端] 客户端连接: %s:%d\n", client_ip, ntohs(client_addr.sin_port));
        
        int n = recv(client_fd, buffer, BUFFER_SIZE - 1, 0);
        if (n > 0) {
            buffer[n] = '\0';
            handle_command(buffer);
        }
        
        close(client_fd);
    }
    
    close(server_fd);
    return 0;
}