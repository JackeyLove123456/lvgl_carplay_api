#include "../include/music.h"
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>


// 音乐播放进度条
static lv_obj_t *progress_bar = NULL;
static lv_obj_t *current_time_label = NULL;
static lv_obj_t *total_time_label = NULL;
static lv_obj_t *lyric_label = NULL;  // 当前歌词显示标签
static lv_timer_t *music_timer = NULL;

// 当前歌词数据
static lyrics_t *current_lyrics = NULL;

// 旋转专辑封面相关全局变量
#if spin_album_art
static lv_obj_t *album_art_obj = NULL;
static int album_rotate_angle = 0;
static lv_timer_t *rotate_timer = NULL;
#endif

// HTTP请求函数
static char* http_get(const char *host, int port, const char *path) {
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("socket create failed\n");
        return NULL;
    }

    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        printf("invalid address\n");
        close(sockfd);
        return NULL;
    }

    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("connect failed\n");
        close(sockfd);
        return NULL;
    }

    char request[512];
    snprintf(request, sizeof(request), "GET %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n\r\n", path, host, port);
    
    if (send(sockfd, request, strlen(request), 0) < 0) {
        printf("send failed\n");
        close(sockfd);
        return NULL;
    }

    char buffer[4096] = {0};
    int total_len = 0;
    int len;
    
    while ((len = recv(sockfd, buffer + total_len, sizeof(buffer) - total_len - 1, 0)) > 0) {
        total_len += len;
        if (total_len >= sizeof(buffer) - 1) break;
    }
    
    close(sockfd);

    if (total_len == 0) return NULL;

    // 查找HTTP响应体的起始位置（跳过headers）
    char *body = strstr(buffer, "\r\n\r\n");
    if (body) {
        body += 4;
        return strdup(body);
    }
    
    return NULL;
}

