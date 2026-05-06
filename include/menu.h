#ifndef MENU_H
#define MENU_H

#include <stdio.h>
#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include "lv_font_source_han_sans_bold.h"
#include "app.h"

#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>

typedef struct {
    int index;
    char title[50];
    char img[50];
    char artist[50];
    int time;
} music_item_t;

typedef struct music_list{
    music_item_t music;
    struct music_list *next_node;
    struct music_list *prev_node;
}music_list_t, *music_list_p;

// 主界面结构体
typedef struct {
    lv_obj_t *screen;               // 主屏幕
    lv_obj_t *phone_btn;            // 手机按键
    lv_obj_t *time_label;           // 时间标签
    lv_obj_t *network_label;        // 网络标签
    lv_obj_t *speed_bg;             // 速度表背景
    lv_obj_t *speed_label;          // 速度值标签
    lv_obj_t *car_image;            // 车图片
    lv_obj_t *weather_bg;           // 天气背景
    lv_obj_t *temp_label;           // 温度标签
    lv_obj_t *weather_label;        // 天气描述标签
    lv_obj_t *quote_label;          // 引言标签
    lv_obj_t *music_title_label;    // 音乐标题标签
    lv_obj_t *music_artist_label;   // 音乐艺术家标签
    lv_obj_t *music_album_art;      // 音乐专辑图片
    lv_obj_t *music_playing_gif;    // 音乐播放gif
    lv_obj_t *music_play_btn;       // 音乐播放按钮
    lv_obj_t *music_prev_btn;       // 音乐上一首按钮
    lv_obj_t *music_next_btn;       // 音乐下一首按钮
    bool is_playing;                // 播放状态标志
    music_list_p current_music;     // 当前播放的音乐节点
    int current_time;               // 当前播放进度（秒）
} menu_ui_t;

extern menu_ui_t menu_ui;

extern music_list_p music_list_init(void);

// 引用 menu.c 中的全局时间变量
extern int global_hour;
extern int global_minute;

// 初始化主界面
extern void menu_init(void);

// 释放主界面
extern void menu_deinit(void);

//应用回调函数
extern void map_btn_cb(lv_event_t *e);

extern void music_play_btn_cb(lv_event_t *e);

extern void phone_btn_cb(lv_event_t *e);

extern void quote_cb(lv_event_t *e);


// 更新时间
extern void menu_update_time(const char *time);

// 更新速度
extern void menu_update_speed(int speed);

// 更新温度
extern void menu_update_temp(int temp);

// 更新音乐信息
extern void menu_update_music(music_list_p head);

extern int music_count;



#endif // MENU_H
