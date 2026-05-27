/**
 * @file music.c
 * @brief 音乐播放模块
 * 
 * 本模块实现车载系统的音乐播放功能，包括：
 * - 通过TCP与Ubuntu服务端通信，控制音乐播放
 * - 音乐搜索功能（基于QQ音乐API）
 * - LRC格式歌词解析与显示
 * - 专辑封面获取
 * - 音乐播放控制（播放、暂停、停止、快进、切歌）
 * - LVGL音乐播放界面创建与交互
 */

#include "../include/music.h"
#include "../include/net.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>
#include <signal.h>

// Ubuntu 服务端配置（运行mplayer的服务端）
#define UBUNTU_IP "192.168.60.172"  // Ubuntu服务端IP地址
#define UBUNTU_PORT 8888             // Ubuntu服务端监听端口

/**
 * @brief TCP发送命令给Ubuntu服务端
 * 
 * 建立TCP连接，向Ubuntu服务端发送音乐控制命令（如播放、暂停、下一首等）。
 * 服务端运行mplayer进程处理音乐播放。
 * 
 * @param cmd 命令字符串（如 "PLAY:url"、"PAUSE"、"STOP"、"RESUME"、"SEEK:xx"）
 * @return 成功返回0，失败返回-1
 */
static int send_command_to_ubuntu(const char *cmd) {
    // 创建TCP socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("[TCP] 创建 socket 失败\n");
        return -1;
    }
    
    // 设置服务端地址结构
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(UBUNTU_PORT);
    inet_pton(AF_INET, UBUNTU_IP, &server_addr.sin_addr);
    
    // 设置发送超时（3秒）
    struct timeval timeout = {3, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));
    
    // 连接服务端
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("[TCP] 连接 Ubuntu 失败 (%s:%d)\n", UBUNTU_IP, UBUNTU_PORT);
        close(sockfd);
        return -1;
    }
    
    // 发送命令
    int len = send(sockfd, cmd, strlen(cmd), 0);
    if (len < 0) {
        printf("[TCP] 发送命令失败\n");
        close(sockfd);
        return -1;
    }
    
    printf("[TCP] 发送命令成功: %s\n", cmd);
    close(sockfd);
    return 0;
}

// ==================== 全局UI控件变量 ====================
static lv_obj_t *progress_bar = NULL;      // 播放进度条
static lv_obj_t *current_time_label = NULL; // 当前时间标签
static lv_obj_t *total_time_label = NULL;   // 总时长标签
static lv_obj_t *lyric_label = NULL;        // 当前歌词显示标签
static lv_timer_t *music_timer = NULL;      // 音乐播放定时器（每秒更新进度）
static int mplayer_pid = -1;                // mplayer进程ID（-1表示未运行）
static lv_obj_t *kb = NULL;                 // 虚拟键盘对象

// 当前歌词数据
static lyrics_t *current_lyrics = NULL;

// ==================== 旋转专辑封面相关变量 ====================
#if spin_album_art
static lv_obj_t *album_art_obj = NULL;     // 专辑封面对象
static int album_rotate_angle = 0;         // 旋转角度
static lv_timer_t *rotate_timer = NULL;    // 旋转定时器
#endif

// 搜索相关回调函数声明
static void music_search_ta_event_cb(lv_event_t *e);
static void open_search_cb(lv_event_t *e);

/**
 * @brief 搜索歌曲（精准匹配）
 * 
 * 通过代理服务器搜索QQ音乐，根据歌名和歌手名进行精准匹配，返回songmid。
 * songmid用于后续获取播放链接和歌词。
 * 
 * @param song_name 歌曲名称
 * @param artist 歌手名称
 * @return 成功返回songmid字符串（需要调用方free），失败返回NULL
 */
char* search_song(const char *song_name, const char *artist)
{
    printf("\n【搜索】歌名=%s  歌手=%s\n", song_name, artist);

    // URL编码歌名
    char encoded_name[256];
    url_encode(encoded_name, song_name);

    // 创建TCP连接
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) return NULL;

    // 设置超时（2秒）
    struct timeval timeout;
    timeout.tv_sec = 2;
    timeout.tv_usec = 0;
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (char *)&timeout, sizeof(timeout));
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char *)&timeout, sizeof(timeout));

    // 设置代理服务器地址
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(3300);
    inet_pton(AF_INET, "192.168.60.16", &server_addr.sin_addr);

    // 连接代理服务器
    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        printf("search_song: connect failed\n");
        return NULL;
    }

    // 构建HTTP GET请求
    char req[1024];
    snprintf(req, sizeof(req),
        "GET /search?key=%s HTTP/1.1\r\n"
        "Host: 192.168.60.16\r\n"
        "Connection: close\r\n\r\n",
        encoded_name);

    // 发送请求
    send(sockfd, req, strlen(req), 0);

    // 接收响应
    char recv_buf[4096] = {0};
    int n;
    while ((n = recv(sockfd, recv_buf + strlen(recv_buf), sizeof(recv_buf)-strlen(recv_buf)-1, 0)) > 0);
    close(sockfd);

    // 解析JSON响应，提取歌曲信息
    char *ptr = recv_buf;

    while (1)
    {
        // 按顺序查找字段：albummid → interval → singer → songmid → songname
        char *albummid_str = strstr(ptr, "\"albummid\":\"");
        if (!albummid_str) break;

        char *interval_str = strstr(albummid_str, "\"interval\":");
        if (!interval_str) break;

        char *singer_block = strstr(interval_str, "\"singer\":[");
        if (!singer_block) break;

        char *songmid_str = strstr(singer_block, "\"songmid\":\"");
        if (!songmid_str) break;

        char *songname_str = strstr(songmid_str, "\"songname\":\"");
        if (!songname_str) break;

        ptr = songname_str + 1;

        // 提取 albummid
        char albummid[128] = {0};
        char *am_end = strchr(albummid_str + 12, '"');
        if (am_end) strncpy(albummid, albummid_str + 12, am_end - (albummid_str + 12));

        // 提取 interval（歌曲时长，单位：秒）
        int interval = 0;
        sscanf(interval_str + 11, "%d", &interval);

        // 提取 songmid（歌曲唯一标识）
        char songmid[128] = {0};
        char *m_end = strchr(songmid_str + 11, '"');
        if (m_end) strncpy(songmid, songmid_str + 11, m_end - (songmid_str + 11));

        // 提取 songname（歌曲名称）
        char songname[256] = {0};
        char *n_end = strchr(songname_str + 12, '"');
        if (n_end) strncpy(songname, songname_str + 12, n_end - (songname_str + 12));

        // 提取歌手名
        char singer_name[256] = {0};
        char *name_str = strstr(singer_block, "\"name\":\"");
        if (name_str)
        {
            char *a_end = strchr(name_str + 8, '"');
            if (a_end) strncpy(singer_name, name_str + 8, a_end - (name_str + 8));
        }

        printf("【匹配】歌名：%s\n【匹配】歌手：%s\n【songmid】：%s\n【albummid】：%s\n【时长】：%d秒\n",
               songname, singer_name, songmid, albummid, interval);

        // 精准匹配：歌名和歌手都包含搜索关键词
        if (strstr(songname, song_name) && strstr(singer_name, artist))
        {
            printf("✅ 精准匹配成功！\n");
            char *ret = malloc(strlen(songmid) + 1);
            strcpy(ret, songmid);
            return ret;
        }
    }

    printf("❌ 未找到匹配歌曲\n");
    return NULL;
}

