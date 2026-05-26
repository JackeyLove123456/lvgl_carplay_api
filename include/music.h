#ifndef MUSIC_H
#define MUSIC_H

#include "lvgl/lvgl.h"
#include "menu.h"
#include "../include/app.h"
#include "../include/menu.h"
#include "../include/lv_font_source_han_sans_bold.h"
#include <stdlib.h>
#include "../include/cJSON.h"

// 使用 mplayer 播放音乐（1=启用，0=禁用）
#define USE_MPLAYER 1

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

// 搜索结果项
typedef struct {
    char songmid[50];
    char songname[100];
    char artist[100];
    char albummid[50];
    int interval;
} search_result_t;

// 搜索结果列表
typedef struct {
    search_result_t *items;
    int count;
} search_results_t;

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

// 搜索歌曲返回结果列表
search_results_t* search_songs(const char *song_name);

// 释放搜索结果
void free_search_results(search_results_t *results);

// 音乐搜索界面
void music_search_screen(void);

#endif