// 自动 URL 编码（UTF-8 中文 100% 支持）
void url_encode(char *dest, const char *src)
{
    while (*src)
    {
        unsigned char c = (unsigned char)*src;

        // 字母数字直接保留
        if ((c >= '0' && c <= '9') ||
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_' || c == '-' || c == '.')
        {
            *dest++ = c;
        }
        // 中文 / 特殊字符 → 编码成 %XX
        else
        {
            sprintf(dest, "%%%02X", c);
            dest += 3;
        }
        src++;
    }
    *dest = 0;
}

char* search_song(const char *song_name, const char *artist)
{
    printf("\n【搜索】歌名=%s  歌手=%s\n", song_name, artist);

    char encoded_name[256];
    url_encode(encoded_name, song_name);

    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) return NULL;

    struct sockaddr_in server_addr;
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(3300);
    inet_pton(AF_INET, "192.168.60.16", &server_addr.sin_addr);

    if (connect(sockfd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        close(sockfd);
        return NULL;
    }

    char req[1024];
    snprintf(req, sizeof(req),
        "GET /search?key=%s HTTP/1.1\r\n"
        "Host: 192.168.60.16\r\n"
        "Connection: close\r\n\r\n",
        encoded_name);

    send(sockfd, req, strlen(req), 0);

    char recv_buf[4096] = {0};
    int n;
    while ((n = recv(sockfd, recv_buf + strlen(recv_buf), sizeof(recv_buf)-strlen(recv_buf)-1, 0)) > 0);
    close(sockfd);

    // ================================
    // 严格按照你的真实JSON顺序解析
    // 1. singer
    // 2. songmid
    // 3. songname
    // ================================
    char *ptr = recv_buf;

    while (1)
    {
        // 1. 找 singer
        char *singer_block = strstr(ptr, "\"singer\":[");
        if (!singer_block) break;

        // 2. 在 singer 后面 找 songmid
        char *songmid_str = strstr(singer_block, "\"songmid\":\"");
        if (!songmid_str) break;

        // 3. 在 songmid 后面 找 songname
        char *songname_str = strstr(songmid_str, "\"songname\":\"");
        if (!songname_str) break;

        // 解析完这一组，指针跳到 songname 后面，继续下一组
        ptr = songname_str + 1;

        // --------------------------
        // 提取 songmid
        // --------------------------
        char songmid[128] = {0};
        char *m_end = strchr(songmid_str + 11, '"');
        if (m_end) strncpy(songmid, songmid_str + 11, m_end - (songmid_str + 11));

        // --------------------------
        // 提取 songname
        // --------------------------
        char songname[256] = {0};
        char *n_end = strchr(songname_str + 12, '"');
        if (n_end) strncpy(songname, songname_str + 12, n_end - (songname_str + 12));

        // --------------------------
        // 提取 第一个歌手 name
        // --------------------------
        char singer_name[256] = {0};
        char *name_str = strstr(singer_block, "\"name\":\"");
        if (name_str && name_str < songmid_str)
        {
            char *a_end = strchr(name_str + 8, '"');
            if (a_end) strncpy(singer_name, name_str + 8, a_end - (name_str + 8));
        }

        printf("【匹配】歌名：%s\n【匹配】歌手：%s\n【songmid】：%s\n",
               songname, singer_name, songmid);

        // --------------------------
        // 规则：歌名包含 + 歌手包含 就成功
        // --------------------------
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

// 解析LRC格式歌词时间戳
static int parse_lrc_time(const char *time_str) {
    // 格式: [mm:ss.xx] 或 [mm:ss]
    int min, sec;
    float fsec;
    
    if (sscanf(time_str, "[%d:%f]", &min, &fsec) == 2) {
        sec = (int)fsec;
        return min * 60 + sec;
    }
    
    if (sscanf(time_str, "[%d:%d]", &min, &sec) == 2) {
        return min * 60 + sec;
    }
    
    return -1;
}

// 获取歌词（修复版：解决Bus error、内存溢出、解析失败）
lyrics_t* get_lyrics(const char *songmid) {
    char path[256];
    snprintf(path, sizeof(path), "/lyric?songmid=%s", songmid);
    
    char *response = http_get("192.168.60.16", 3300, path);
    if (!response) return NULL;

    cJSON *root = cJSON_Parse(response);
    if (!root) {
        free(response);
        return NULL;
    }

    // 1. 正确获取 data 层
    cJSON *data = cJSON_GetObjectItem(root, "data");
    if (!data) {
        cJSON_Delete(root);
        free(response);
        return NULL;
    }

    // 2. 正确获取 lyric 歌词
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

    // 4. 安全统计歌词行数（防止死循环）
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

    // 5. 分配行内存
    lyrics->lines = (lyric_line_t*)malloc(sizeof(lyric_line_t) * lyrics->count);
    if (!lyrics->lines) {
        free(lyrics);
        cJSON_Delete(root);
        free(response);
        return NULL;
    }
    memset(lyrics->lines, 0, sizeof(lyric_line_t) * lyrics->count);

    // 6. 安全解析每一行（修复所有越界、崩溃）
    ptr = lrc_text;
    int i = 0;
    while ((ptr = strchr(ptr, '[')) != NULL && i < lyrics->count) {
        const char *end_bracket = strchr(ptr, ']');
        if (!end_bracket) break;

        // 安全解析时间
        char time_buf[20] = {0};
        int time_len = end_bracket - ptr;
        if (time_len < sizeof(time_buf)) {
            strncpy(time_buf, ptr, time_len);
        }

        int time = parse_lrc_time(time_buf);
        if (time < 0) {
            ptr = end_bracket + 1;
            continue;
        }

        // 安全复制歌词文本（绝对不会溢出！）
        const char *text_start = end_bracket + 1;
        const char *text_end = strchr(text_start, '\n');
        int text_len = text_end ? (text_end - text_start) : strlen(text_start);

        // 限制最大长度，防止溢出
        if (text_len >= (int)sizeof(lyrics->lines[i].text)) {
            text_len = sizeof(lyrics->lines[i].text) - 1;
        }

        strncpy(lyrics->lines[i].text, text_start, text_len);
        lyrics->lines[i].text[text_len] = '\0';
        lyrics->lines[i].time = time;

        // 去掉 \r
        int len = strlen(lyrics->lines[i].text);
        if (len > 0 && lyrics->lines[i].text[len-1] == '\r') {
            lyrics->lines[i].text[len-1] = '\0';
        }

        // ====================== 调试日志已加入 ======================
        printf("解析第 %d 行，时间：%d，文本：%s\n", i, lyrics->lines[i].time, lyrics->lines[i].text);

        i++;
        ptr = end_bracket + 1;
    }

    // 实际有效行数
    lyrics->count = i;

    cJSON_Delete(root);
    free(response);
    return lyrics;
}

// 根据播放时间获取当前歌词
const char* get_current_lyric(lyrics_t *lyrics, int current_time) {
    if (!lyrics || lyrics->count == 0) return "";

    for (int i = lyrics->count - 1; i >= 0; i--) {
        if (lyrics->lines[i].time <= current_time) {
            return lyrics->lines[i].text;
        }
    }

    return "";
}

// 释放歌词内存
void free_lyrics(lyrics_t *lyrics) {
    if (lyrics) {
        if (lyrics->lines) {
            free(lyrics->lines);
        }
        free(lyrics);
    }
}

// 定时器回调：更新播放进度和歌词
static void music_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && progress_bar && menu_ui.current_music) {
        menu_ui.current_time++;
        int total_time_sec = menu_ui.current_music->music.time;
        
        if (menu_ui.current_time >= total_time_sec) {
            // 歌曲播放完毕，自动切换到下一首
            if (menu_ui.current_music->next_node) {
                // ====================== 自动切歌前 → 清空旧歌词======================
                if (current_lyrics) {
                    free(current_lyrics->lines);
                    free(current_lyrics);
                    current_lyrics = NULL;
                }
                // ============================================================
                menu_ui.current_music = menu_ui.current_music->next_node;
                
                // 如果跳转到了头节点（index=0），继续跳转到下一首
                if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
                    menu_ui.current_music = menu_ui.current_music->next_node;
                }
            }
            
            // 重置进度
            menu_ui.current_time = 0;
            
            // 更新界面
            music_start();
            return;
        }
        
        // 更新滑动条
        lv_slider_set_value(progress_bar, menu_ui.current_time, LV_ANIM_ON);
        
        // 更新时间标签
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
// 封面旋转定时器回调
static void rotate_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && album_art_obj) {
        album_rotate_angle += 2;
        if (album_rotate_angle >= 360) {
            album_rotate_angle = 0;
        }
        lv_obj_set_style_transform_angle(album_art_obj, album_rotate_angle*10, 0);
    }
}
#endif