/**
 * @brief 解析LRC格式歌词时间戳
 * 
 * 将LRC歌词中的时间戳（如 "[02:30.50]" 或 "[02:30]"）转换为秒数。
 * 
 * @param time_str 时间戳字符串（格式：[mm:ss.xx] 或 [mm:ss]）
 * @return 转换后的秒数，失败返回-1
 */
static int parse_lrc_time(const char *time_str) {
    int min, sec;
    float fsec;
    
    // 尝试解析格式: [mm:ss.xx]
    if (sscanf(time_str, "[%d:%f]", &min, &fsec) == 2) {
        sec = (int)fsec;
        return min * 60 + sec;
    }
    
    // 尝试解析格式: [mm:ss]
    if (sscanf(time_str, "[%d:%d]", &min, &sec) == 2) {
        return min * 60 + sec;
    }
    
    return -1;
}

/**
 * @brief 获取歌词（修复版）
 * 
 * 通过代理服务器获取QQ音乐歌词，解析LRC格式歌词数据。
 * 修复了Bus error、内存溢出、解析失败等问题。
 * 
 * @param songmid 歌曲唯一标识
 * @return 成功返回歌词结构体指针（需要调用方free），失败返回NULL
 */
lyrics_t* get_lyrics(const char *songmid) {
    // 构建请求路径
    char path[256];
    snprintf(path, sizeof(path), "/lyric?songmid=%s", songmid);
    
    // 发送HTTP请求获取歌词数据
    char *response = http_get_simple("192.168.60.16", 3300, path);
    if (!response) return NULL;

    // 解析JSON响应
    cJSON *root = cJSON_Parse(response);
    if (!root) {
        free(response);
        return NULL;
    }

    // 1. 获取 data 层
    cJSON *data = cJSON_GetObjectItem(root, "data");
    if (!data) {
        cJSON_Delete(root);
        free(response);
        return NULL;
    }

    // 2. 获取 lyric 字段
    cJSON *lrc = cJSON_GetObjectItem(data, "lyric");
    if (!lrc || !cJSON_IsString(lrc)) {
        cJSON_Delete(root);
        free(response);
        return NULL;
    }

    const char *lrc_text = lrc->valuestring;
    if (!lrc_text || strlen(lrc_text) == 0) {
        cJSON_Delete(root);
        free(response);
        return NULL;
    }

    // 3. 初始化歌词结构体
    lyrics_t *lyrics = (lyrics_t*)malloc(sizeof(lyrics_t));
    if (!lyrics) {
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    lyrics->lines = NULL;
    lyrics->count = 0;

    // 4. 安全统计歌词行数（最多1000行，防止死循环）
    const char *ptr = lrc_text;
    int temp_count = 0;
    while ((ptr = strchr(ptr, '[')) != NULL && temp_count < 1000) {
        ptr++;
        temp_count++;
    }

    if (temp_count == 0) {
        free(lyrics);
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    lyrics->count = temp_count;

    // 5. 分配歌词行内存
    lyrics->lines = (lyric_line_t*)malloc(sizeof(lyric_line_t) * lyrics->count);
    if (!lyrics->lines) {
        free(lyrics);
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    memset(lyrics->lines, 0, sizeof(lyric_line_t) * lyrics->count);

    // 6. 安全解析每一行歌词
    ptr = lrc_text;
    int i = 0;
    while ((ptr = strchr(ptr, '[')) != NULL && i < lyrics->count) {
        const char *end_bracket = strchr(ptr, ']');
        if (!end_bracket) break;

        // 安全解析时间戳
        char time_buf[20] = {0};
        int time_len = end_bracket - ptr;
        if (time_len < (int)sizeof(time_buf)) {
            strncpy(time_buf, ptr, time_len);
        }

        int time = parse_lrc_time(time_buf);
        if (time < 0) {
            ptr = end_bracket + 1;
            continue;
        }

        // 安全复制歌词文本（防止溢出）
        const char *text_start = end_bracket + 1;
        const char *text_end = strchr(text_start, '\n');
        int text_len = text_end ? (text_end - text_start) : strlen(text_start);

        // 限制最大长度，防止缓冲区溢出
        if (text_len >= (int)sizeof(lyrics->lines[i].text)) {
            text_len = sizeof(lyrics->lines[i].text) - 1;
        }

        strncpy(lyrics->lines[i].text, text_start, text_len);
        lyrics->lines[i].text[text_len] = '\0';
        lyrics->lines[i].time = time;

        // 去除末尾的 \r 字符
        int len = strlen(lyrics->lines[i].text);
        if (len > 0 && lyrics->lines[i].text[len-1] == '\r') {
            lyrics->lines[i].text[len-1] = '\0';
        }

        printf("解析第 %d 行，时间：%d，文本：%s\n", i, lyrics->lines[i].time, lyrics->lines[i].text);

        i++;
        ptr = end_bracket + 1;
    }

    // 更新实际有效行数
    lyrics->count = i;

    // 清理资源
    cJSON_Delete(root);
    free(response);
    return lyrics;
}

/**
 * @brief 获取专辑封面图片
 * 
 * 通过代理服务器获取QQ音乐专辑封面图片。
 * 
 * @param albummid 专辑唯一标识
 * @return 成功返回图片数据长度，失败返回-1
 */
int get_album_pic(const char *albummid)
{
    if (!albummid || strlen(albummid) == 0) {
        return -1;
    }

    // 通过代理服务器获取图片（避免跨域问题）
    char proxy_path[512];
    snprintf(proxy_path, sizeof(proxy_path), "/proxy?url=https://y.gtimg.cn/music/photo_new/T002R300x300M000%s.jpg", albummid);
    
    char *response = http_get_simple("192.168.60.16", 3300, proxy_path);
    if (!response) {
        return -1;
    }

    int len = strlen(response);
    free(response);
    
    return len;
}

/**
 * @brief 根据播放时间获取当前歌词
 * 
 * 在歌词列表中查找当前播放时间对应的歌词行。
 * 
 * @param lyrics 歌词结构体指针
 * @param current_time 当前播放时间（秒）
 * @return 当前歌词文本，无匹配返回空字符串
 */
const char* get_current_lyric(lyrics_t *lyrics, int current_time) {
    if (!lyrics || lyrics->count == 0) return "";

    // 从后向前遍历，找到第一个时间戳小于等于当前时间的歌词
    for (int i = lyrics->count - 1; i >= 0; i--) {
        if (lyrics->lines[i].time <= current_time) {
            return lyrics->lines[i].text;
        }
    }

    return "";
}

/**
 * @brief 释放歌词内存
 * 
 * 释放歌词结构体及其包含的歌词行数据。
 * 
 * @param lyrics 歌词结构体指针
 */
void free_lyrics(lyrics_t *lyrics) {
    if (lyrics) {
        if (lyrics->lines) {
            free(lyrics->lines);
        }
        free(lyrics);
    }
}

/**
 * @brief 获取歌曲播放链接
 * 
 * 通过代理服务器调用QQ音乐API获取歌曲播放链接。
 * 支持多种API响应格式，兼容不同版本的返回数据结构。
 * 
 * @param songmid 歌曲唯一标识
 * @return 成功返回播放链接字符串（需要调用方free），失败返回NULL
 */
char* get_song_url(const char *songmid) {
#if USE_MPLAYER
    if (!songmid || strlen(songmid) == 0) {
        printf("[音乐] songmid 为空\n");
        return NULL;
    }
    
    // 构建请求路径
    char path[256];
    snprintf(path, sizeof(path), "/song/urls?id=%s", songmid);
    
    // 调用代理服务器获取播放链接
    printf("[音乐] 请求播放链接: http://192.168.60.16:3300%s\n", path);
    char *response = http_get_simple("192.168.60.16", 3300, path);
    if (!response) {
        printf("[音乐] 获取播放链接失败\n");
        return NULL;
    }
    
    // 打印完整响应用于调试
    printf("[音乐] API 响应: %s\n", response);
    
    // 解析 JSON 响应
    cJSON *root = cJSON_Parse(response);
    if (!root) {
        printf("[音乐] JSON 解析失败\n");
        free(response);
        return NULL;
    }
    
    // 检查 result 状态（支持 result=100 和 result=200 两种成功状态）
    cJSON *result = cJSON_GetObjectItem(root, "result");
    if (!result || (result->valueint != 100 && result->valueint != 200)) {
        printf("[音乐] 请求失败，result=%d\n", result ? result->valueint : -1);
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    
    // 尝试获取 data 对象（处理多种可能的字段名）
    cJSON *data = cJSON_GetObjectItem(root, "data");
    if (!data) {
        data = cJSON_GetObjectItem(root, "urls");  // 尝试另一个常见字段名
    }
    if (!data) {
        data = cJSON_GetObjectItem(root, "url");   // 尝试单个 url 字段
    }
    
    if (!data) {
        printf("[音乐] 未找到 data/urls/url 字段\n");
        // 打印所有可用字段用于调试
        printf("[音乐] JSON 根对象包含以下字段:\n");
        cJSON *item = root->child;
        while (item) {
            printf("[音乐]   - %s (类型: %d)\n", item->string, item->type);
            item = item->next;
        }
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    
    printf("[音乐] 找到数据字段，类型: %d\n", data->type);
    
    // 获取播放链接（处理多种可能的格式）
    char *play_url = NULL;
    
    if (cJSON_IsObject(data)) {
        // data 是对象，遍历获取第一个播放链接（songmid -> url 映射）
        cJSON *first_item = data->child;
        if (first_item && first_item->valuestring) {
            play_url = malloc(strlen(first_item->valuestring) + 1);
            if (play_url) {
                strcpy(play_url, first_item->valuestring);
                printf("[音乐] 获取播放链接成功: %s\n", play_url);
            }
        } else if (first_item && first_item->child) {
            // 可能是嵌套对象，尝试获取嵌套的 url 字段
            cJSON *url_item = cJSON_GetObjectItem(first_item, "url");
            if (url_item && url_item->valuestring) {
                play_url = malloc(strlen(url_item->valuestring) + 1);
                if (play_url) {
                    strcpy(play_url, url_item->valuestring);
                    printf("[音乐] 获取播放链接成功: %s\n", play_url);
                }
            } else {
                printf("[音乐] data 对象为空或没有播放链接\n");
            }
        } else {
            printf("[音乐] data 对象为空或没有播放链接\n");
        }
    } else if (cJSON_IsArray(data)) {
        // data 是数组，获取第一个元素的 url 字段
        cJSON *first_item = data->child;
        if (first_item) {
            cJSON *url_item = cJSON_GetObjectItem(first_item, "url");
            if (url_item && url_item->valuestring) {
                play_url = malloc(strlen(url_item->valuestring) + 1);
                if (play_url) {
                    strcpy(play_url, url_item->valuestring);
                    printf("[音乐] 获取播放链接成功: %s\n", play_url);
                }
            } else {
                printf("[音乐] 数组元素中未找到 url 字段\n");
            }
        }
    } else if (cJSON_IsString(data)) {
        // data 是字符串，直接使用
        play_url = malloc(strlen(data->valuestring) + 1);
        if (play_url) {
            strcpy(play_url, data->valuestring);
            printf("[音乐] 获取播放链接成功: %s\n", play_url);
        }
    } else {
        printf("[音乐] data 类型不支持: %d\n", data->type);
    }
    
    // 清理资源
    cJSON_Delete(root);
    free(response);
    
    return play_url;
#else
    return NULL;
#endif
}

/**
 * @brief 播放音乐
 * 
 * 通过TCP发送播放命令给Ubuntu服务端，控制mplayer播放指定歌曲。
 * 先停止当前播放，再获取播放链接，最后发送播放命令。
 * 
 * @param songmid 歌曲唯一标识
 */
void play_music(const char *songmid) {
#if USE_MPLAYER
    printf("[音乐] play_music 函数被调用，songmid=%s\n", songmid ? songmid : "NULL");
    
    if (!songmid || strlen(songmid) == 0) {
        printf("[音乐] songmid 为空\n");
        return;
    }

    // 先停止当前播放的音乐
    printf("[音乐] 停止当前播放...\n");
    send_command_to_ubuntu("STOP");
    mplayer_pid = -1;
    
    // 短暂等待确保旧进程完全停止（100毫秒）
    usleep(100000);

    // 获取播放链接
    printf("[音乐] 开始获取播放链接...\n");
    char *play_url = get_song_url(songmid);
    if (!play_url) {
        printf("[音乐] 播放链接获取失败\n");
        return;
    }
    printf("[音乐] 播放链接获取成功: %s\n", play_url);

    // 通过 TCP 发送播放命令给 Ubuntu
    // 命令格式: PLAY:url
    char cmd[2048];
    snprintf(cmd, sizeof(cmd), "PLAY:%s", play_url);
    
    if (send_command_to_ubuntu(cmd) == 0) {
        printf("[音乐] 已发送播放命令给 Ubuntu\n");
        mplayer_pid = 1;  // 标记为正在播放
    } else {
        printf("[音乐] 发送播放命令失败\n");
    }

    free(play_url);
#endif
}

/**
 * @brief 暂停音乐播放
 * 
 * 发送暂停命令给Ubuntu服务端，暂停当前播放的音乐。
 */
void pause_music() {
#if USE_MPLAYER
    if (mplayer_pid <= 0) return;
    send_command_to_ubuntu("PAUSE");
    printf("[音乐] 已发送暂停命令\n");
#endif
}

/**
 * @brief 继续播放音乐
 * 
 * 发送继续命令给Ubuntu服务端，恢复暂停的音乐播放。
 */
void resume_music() {
#if USE_MPLAYER
    if (mplayer_pid <= 0) return;
    send_command_to_ubuntu("RESUME");
    printf("[音乐] 已发送继续播放命令\n");
#endif
}

/**
 * @brief 停止音乐播放
 * 
 * 发送停止命令给Ubuntu服务端，停止当前播放的音乐。
 */
void stop_music() {
#if USE_MPLAYER
    if (mplayer_pid <= 0) return;
    send_command_to_ubuntu("STOP");
    mplayer_pid = -1;
    printf("[音乐] 已发送停止命令\n");
#endif
}

/**
 * @brief 快进/跳转到指定时间
 * 
 * 发送快进命令给Ubuntu服务端，将播放进度跳转到指定时间点。
 * 
 * @param second 目标时间（秒）
 */
void seek_music(int second) {
#if USE_MPLAYER
    if (mplayer_pid <= 0) return;

    // 发送快进命令给 Ubuntu（格式: SEEK:xx）
    char cmd[64];
    snprintf(cmd, sizeof(cmd), "SEEK:%d", second);
    send_command_to_ubuntu(cmd);
    printf("[音乐] 已发送快进命令: %d 秒\n", second);
#endif
}

/**
 * @brief 音乐定时器回调函数
 * 
 * 每秒更新播放进度、时间显示和歌词显示。
 * 当歌曲播放完毕时自动切换到下一首。
 * 
 * @param timer LVGL定时器对象
 */
static void music_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && progress_bar && menu_ui.current_music) {
        // 增加当前播放时间
        menu_ui.current_time++;
        int total_time_sec = menu_ui.current_music->music.time;
        
        // 检查是否播放完毕
        if (menu_ui.current_time >= total_time_sec) {
            // 歌曲播放完毕，自动切换到下一首
            if (menu_ui.current_music->next_node) {
                // 清空旧歌词
                if (current_lyrics) {
                    free(current_lyrics->lines);
                    free(current_lyrics);
                    current_lyrics = NULL;
                }
                
                // 切换到下一首
                menu_ui.current_music = menu_ui.current_music->next_node;
                
                // 如果跳转到了头节点（index=0），继续跳转到下一首
                if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
                    menu_ui.current_music = menu_ui.current_music->next_node;
                }
            }
            
            // 重置播放进度
            menu_ui.current_time = 0;
            
            // 更新界面显示
            music_start();
            
            // 发送播放指令（关键修复！之前缺少这一步）
            if (menu_ui.current_music && menu_ui.current_music->music.songmid[0] != '\0') {
#if USE_MPLAYER
                play_music(menu_ui.current_music->music.songmid);
#endif
                menu_ui.is_playing = true;
            }
            
            return;
        }
        
        // 更新进度条
        lv_slider_set_value(progress_bar, menu_ui.current_time, LV_ANIM_ON);
        
        // 更新当前时间标签
        if (current_time_label) {
            char time_str[10];
            sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
            lv_label_set_text(current_time_label, time_str);
        }

        // 更新歌词显示
        if (lyric_label && current_lyrics) {
            const char *lyric = get_current_lyric(current_lyrics, menu_ui.current_time);
            lv_label_set_text(lyric_label, lyric);
        }
    }
}

#if spin_album_art
/**
 * @brief 专辑封面旋转定时器回调
 * 
 * 在播放时使专辑封面图片旋转，营造动态效果。
 * 
 * @param timer LVGL定时器对象
 */
static void rotate_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && album_art_obj) {
        album_rotate_angle += 2;
        if (album_rotate_angle >= 360) {
            album_rotate_angle = 0;
        }
        lv_obj_set_style_transform_angle(album_art_obj, album_rotate_angle * 10, 0);
    }
}
#endif

