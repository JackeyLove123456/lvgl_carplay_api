#ifndef __APP_H__
#define __APP_H__

#include <stdio.h>
#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>

#include "menu.h"
#include "lv_font_source_han_sans_bold.h"
#include <stdlib.h>
#include <string.h>

// 顶部图标
#define top_icon_start 1

// 旋转专辑封面
#define spin_album_art 1

// 地图应用启动函数
//extern void map_start(void);

// 引言应用启动函数
extern void quote_start(void);

// 电话应用启动函数
extern void phone_start(void);

// 音乐应用启动函数
//extern void music_start(void);

// 停止音乐播放器定时器
extern void music_stop_timers(void);

//应用列表启动函数
extern void applist_start(void);

// 设置应用启动函数
extern void set_start(void);

// 返回按钮事件处理函数
void back_event_handler(lv_event_t *e);

#endif