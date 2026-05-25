#include "../include/logo.h"
#include "../include/menu.h"
#include "../include/net.h"
#include "../include/weather.h"
#include <string.h>
#include <stdlib.h>
#include <stdio.h>

// ================================
// 全局变量：设备当前位置信息
// ================================
device_location_t g_device_location = {
    .lon = 113.389394,    // 默认中心经度（广州）
    .lat = 23.156538,     // 默认中心纬度（广州）
    .adcode = "440100"    // 默认中心区域编码（广州）
};

lv_timer_t * boot_timer = NULL;
lv_obj_t *gif1 = NULL;

// 定时器回调函数，用于关闭开机界面并显示主界面
static void boot_timer_cb(lv_timer_t * timer)
{

    // 删除gif图
    if(gif1) 
    {
        printf("delete gif1111111\n");
        lv_obj_del(gif1);
        printf("delete gif1\n");
        gif1 = NULL;
    }

    // 停止并删除定时器
    if(boot_timer) 
    {
        printf("delete boot_timer1111111\n");
        lv_timer_del(boot_timer);
        printf("delete boot_timer\n");
        boot_timer = NULL;
    }

    // 显示主界面
    //lv_tao_main_page();
    //btn_wind();
    menu_init();
}

// 显示开机UI界面
void lv_tao_gif_4(void)
{
    
    /*
    // 显示GIF图片
    lv_obj_t * gif4 = lv_gif_create(boot_win);
    lv_obj_set_pos(gif4, 0, 0);//坐标(0,0)
    //lv_obj_set_size(gif4, 800, 480);//大小为800*480
    lv_gif_set_src(gif4, "S:/IOT/tao/picture/kawa.gif");
    printf("show gif\n");
    */

    gif1 = lv_gif_create(lv_scr_act());
    //设置gif图的坐标位置
    lv_obj_set_pos(gif1,0,0);
    //lv_obj_align(gif1, LV_ALIGN_RIGHT_MID, -20, 0); //在起始坐标的位置左移20
    //设置gif图的路径
    lv_gif_set_src(gif1,"S:/IOT/tao/picture/logo.gif");
    printf("show gif\n");

    // 创建定时器，用于延时，2秒后切换到主界面
    boot_timer = lv_timer_create(boot_timer_cb, 2000, NULL);
    
    // 获取设备位置（在启动时执行）
    get_device_location();

    // 显示天气信息
    get_weather(g_device_location.adcode);
}

// ================================
// 获取设备位置并计算中心经纬度
// API: https://restapi.amap.com/v3/ip?key=81a2b5480323fbdfa5ede994d6f32139
// ================================
void get_device_location(void) {
    printf("【获取设备位置】开始...\n");
    
    char *response = NULL;
    int content_len = 0;
    
    // 调用高德API获取IP位置
    const char *url = "http://restapi.amap.com/v3/ip?key=81a2b5480323fbdfa5ede994d6f32139";
    
    if (http_get(url, &response, &content_len) != 0 || !response) {
        printf("【获取设备位置】HTTP请求失败，使用默认位置\n");
        return;
    }
    
    printf("【获取设备位置】响应: %s\n", response);
    
    // 解析JSON响应
    // 响应格式示例: {"status":"1","info":"OK","infocode":"10000","province":"广东省","city":"广州市","adcode":"440100","rectangle":"113.1017375,22.93212254;113.6770499,23.3809537"}
    char *rectangle_start = strstr(response, "\"rectangle\":\"");
    if (!rectangle_start) {
        printf("【获取设备位置】解析rectangle失败\n");
        free(response);
        return;
    }
    
    rectangle_start += 13;
    char *rectangle_end = strchr(rectangle_start, '"');
    if (!rectangle_end) {
        printf("【获取设备位置】找不到rectangle结束符\n");
        free(response);
        return;
    }
    
    // 提取rectangle字符串
    char rectangle[100] = {0};
    strncpy(rectangle, rectangle_start, rectangle_end - rectangle_start);
    
    printf("【获取设备位置】rectangle: %s\n", rectangle);
    
    // 解析格式: "左下经度,左下纬度;右上经度,右上纬度"
    // 示例: "113.1017375,22.93212254;113.6770499,23.3809537"
    
    double lon1, lat1, lon2, lat2;
    int ret = sscanf(rectangle, "%lf,%lf;%lf,%lf", &lon1, &lat1, &lon2, &lat2);
    
    if (ret != 4) {
        printf("【获取设备位置】解析经纬度失败\n");
        free(response);
        return;
    }
    
    printf("【获取设备位置】西南角: %.8f, %.8f\n", lon1, lat1);
    printf("【获取设备位置】东北角: %.8f, %.8f\n", lon2, lat2);
    
    // 计算中心经纬度（两个经纬度相加除以2）
    g_device_location.lon = (lon1 + lon2) / 2.0;
    g_device_location.lat = (lat1 + lat2) / 2.0;
    // 提取adcode（区域编码）
    char *adcode_start = strstr(response, "\"adcode\":\"");
    if (!adcode_start) {
        printf("【获取设备位置】解析adcode失败\n");
        free(response);
        return;
    }
    adcode_start += 10;
    char *adcode_end = strchr(adcode_start, '"');
    if (!adcode_end) {
        printf("【获取设备位置】找不到adcode结束符\n");
        free(response);
        return;
    }
    strncpy(g_device_location.adcode, adcode_start, adcode_end - adcode_start);
    printf("【获取设备位置】adcode: %s\n", g_device_location.adcode);
    
    printf("【获取设备位置】中心经纬度: %.8f, %.8f\n", g_device_location.lon, g_device_location.lat);
    
    free(response);
}