/**
 * @brief 进度条拖动回调函数
 * 
 * 处理用户拖动进度条的事件，实现手动快进功能。
 * 
 * @param e LVGL事件对象
 */
static void progress_bar_drag_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_VALUE_CHANGED) {
        int new_time = lv_slider_get_value(slider);
        
        // 如果正在播放，同步跳转到新位置
        if (menu_ui.is_playing && new_time != menu_ui.current_time) {
#if USE_MPLAYER
            seek_music(new_time);
#endif
        }
        
        // 更新当前播放时间
        menu_ui.current_time = new_time;
        
        // 更新时间显示
        if (current_time_label) {
            char time_str[10];
            sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
            lv_label_set_text(current_time_label, time_str);
        }

        // 更新歌词显示
        if (lyric_label && current_lyrics) {
            const char *lyric = get_current_lyric(current_lyrics, menu_ui.current_time);
            lv_label_set_text(lyric_label, lyric);
        }
    }
}

/**
 * @brief 播放/暂停按钮回调
 * 
 * 处理播放/暂停按钮的点击事件，切换播放状态。
 * 
 * @param e LVGL事件对象
 */
static void music_play_pause_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *icon = lv_obj_get_child(btn, 0);
    
    if (menu_ui.is_playing) {
        // 当前正在播放，切换到暂停状态
        menu_ui.is_playing = false;
        lv_img_set_src(icon, "S:/IOT/tao/picture/play.png");
#if USE_MPLAYER
        pause_music();
#endif
        
        // 停止定时器
        if (music_timer) {
            lv_timer_del(music_timer);
            music_timer = NULL;
        }
        #if spin_album_art
        if (rotate_timer) {
            lv_timer_del(rotate_timer);
            rotate_timer = NULL;
        }
        #endif
    } else {
        // 当前暂停，切换到播放状态
        menu_ui.is_playing = true;
        lv_img_set_src(icon, "S:/IOT/tao/picture/pause.png");
        
#if USE_MPLAYER
        // 如果是首次播放（mplayer未启动），调用play_music
        if (mplayer_pid <= 0 && menu_ui.current_music) {
            printf("[音乐] 首次播放，调用 play_music\n");
            play_music(menu_ui.current_music->music.songmid);
        } else {
            // 如果是暂停后恢复，调用resume_music
            resume_music();
        }
#endif
        
        // 启动定时器
        if (!music_timer) {
            music_timer = lv_timer_create(music_timer_cb, 1000, NULL);
        }
        #if spin_album_art
        if (!rotate_timer) {
            rotate_timer = lv_timer_create(rotate_timer_cb, 33, NULL);
        }
        #endif
    }
}

