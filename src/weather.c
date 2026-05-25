#include "../include/weather.h"
#include "../include/net.h"
#include "../include/logo.h"
#include "cJSON.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// ================================
// 全局天气数据（供UI使用）
// ================================
static weather_data_t g_weather = {0};

// ================================
// 获取天气数据（供UI使用）
// ================================
void get_weather_data(weather_data_t *data) {
    if (data) {
        memcpy(data, &g_weather, sizeof(weather_data_t));
    }
}

// ================================
// 查询天气信息
// city: 城市编码（如 "440100" 表示广州）
// 返回: 0 = 成功, -1 = 失败
// ================================
int get_weather(const char *city) {
    // 重置数据有效性
    memset(&g_weather, 0, sizeof(weather_data_t));
    g_weather.is_valid = 0;

    if (!city || strlen(city) == 0) {
        printf("[天气] 城市编码为空\n");
        return -1;
    }

    // 构建请求URL
    char url[256];
    snprintf(url, sizeof(url),
             "http://restapi.amap.com/v3/weather/weatherInfo?city=%s&key=81a2b5480323fbdfa5ede994d6f32139&extensions=base",
             city);

    printf("[天气] 请求URL: %s\n", url);

    // 发起HTTP请求
    char *response = NULL;
    int content_len = 0;
    int ret = http_get(url, &response, &content_len);

    if (ret != 0 || !response) {
        printf("[天气] HTTP请求失败\n");
        return -1;
    }

    // 跳过HTTP headers，找到JSON数据起始位置
    char *json_start = strstr(response, "{");
    if (!json_start) {
        printf("[天气] 未找到JSON数据\n");
        free(response);
        return -1;
    }

    printf("[天气] JSON数据: %s\n", json_start);

    // 解析JSON响应
    cJSON *root = cJSON_Parse(json_start);
    if (!root) {
        printf("[天气] JSON解析失败\n");
        free(response);
        return -1;
    }

    // 检查状态码
    cJSON *status_item = cJSON_GetObjectItem(root, "status");
    if (!status_item || status_item->valuestring == NULL || strcmp(status_item->valuestring, "1") != 0) {
        printf("[天气] API返回失败\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }

    // 获取天气数据列表
    cJSON *lives = cJSON_GetObjectItem(root, "lives");
    if (!lives || !cJSON_IsArray(lives)) {
        printf("[天气] 未找到天气数据\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }

    // 获取第一条天气数据
    cJSON *live = cJSON_GetArrayItem(lives, 0);
    if (!live) {
        printf("[天气] 天气数据为空\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }

    // 解析并保存天气信息到全局变量
    cJSON *item;

    item = cJSON_GetObjectItem(live, "city");
    if (item && item->valuestring) strncpy(g_weather.city, item->valuestring, sizeof(g_weather.city) - 1);

    item = cJSON_GetObjectItem(live, "weather");
    if (item && item->valuestring) strncpy(g_weather.weather, item->valuestring, sizeof(g_weather.weather) - 1);

    item = cJSON_GetObjectItem(live, "temperature");
    if (item && item->valuestring) strncpy(g_weather.temperature, item->valuestring, sizeof(g_weather.temperature) - 1);

    item = cJSON_GetObjectItem(live, "winddirection");
    if (item && item->valuestring) strncpy(g_weather.wind_direction, item->valuestring, sizeof(g_weather.wind_direction) - 1);

    item = cJSON_GetObjectItem(live, "windpower");
    if (item && item->valuestring) strncpy(g_weather.wind_power, item->valuestring, sizeof(g_weather.wind_power) - 1);

    item = cJSON_GetObjectItem(live, "humidity");
    if (item && item->valuestring) strncpy(g_weather.humidity, item->valuestring, sizeof(g_weather.humidity) - 1);

    g_weather.is_valid = 1;

    // 打印天气信息
    printf("\n");
    printf("╔════════════════════════════════════╗\n");
    printf("║           天气信息                 ║\n");
    printf("╠════════════════════════════════════╣\n");
    printf("║ 城市     : %-20s ║\n", g_weather.city);
    printf("║ 天气     : %-20s ║\n", g_weather.weather);
    printf("║ 温度     : %-20s°C ║\n", g_weather.temperature);
    printf("║ 风向     : %-20s ║\n", g_weather.wind_direction);
    printf("║ 风力     : %-20s ║\n", g_weather.wind_power);
    printf("║ 湿度     : %-20s%% ║\n", g_weather.humidity);
    printf("╚════════════════════════════════════╝\n");
    printf("\n");

    // 清理资源
    cJSON_Delete(root);
    free(response);

    return 0;
}