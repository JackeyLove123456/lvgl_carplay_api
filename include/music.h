#ifndef MUSIC_H
#define MUSIC_H

#include "lvgl/lvgl.h"
#include "menu.h"
#include "../include/app.h"
#include "../include/menu.h"
#include "../include/lv_font_source_han_sans_bold.h"
#include <stdlib.h>
#include "../include/cJSON.h"

// 歌词行数据结构
typedef struct {
    int time;           // 时间戳（秒）
    char text[200];     // 歌词内容
} lyric_line_t;

// 歌词数据结构
typedef struct {
    lyric_line_t *lines; // 歌词行数组
    int count;           // 歌词行数
} lyrics_t;

// 音乐应用启动函数
void music_start(void);

// 停止音乐播放器的所有定时器（用于返回主菜单时清理）
void music_stop_timers(void);

// 搜索歌曲获取songmid
char* search_song(const char *song_name, const char *artist);

// 获取歌词
lyrics_t* get_lyrics(const char *songmid);

// 根据播放时间获取当前歌词
const char* get_current_lyric(lyrics_t *lyrics, int current_time);

// 释放歌词内存
void free_lyrics(lyrics_t *lyrics);

#endif