/**
 * @brief 上一首按钮回调
 * 
 * 切换到上一首歌曲，保持之前的播放状态。
 * 
 * @param e LVGL事件对象
 */
static void music_prev_cb(lv_event_t *e) {
    // 保存当前播放状态
    bool was_playing = menu_ui.is_playing;
    
#if USE_MPLAYER
    // 停止当前播放
    send_command_to_ubuntu("STOP");
#endif
    
    if (menu_ui.current_music && menu_ui.current_music->prev_node) {     
        // 清空旧歌词
        if (current_lyrics) {
            free(current_lyrics->lines);
            free(current_lyrics);
            current_lyrics = NULL;
        }
        
        // 切换到上一首
        menu_ui.current_music = menu_ui.current_music->prev_node;
        
        // 跳过头节点（index=0）
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->prev_node) {
            menu_ui.current_music = menu_ui.current_music->prev_node;
        }
        
        // 重置进度
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        // 更新界面
        music_start();
        
        // 根据之前的状态决定是否播放
        if (menu_ui.current_music && menu_ui.current_music->music.songmid[0] != '\0') {
            if (was_playing) {
#if USE_MPLAYER
                play_music(menu_ui.current_music->music.songmid);
#endif
                menu_ui.is_playing = true;
            } else {
                // 保持暂停状态
                menu_ui.is_playing = false;
                mplayer_pid = -1;
                // 更新播放按钮图标为播放状态
                if (menu_ui.music_play_btn) {
                    lv_obj_t *icon = lv_obj_get_child(menu_ui.music_play_btn, 0);
                    if (icon) {
                        lv_img_set_src(icon, "S:/IOT/tao/picture/play.png");
                    }
                }
            }
        }
    }
}

