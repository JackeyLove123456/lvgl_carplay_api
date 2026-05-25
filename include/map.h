#ifndef __MAP_H__
#define __MAP_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <sys/stat.h>
#include <fcntl.h>

#include "app.h"
#include "cJSON.h"
#include "lvgl/lvgl.h"
#include "logo.h"  // 使用 logo.c 中定义的全局经纬度变量

#define AMAP_WEB_KEY "81a2b5480323fbdfa5ede994d6f32139"
// 地图默认尺寸（和你屏幕匹配，比如800x480）
#define MAP_WIDTH  800
#define MAP_HEIGHT 480
// 默认经纬度（使用 logo.c 中获取的设备位置）
#define DEFAULT_LON g_device_location.lon
#define DEFAULT_LAT g_device_location.lat
// HTTP超时时间
#define HTTP_TIMEOUT 10

void map_start(void);

#endif