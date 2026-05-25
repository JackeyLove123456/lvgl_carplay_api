#ifndef LOGO_H
#define LOGO_H

#include "lvgl/lvgl.h"
#include "lvgl/demos/lv_demos.h"
#include "lv_drivers/display/fbdev.h"
#include "lv_drivers/indev/evdev.h"
#include <unistd.h>
#include <pthread.h>
#include <time.h>
#include <sys/time.h>
#include <stdio.h>
//#include "lv_font_source_han_sans_bold.h" //中文字体的头文件

#include "menu.h"

extern void lv_tao_gif_4(void);

// ================================
// 设备位置信息结构体
// ================================
typedef struct {
    double lon;          // 中心经度
    double lat;          // 中心纬度
    char adcode[16];     // 区域编码（如 "440100" 表示广州）
} device_location_t;

// 全局变量：设备当前位置信息
extern device_location_t g_device_location;

// 获取设备位置并计算中心经纬度
extern void get_device_location(void);


#endif