/**
 * @brief 下一首按钮回调
 * 
 * 切换到下一首歌曲，保持之前的播放状态。
 * 
 * @param e LVGL事件对象
 */
static void music_next_cb(lv_event_t *e) {
    // 保存当前播放状态
    bool was_playing = menu_ui.is_playing;
    
#if USE_MPLAYER
    // 停止当前播放
    send_command_to_ubuntu("STOP");
#endif
    
    if (menu_ui.current_music && menu_ui.current_music->next_node) {
        // 清空旧歌词
        if (current_lyrics) {
            free(current_lyrics->lines);
            free(current_lyrics);
            current_lyrics = NULL;
        }
        
        // 切换到下一首
        menu_ui.current_music = menu_ui.current_music->next_node;
        
        // 跳过头节点（index=0）
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
            menu_ui.current_music = menu_ui.current_music->next_node;
        }
        
        // 重置进度
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        // 更新界面
        music_start();
        
        // 根据之前的状态决定是否播放
        if (menu_ui.current_music && menu_ui.current_music->music.songmid[0] != '\0') {
            if (was_playing) {
#if USE_MPLAYER
                play_music(menu_ui.current_music->music.songmid);
#endif
                menu_ui.is_playing = true;
            } else {
                // 保持暂停状态
                menu_ui.is_playing = false;
                mplayer_pid = -1;
                // 更新播放按钮图标为播放状态
                if (menu_ui.music_play_btn) {
                    lv_obj_t *icon = lv_obj_get_child(menu_ui.music_play_btn, 0);
                    if (icon) {
                        lv_img_set_src(icon, "S:/IOT/tao/picture/play.png");
                    }
                }
            }
        }
    }
}

/**
 * @brief 停止音乐播放器的所有定时器
 * 
 * 停止播放进度定时器和专辑封面旋转定时器。
 */
void music_stop_timers(void)
{
    if (music_timer) {
        lv_timer_del(music_timer);
        music_timer = NULL;
    }
    
    #if spin_album_art
    if (rotate_timer) {
        lv_timer_del(rotate_timer);
        rotate_timer = NULL;
    }
    #endif
}

/**
 * @brief 创建音乐播放界面
 * 
 * 创建完整的音乐播放界面，包括：
 * - 返回按钮和搜索按钮
 * - 专辑封面显示（支持旋转动画）
 * - 歌曲标题和歌手信息
 * - 歌词显示区域
 * - 播放进度条和时间显示
 * - 播放控制按钮（上一首、播放/暂停、下一首）
 */