// 滑动条值变化回调函数
static void progress_bar_drag_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_VALUE_CHANGED) {
        menu_ui.current_time = lv_slider_get_value(slider);
        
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

// 播放/暂停按钮回调
static void music_play_pause_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *icon = lv_obj_get_child(btn, 0);
    
    if (menu_ui.is_playing) {
        menu_ui.is_playing = false;
        lv_img_set_src(icon, "S:/IOT/tao/picture/play.png");
        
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
        menu_ui.is_playing = true;
        lv_img_set_src(icon, "S:/IOT/tao/picture/pause.png");
        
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

// 上一首按钮回调
static void music_prev_cb(lv_event_t *e) {
    if (menu_ui.current_music && menu_ui.current_music->prev_node) {     
        // ==============================================
        // 清空旧歌词
        if (current_lyrics) {
            free(current_lyrics->lines);
            free(current_lyrics);
            current_lyrics = NULL;
        }
        // ==============================================   
        menu_ui.current_music = menu_ui.current_music->prev_node;
        
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->prev_node) {
            menu_ui.current_music = menu_ui.current_music->prev_node;
        }
        
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        music_start();
    }
}

// 下一首按钮回调
static void music_next_cb(lv_event_t *e) {
    if (menu_ui.current_music && menu_ui.current_music->next_node) {
        // ==============================================
        // 清空旧歌词
        if (current_lyrics) {
            free(current_lyrics->lines);
            free(current_lyrics);
            current_lyrics = NULL;
        }
        // ==============================================  
        menu_ui.current_music = menu_ui.current_music->next_node;
        
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
            menu_ui.current_music = menu_ui.current_music->next_node;
        }
        
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        music_start();
    }
}

// 停止音乐播放器的所有定时器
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

void music_start(void)
{
    // 释放之前的歌词
    if (current_lyrics) {
        free_lyrics(current_lyrics);
        current_lyrics = NULL;
    }

    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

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

    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0xFFFFFF), 0);

    // 添加返回按钮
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

    music_list_p current = menu_ui.current_music;
    if (!current) {
        printf("Error: menu_ui.current_music is NULL!\n");
        return;
    }
    
    if (current->music.index == 0 && !current->next_node) {
        printf("Error: Invalid music node!\n");
        return;
    }

    // 专辑封面图片
    lv_obj_t *album_art = lv_img_create(lv_scr_act());
    lv_img_set_src(album_art, current->music.img);
    lv_obj_set_size(album_art, 60, 60);
    lv_obj_set_pos(album_art, 100, 150);
    lv_obj_set_style_transform_zoom(album_art, 768, 0);
    lv_obj_set_style_radius(album_art, 100, 0);
    lv_obj_set_style_clip_corner(album_art, 1, 0);

    #if spin_album_art
    lv_obj_set_style_transform_pivot_x(album_art, 30, 0);
    lv_obj_set_style_transform_pivot_y(album_art, 30, 0);
    album_art_obj = album_art;
    if (menu_ui.is_playing && !rotate_timer) {
        rotate_timer = lv_timer_create(rotate_timer_cb, 33, NULL);
    }
    #endif
    
    // 右侧信息区域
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
    char *songmid = search_song(current->music.title, current->music.artist);
    if (songmid) {
        current_lyrics = get_lyrics(songmid);
        free(songmid);
    }

    // 歌词显示区域
    lyric_label = lv_label_create(lv_scr_act());
    if (current_lyrics && current_lyrics->count > 0) {
        const char *lyric = get_current_lyric(current_lyrics, menu_ui.current_time);
        lv_label_set_text(lyric_label, lyric);
    } else {
        lv_label_set_text(lyric_label, "暂无歌词");
    }
    lv_obj_set_style_text_font(lyric_label, &chinese, 0);
    lv_obj_set_style_text_color(lyric_label, lv_color_hex(0xFF69B4), 0);  // 粉色高亮显示
    lv_obj_set_style_text_align(lyric_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_pos(lyric_label, 280, 110);
    lv_obj_set_size(lyric_label, 400, 230);
    lv_label_set_long_mode(lyric_label, LV_LABEL_LONG_WRAP);

    // 底部控制区域
    int total_time_sec = current->music.time;
    
    // 当前时间标签
    current_time_label = lv_label_create(lv_scr_act());
    char time_str[10];
    sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
    lv_label_set_text(current_time_label, time_str);
    lv_obj_set_style_text_font(current_time_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(current_time_label, lv_color_hex(0x444444), 0);
    lv_obj_set_pos(current_time_label, 80, disp_h - 100);

    // 滑动条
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

    // 上一首按钮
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

    // 播放/暂停按钮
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

    // 下一首按钮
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