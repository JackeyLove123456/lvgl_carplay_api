#ifndef WEATHER_H
#define WEATHER_H

#include <stddef.h>

// ================================
// 天气数据结构体
// ================================
typedef struct {
    char city[32];
    char weather[32];
    char temperature[16];
    char wind_direction[16];
    char wind_power[16];
    char humidity[16];
    int is_valid;
} weather_data_t;

// ================================
// 天气查询函数
// ================================

/**
 * @brief 查询天气信息并保存到全局变量
 * @param city 城市编码（如 "440100" 表示广州）
 * @return 0 = 成功, -1 = 失败
 */
int get_weather(const char *city);

/**
 * @brief 获取天气数据（供UI使用）
 * @param data 输出参数，存储天气数据
 */
void get_weather_data(weather_data_t *data);

#endif // WEATHER_H