void music_start(void)
{
    printf("music_start: entering\n");
    
    // 重要：先清屏（这样所有旧对象都会被自动删除）
    lv_obj_clean(lv_scr_act());
    
    // 重要：重置所有全局 UI 指针（因为 lv_obj_clean 已经删除了它们）
    progress_bar = NULL;
    current_time_label = NULL;
    total_time_label = NULL;
    lyric_label = NULL;
    album_art_obj = NULL;
    
    // 重要：停止所有定时器（在清屏之后）
    if (music_timer) {
        lv_timer_del(music_timer);
        music_timer = NULL;
    }
    #if spin_album_art
    if (rotate_timer) {
        lv_timer_del(rotate_timer);
        rotate_timer = NULL;
    }
    #endif

    // 释放之前的歌词资源
    if (current_lyrics) {
        free_lyrics(current_lyrics);
        current_lyrics = NULL;
    }

    // 获取屏幕尺寸
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 创建背景
    printf("创建背景\n");
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0xFFFFFF), 0);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_ziku, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_move_foreground(back_btn);

    // 创建搜索按钮
    lv_obj_t *search_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(search_btn, 80, 30);
    lv_obj_set_pos(search_btn, disp_w - 100, 20);
    lv_obj_set_style_border_width(search_btn, 0, 0);
    lv_obj_set_style_bg_color(search_btn, lv_color_hex(0xFF69B4), 0);
    lv_obj_set_style_radius(search_btn, 5, 0);

    lv_obj_t *search_label = lv_label_create(search_btn);
    lv_label_set_text(search_label, "搜索");
    lv_obj_set_style_text_font(search_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(search_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(search_label);
    lv_obj_add_event_cb(search_btn, open_search_cb, LV_EVENT_CLICKED, NULL);
    lv_obj_move_foreground(search_btn);

    // 获取当前播放的音乐
    music_list_p current = menu_ui.current_music;
    if (!current) {
        printf("Error: menu_ui.current_music is NULL!\n");
        return;
    }
    
    if (current->music.index == 0 && !current->next_node) {
        printf("Error: Invalid music node!\n");
        return;
    }

    // 创建专辑封面图片
    lv_obj_t *album_art = lv_img_create(lv_scr_act());
    lv_img_set_src(album_art, current->music.img);
    lv_obj_set_size(album_art, 60, 60);
    lv_obj_set_pos(album_art, 100, 150);
    lv_obj_set_style_transform_zoom(album_art, 768, 0);
    lv_obj_set_style_radius(album_art, 100, 0);
    lv_obj_set_style_clip_corner(album_art, 1, 0);

    // 配置封面旋转（如果启用）
    #if spin_album_art
    lv_obj_set_style_transform_pivot_x(album_art, 30, 0);
    lv_obj_set_style_transform_pivot_y(album_art, 30, 0);
    album_art_obj = album_art;
    if (menu_ui.is_playing && !rotate_timer) {
        rotate_timer = lv_timer_create(rotate_timer_cb, 33, NULL);
    }
    #endif
    
    // 创建右侧信息区域（标题和歌手）
    lv_obj_t *title_label = lv_label_create(lv_scr_act());
    lv_label_set_text(title_label, current->music.title);
    lv_obj_set_style_text_font(title_label, &chinese, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_pos(title_label, 280, 50);

    lv_obj_t *artist_label = lv_label_create(lv_scr_act());
    lv_label_set_text(artist_label, current->music.artist);
    lv_obj_set_style_text_font(artist_label, &chinese, 0);
    lv_obj_set_style_text_color(artist_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_pos(artist_label, 280, 80);

    // 从API获取歌词
    printf("music_start: trying to get lyrics for %s\n", current->music.title);
    
    char *songmid_to_use = NULL;
    
    // 优先使用已有的songmid
    if (current->music.songmid[0] != '\0') {
        songmid_to_use = current->music.songmid;
        printf("music_start: using stored songmid = %s\n", songmid_to_use);
    } else {
        // 否则通过搜索获取
        songmid_to_use = search_song(current->music.title, current->music.artist);
        printf("music_start: searched songmid = %s\n", songmid_to_use ? songmid_to_use : "NULL");
    }
    
    // 获取歌词
    if (songmid_to_use) {
        current_lyrics = get_lyrics(songmid_to_use);
        printf("music_start: lyrics count = %d\n", current_lyrics ? current_lyrics->count : 0);
    } else {
        printf("music_start: failed to get songmid\n");
    }
    
    // 释放动态分配的songmid
    if (songmid_to_use != current->music.songmid) {
        free(songmid_to_use);
    }

    // 创建歌词显示区域
    lyric_label = lv_label_create(lv_scr_act());
    if (current_lyrics && current_lyrics->count > 0) {
        const char *lyric = get_current_lyric(current_lyrics, menu_ui.current_time);
        lv_label_set_text(lyric_label, lyric);
    } else {
        lv_label_set_text(lyric_label, "暂无歌词");
    }
    lv_obj_set_style_text_font(lyric_label, &chinese, 0);
    lv_obj_set_style_text_color(lyric_label, lv_color_hex(0xFF69B4), 0);  // 粉色高亮
    lv_obj_set_style_text_align(lyric_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(lyric_label, 280, 110);
    lv_obj_set_size(lyric_label, 400, 230);
    lv_label_set_long_mode(lyric_label, LV_LABEL_LONG_WRAP);

    // 创建底部控制区域
    int total_time_sec = current->music.time;
    
    // 当前时间标签
    current_time_label = lv_label_create(lv_scr_act());
    char time_str[10];
    sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
    lv_label_set_text(current_time_label, time_str);
    lv_obj_set_style_text_font(current_time_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(current_time_label, lv_color_hex(0x444444), 0);
    lv_obj_set_pos(current_time_label, 80, disp_h - 100);

    // 创建进度条
    progress_bar = lv_slider_create(lv_scr_act());
    lv_obj_set_size(progress_bar, 520, 15);
    lv_obj_set_pos(progress_bar, 150, disp_h - 100);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0xFF69B4), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0xFF69B4), LV_PART_KNOB);
    lv_slider_set_range(progress_bar, 0, total_time_sec);
    lv_slider_set_value(progress_bar, menu_ui.current_time, LV_ANIM_OFF);
    lv_obj_add_event_cb(progress_bar, progress_bar_drag_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // 总时间标签
    total_time_label = lv_label_create(lv_scr_act());
    char total_time_str[10];
    sprintf(total_time_str, "%02d:%02d", total_time_sec / 60, total_time_sec % 60);
    lv_label_set_text(total_time_label, total_time_str);
    lv_obj_set_style_text_font(total_time_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(total_time_label, lv_color_hex(0x444444), 0);
    lv_obj_set_pos(total_time_label, 680, disp_h - 100);

    // 创建上一首按钮
    lv_obj_t *prev_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(prev_btn, 50, 50);
    lv_obj_set_pos(prev_btn, 280, disp_h - 60);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(prev_btn, 25, 0);
    lv_obj_set_style_border_width(prev_btn, 0, 0);

    lv_obj_t *prev_img = lv_img_create(prev_btn);
    lv_img_set_src(prev_img, "S:/IOT/tao/picture/prev.png");
    lv_obj_set_size(prev_img, 30, 30);
    lv_obj_center(prev_img);
    lv_obj_add_event_cb(prev_btn, music_prev_cb, LV_EVENT_CLICKED, NULL);

    // 创建播放/暂停按钮
    lv_obj_t *play_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(play_btn, 60, 60);
    lv_obj_set_pos(play_btn, 350, disp_h - 65);
    lv_obj_set_style_bg_color(play_btn, lv_color_hex(0xFF69B4), 0);
    lv_obj_set_style_radius(play_btn, 30, 0);
    lv_obj_set_style_border_width(play_btn, 0, 0);

    lv_obj_t *play_img = lv_img_create(play_btn);
    if (menu_ui.is_playing) {
        lv_img_set_src(play_img, "S:/IOT/tao/picture/pause.png");
        music_timer = lv_timer_create(music_timer_cb, 1000, NULL);
    } else {
        lv_img_set_src(play_img, "S:/IOT/tao/picture/play.png");
    }
    lv_obj_set_size(play_img, 30, 30);
    lv_obj_center(play_img);
    lv_obj_add_event_cb(play_btn, music_play_pause_cb, LV_EVENT_CLICKED, NULL);

    // 创建下一首按钮
    lv_obj_t *next_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(next_btn, 50, 50);
    lv_obj_set_pos(next_btn, 430, disp_h - 60);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(next_btn, 25, 0);
    lv_obj_set_style_border_width(next_btn, 0, 0);

    lv_obj_t *next_img = lv_img_create(next_btn);
    lv_img_set_src(next_img, "S:/IOT/tao/picture/next.png");
    lv_obj_set_size(next_img, 30, 30);
    lv_obj_center(next_img);
    lv_obj_add_event_cb(next_btn, music_next_cb, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 批量搜索歌曲
 * 
 * 通过代理服务器搜索QQ音乐，返回最多5个匹配结果。
 * 
 * @param song_name 歌曲名称关键词
 * @return 成功返回搜索结果结构体指针（需要调用方free），失败返回NULL
 */
search_results_t* search_song_batch(const char *song_name)
{
    printf("\n【批量搜索】歌名=%s\n", song_name);

    // 分配结果内存
    search_results_t *result = malloc(sizeof(search_results_t));
    result->count = 0;
    result->items = malloc(sizeof(search_result_t) * 5);  // 最多取前5个

    // URL编码搜索关键词
    char encoded_name[256];
    url_encode(encoded_name, song_name);

    // 创建TCP连接
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        free(result->items);
        free(result);
        return NULL;
    }

    // 设置超时（2秒）
    struct timeval timeout = {2, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, (char*)&timeout, sizeof(timeout));
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, (char*)&timeout, sizeof(timeout));

    // 设置代理服务器地址
    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(3300);
    inet_pton(AF_INET, "192.168.60.16", &server_addr.sin_addr);

    // 连接代理服务器
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        free(result->items);
        free(result);
        return NULL;
    }

    // 构建HTTP GET请求
    char req[1024];
    snprintf(req, sizeof(req),
        "GET /search?key=%s HTTP/1.1\r\n"
        "Host: 192.168.60.16\r\n"
        "Connection: close\r\n\r\n",
        encoded_name);

    // 发送请求
    send(sockfd, req, strlen(req), 0);

    // 接收响应
    char recv_buf[4096] = {0};
    int n;
    while ((n = recv(sockfd, recv_buf + strlen(recv_buf), sizeof(recv_buf)-strlen(recv_buf)-1, 0)) > 0);
    close(sockfd);

    // 解析响应，提取歌曲信息
    char *ptr = recv_buf;

    while (result->count < 5)
    {
        // 按顺序查找字段：albummid → interval → singer → songmid → songname
        char *albummid_str = strstr(ptr, "\"albummid\":\"");
        if (!albummid_str) break;

        char *interval_str = strstr(albummid_str, "\"interval\":");
        if (!interval_str) break;

        char *singer_block = strstr(interval_str, "\"singer\":[");
        if (!singer_block) break;

        char *songmid_str = strstr(singer_block, "\"songmid\":\"");
        if (!songmid_str) break;

        char *songname_str = strstr(songmid_str, "\"songname\":\"");
        if (!songname_str) break;

        ptr = songname_str + 1;

        // 提取 albummid
        char albummid[128] = {0};
        char *am_end = strchr(albummid_str + 12, '"');
        if (am_end) strncpy(albummid, albummid_str + 12, am_end - (albummid_str + 12));

        // 提取 interval（歌曲时长）
        int interval = 0;
        sscanf(interval_str + 11, "%d", &interval);

        // 提取 songmid
        char songmid[50] = {0};
        char *m_end = strchr(songmid_str + 11, '"');
        if (m_end)
            strncpy(songmid, songmid_str + 11, m_end - (songmid_str + 11));

        // 提取 songname
        char songname[100] = {0};
        char *n_end = strchr(songname_str + 12, '"');
        if (n_end)
            strncpy(songname, songname_str + 12, n_end - (songname_str + 12));

        // 提取歌手名
        char singer_name[100] = {0};
        char *name_str = strstr(singer_block, "\"name\":\"");
        if (name_str && name_str < songmid_str)
        {
            char *a_end = strchr(name_str + 8, '"');
            if (a_end)
                strncpy(singer_name, name_str + 8, a_end - (name_str + 8));
        }

        // 保存到结果结构体
        strncpy(result->items[result->count].albummid, albummid, sizeof(result->items[result->count].albummid)-1);
        strncpy(result->items[result->count].songmid, songmid, sizeof(result->items[result->count].songmid)-1);
        strncpy(result->items[result->count].songname, songname, sizeof(result->items[result->count].songname)-1);
        strncpy(result->items[result->count].artist, singer_name, sizeof(result->items[result->count].artist)-1);
        result->items[result->count].interval = interval;

        printf("【找到第%d首】%s - %s |songmid= %s |time: %d s|albummid= %s\n",
               result->count + 1, songname, singer_name, songmid, interval, albummid);

        result->count++;
    }

    return result;
}

/**
 * @brief 释放搜索结果内存
 * 
 * 释放搜索结果结构体及其包含的项目数组。
 * 
 * @param results 搜索结果结构体指针
 */
void free_search_results(search_results_t *results) {
    if (results) {
        if (results->items) {
            free(results->items);
        }
        free(results);
    }
}

// ==================== 搜索界面相关全局变量 ====================
static search_results_t *current_search_results = NULL;  // 当前搜索结果
static lv_obj_t *search_list = NULL;                     // 搜索结果列表控件

/**
 * @brief 搜索结果项点击回调
 * 
 * 用户点击搜索结果中的某首歌曲时，将该歌曲添加到播放列表并返回播放界面。
 * 
 * @param e LVGL事件对象
 */
static void search_item_cb(lv_event_t *e) {
    search_result_t *result = (search_result_t*)lv_event_get_user_data(e);
    printf("【点击歌曲】%s - %s\n", result->songname, result->artist);

    // 创建新的音乐项
    music_item_t new_music;
    new_music.index = music_count + 1;
    strncpy(new_music.title, result->songname, sizeof(new_music.title) - 1);
    strncpy(new_music.artist, result->artist, sizeof(new_music.artist) - 1);
    strncpy(new_music.img, "S:/IOT/tao/picture/album2.jpg", sizeof(new_music.img) - 1);
    strncpy(new_music.albummid, result->albummid, sizeof(new_music.albummid) - 1);
    strncpy(new_music.songmid, result->songmid, sizeof(new_music.songmid) - 1);
    new_music.time = result->interval;

    // 添加到播放列表链表
    extern music_list_p music_list_head;
    insert_node_tail(music_list_head, new_music);
    music_count++;

    // 重要：更新当前播放指针为新添加的歌曲
    // 找到刚添加的节点（链表尾部）
    music_list_p temp = music_list_head;
    while (temp->next_node != music_list_head) {
        temp = temp->next_node;
    }
    menu_ui.current_music = temp;

    printf("✅ 已添加到播放列表：%s\n", new_music.title);

    // 返回音乐播放界面
    music_start();
}

/**
 * @brief 搜索按钮回调
 * 
 * 用户点击搜索按钮时，执行搜索并显示结果列表。
 * 
 * @param e LVGL 事件对象
 */
static void search_btn_cb(lv_event_t *e) {
    lv_obj_t *textarea = (lv_obj_t*)lv_event_get_user_data(e);
    const char *text = lv_textarea_get_text(textarea);
    
    // 检查输入是否为空
    if (strlen(text) == 0) {
        printf("请输入搜索关键词\n");
        return;
    }

    // 删除旧的搜索列表对象并重新创建
    if (search_list != NULL) {
        lv_obj_del(search_list);
        search_list = NULL;
    }

    // 释放旧的搜索结果内存
    if (current_search_results != NULL) {
        free_search_results(current_search_results);
        current_search_results = NULL;
    }

    // 执行搜索
    current_search_results = search_song_batch(text);
    if (!current_search_results || current_search_results->count == 0) {
        printf("未找到搜索结果\n");
        return;
    }

    // 重新创建搜索结果列表
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);
    search_list = lv_obj_create(lv_scr_act());
    lv_obj_set_size(search_list, disp_w - 40, disp_h - 180);
    lv_obj_set_pos(search_list, 20, 80);
    lv_obj_set_style_bg_color(search_list, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(search_list, 0, 0);
    lv_obj_set_flex_flow(search_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(search_list, 0, 0);
    lv_obj_set_style_pad_gap(search_list, 5, 0);

    // 显示搜索结果到列表
    for (int i = 0; i < current_search_results->count; i++) {
        lv_obj_t *item = lv_btn_create(search_list);
        lv_obj_set_size(item, lv_pct(100), 60);
        lv_obj_set_style_bg_color(item, lv_color_hex(0xF0F0F0), 0);
        lv_obj_set_style_border_width(item, 0, 0);
        lv_obj_set_style_radius(item, 5, 0);

        // 歌名标签
        lv_obj_t *songname_label = lv_label_create(item);
        lv_label_set_text(songname_label, current_search_results->items[i].songname);
        lv_obj_set_style_text_font(songname_label, &chinese, 0);
        lv_obj_set_style_text_color(songname_label, lv_color_hex(0x333333), 0);
        lv_obj_set_pos(songname_label, 10, 5);
        lv_label_set_long_mode(songname_label, LV_LABEL_LONG_DOT);
        lv_obj_set_width(songname_label, 480);

        // 歌手标签
        lv_obj_t *artist_label = lv_label_create(item);
        lv_label_set_text(artist_label, current_search_results->items[i].artist);
        lv_obj_set_style_text_font(artist_label, &chinese_ziku, 0);
        lv_obj_set_style_text_color(artist_label, lv_color_hex(0x888888), 0);
        lv_obj_set_pos(artist_label, 10, 35);

        // 绑定点击事件
        lv_obj_add_event_cb(item, search_item_cb, LV_EVENT_CLICKED, &current_search_results->items[i]);
    }
}

/**
 * @brief 搜索界面返回按钮回调
 * 
 * 用户点击返回按钮时，清空搜索结果并返回音乐播放界面。
 * 
 * @param e LVGL 事件对象
 */
static void search_back_cb(lv_event_t *e) {
    // 删除整个搜索列表对象（而不是只清空内容）
    if (search_list != NULL) {
        lv_obj_del(search_list);
        search_list = NULL;
    }

    // 释放搜索结果内存
    if (current_search_results != NULL) {
        free_search_results(current_search_results);
        current_search_results = NULL;
    }

    // 清理虚拟键盘对象
    if (kb) {
        lv_obj_del(kb);
        kb = NULL;
    }

    // 返回音乐播放界面
    music_start();
}

/**
 * @brief 创建音乐搜索界面
 * 
 * 创建搜索界面，包含：
 * - 返回按钮
 * - 搜索输入框（带虚拟键盘）
 * - 搜索按钮
 * - 搜索结果列表
 */
void music_search_screen(void) {
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 重要：先停止所有定时器，防止访问已删除的对象
    extern lv_timer_t *music_timer;
    extern lv_timer_t *rotate_timer;
    if (music_timer) {
        lv_timer_del(music_timer);
        music_timer = NULL;
    }
    #if spin_album_art
    if (rotate_timer) {
        lv_timer_del(rotate_timer);
        rotate_timer = NULL;
    }
    #endif

    // 重要：先释放之前的搜索结果资源
    if (current_search_results != NULL) {
        free_search_results(current_search_results);
        current_search_results = NULL;
    }

    // 重要：获取并验证屏幕对象
    lv_obj_t *scr = lv_scr_act();
    if (!scr) {
        printf("Error: No screen found!\n");
        return;
    }
    
    // 重要：使用 lv_obj_clean 一次性清空屏幕
    lv_obj_clean(scr);
    
    // 重要：重置所有全局 UI 指针
    progress_bar = NULL;
    current_time_label = NULL;
    total_time_label = NULL;
    lyric_label = NULL;
    album_art_obj = NULL;
    search_list = NULL;
    kb = NULL;

    // 创建背景
    lv_obj_t *bg = lv_obj_create(scr);
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0xFFFFFF), 0);

    // 创建返回按钮
    lv_obj_t *back_btn = lv_btn_create(scr);
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);
    lv_obj_set_style_border_width(back_btn, 0, 0);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, search_back_cb, LV_EVENT_CLICKED, NULL);

    // 创建搜索栏背景
    lv_obj_t *search_area = lv_obj_create(scr);
    lv_obj_set_size(search_area, disp_w - 120, 50);
    lv_obj_set_pos(search_area, 100, 20);
    lv_obj_set_style_bg_color(search_area, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_radius(search_area, 25, 0);
    lv_obj_set_style_border_width(search_area, 0, 0);

    // 创建搜索输入框
    lv_obj_t *textarea = lv_textarea_create(scr);
    lv_obj_set_size(textarea, disp_w - 200, 50);
    lv_obj_set_pos(textarea, 100, 20);
    lv_textarea_set_placeholder_text(textarea, "请输入歌名搜索...");
    lv_obj_set_style_text_font(textarea, &chinese, 0);
    lv_obj_set_style_bg_color(textarea, lv_color_hex(0xF5F5F5), 0);
    lv_obj_set_style_border_width(textarea, 0, 0);
    lv_textarea_set_one_line(textarea, true);

    // 创建虚拟键盘（底部居中，初始隐藏）
    printf("14.1: 创建键盘前，scr=%p\n", scr);
    if (kb) {
        printf("14.2: 删除旧键盘\n");
        lv_obj_del(kb);
        kb = NULL;
    }
    printf("14.3: 创建键盘\n");
    kb = lv_keyboard_create(scr);
    lv_obj_set_size(kb, disp_w, 240);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_keyboard_set_mode(kb, LV_KEYBOARD_MODE_TEXT_LOWER);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
    // 为输入框添加焦点事件回调（控制键盘显示/隐藏）
    lv_obj_add_event_cb(textarea, music_search_ta_event_cb, LV_EVENT_ALL, kb);

    // 创建搜索按钮
    lv_obj_t *search_btn = lv_btn_create(scr);
    lv_obj_set_size(search_btn, 80, 40);
    lv_obj_set_pos(search_btn, disp_w - 90, 25);
    lv_obj_set_style_bg_color(search_btn, lv_color_hex(0xFF69B4), 0);
    lv_obj_set_style_radius(search_btn, 20, 0);
    lv_obj_set_style_border_width(search_btn, 0, 0);
    lv_obj_t *search_label = lv_label_create(search_btn);
    lv_label_set_text(search_label, "搜索");
    lv_obj_set_style_text_font(search_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(search_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(search_label);
    lv_obj_add_event_cb(search_btn, search_btn_cb, LV_EVENT_CLICKED, textarea);

    // 创建搜索结果列表（放在搜索栏下方、键盘上方）
    search_list = lv_obj_create(scr);
    lv_obj_set_size(search_list, disp_w - 40, disp_h - 180);
    lv_obj_set_pos(search_list, 20, 80);
    lv_obj_set_style_bg_color(search_list, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(search_list, 0, 0);
    lv_obj_set_flex_flow(search_list, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_all(search_list, 0, 0);
    lv_obj_set_style_pad_gap(search_list, 5, 0);
}

/**
 * @brief 搜索输入框事件回调
 * 
 * 处理输入框的焦点事件，显示或隐藏虚拟键盘。
 * 
 * @param e LVGL事件对象
 */
static void music_search_ta_event_cb(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t *ta = lv_event_get_target(e);
    lv_obj_t *kb = (lv_obj_t*)lv_event_get_user_data(e);
    
    if (code == LV_EVENT_FOCUSED) {
        // 输入框获得焦点，显示键盘
        if (kb != NULL) {
            lv_keyboard_set_textarea(kb, ta);
            lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
            lv_obj_move_foreground(kb);
        }
    }
    else if (code == LV_EVENT_DEFOCUSED) {
        // 输入框失去焦点，隐藏键盘
        if (kb != NULL) {
            lv_keyboard_set_textarea(kb, NULL);
            lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

/**
 * @brief 打开搜索界面回调
 * 
 * 从音乐播放界面点击搜索按钮时调用，跳转到搜索界面。
 * 
 * @param e LVGL事件对象
 */
static void open_search_cb(lv_event_t *e) {
    music_search_screen();
}
