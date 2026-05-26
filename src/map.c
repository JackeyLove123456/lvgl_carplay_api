#include "../include/map.h"
#include "../include/net.h"
#include "../lv_chinese_ime-master/lv_chinese_ime.h"  // 添加拼音键盘头文件

// 前置声明
void map_refresh(double lon, double lat);
int amap_geocode(const char *address, double *lon, double *lat);
int amap_geocode_ext(const char *address, double *lon, double *lat, char *adcode);

// 全局地图对象（方便后续刷新）
lv_obj_t *map_img = NULL;
lv_obj_t *search_input = NULL;
lv_obj_t *search_btn = NULL;
lv_obj_t *kb = NULL;  // 键盘对象

// 清理函数，返回时调用
void map_cleanup(void) {
    map_img = NULL;
    search_input = NULL;
    search_btn = NULL;
    kb = NULL;
}

// 键盘事件回调
static void ta_event_cb(lv_event_t * e) {
    lv_event_code_t code = lv_event_get_code(e);
    lv_obj_t * ta = lv_event_get_target(e);
    
    if(code == LV_EVENT_FOCUSED) {
        // 输入框获得焦点，显示键盘
        if(kb != NULL) {
            lv_keyboard_set_textarea(kb, ta);
            lv_obj_clear_flag(kb, LV_OBJ_FLAG_HIDDEN);
        }
    }
    else if(code == LV_EVENT_DEFOCUSED) {
        // 输入框失去焦点，隐藏键盘
        if(kb != NULL) {
            lv_keyboard_set_textarea(kb, NULL);
            lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        }
    }
    else if(code == LV_EVENT_READY) {
        // 用户点击键盘上的OK按钮，执行搜索
        const char *search_text = lv_textarea_get_text(ta);
        if (search_text && strlen(search_text) > 0) {
            double lon, lat;
            char adcode[100] = {0};
            if (amap_geocode_ext(search_text, &lon, &lat, adcode) == 0) {
                map_refresh(lon, lat);
            } else {
                printf("Search failed for: %s\n", search_text);
            }
        }
        // 隐藏键盘
        if(kb != NULL) {
            lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
        }
    }
}

// ------------------------------
// 高德静态地图API URL拼接（使用HTTP避免TLS复杂性）
// ------------------------------
void amap_build_static_map_url(char *url, size_t url_len, double lon, double lat) {
    snprintf(url, url_len,
        "http://restapi.amap.com/v3/staticmap?"
        "key=%s&location=%.6f,%.6f&zoom=13&size=%d*%d&scale=1"
        "&markers=mid,,A:%.6f,%.6f", // 标记当前位置
        AMAP_WEB_KEY, lon, lat, MAP_WIDTH, MAP_HEIGHT, lon, lat);
    printf("url: %s\n", url);
}

// ------------------------------
// 辅助函数：检查是否是JSON错误响应
// ------------------------------
static int is_json_error(const char *body) {
    // 检查是否包含错误JSON
    if (strstr(body, "\"status\":\"0\"") != NULL ||
        strstr(body, "\"infocode\":\"200003\"") != NULL) {
        return 1;
    }
    return 0;
}

// ------------------------------
// 3. HTTP请求地图图片并保存到文件（完整实现）
// ------------------------------
int amap_download_map(const char *url, const char *save_path) {
    char *response = NULL;
    int content_len = 0;
    
    printf("Start downloading map: %s\n", url);
    
    // 发送HTTP请求
    if (http_get(url, &response, &content_len) != 0) {
        printf("HTTP request failed\n");
        return -1;
    }
    
    // 查找HTTP响应头结束位置（优先查找 \r\n\r\n，其次是 \n\n）
    char *body_start = strstr(response, "\r\n\r\n");
    int header_sep_len = 4;
    if (!body_start) {
        body_start = strstr(response, "\n\n");
        header_sep_len = 2;
        if (!body_start) {
            printf("response format error: cannot find header separator\n");
            // 打印前200字节调试
            printf("Response first 200 bytes: ");
            for (int i = 0; i < content_len && i < 200; i++) {
                if (response[i] == '\r') printf("\\r");
                else if (response[i] == '\n') printf("\\n");
                else if (response[i] >= 32 && response[i] <= 126) printf("%c", response[i]);
                else printf("\\x%02X", (unsigned char)response[i]);
            }
            printf("\n");
            free(response);
            return -1;
        }
    }
    body_start += header_sep_len;
    int body_len = content_len - (body_start - response);
    
    // 检查是否是分块传输编码
    char *transfer_encoding = strstr(response, "Transfer-Encoding:");
    if (transfer_encoding && strstr(transfer_encoding, "chunked")) {
        printf("Warning: Response uses chunked transfer encoding, need to decode\n");
        // 简单的分块解码实现
        char *decoded_body = (char*)malloc(content_len);
        char *dst = decoded_body;
        char *src = body_start;
        int decoded_len = 0;
        
        while (src < response + content_len) {
            // 读取块大小（十六进制）
            char chunk_size_str[16] = {0};
            int i = 0;
            while (src < response + content_len && *src != '\r' && *src != '\n') {
                if (i < 15) chunk_size_str[i++] = *src++;
                else break;
            }
            // 跳过换行
            while (src < response + content_len && (*src == '\r' || *src == '\n')) src++;
            
            // 解析块大小
            int chunk_size = strtol(chunk_size_str, NULL, 16);
            if (chunk_size == 0) break; // 最后一个块
            
            // 复制块数据
            if (src + chunk_size <= response + content_len) {
                memcpy(dst, src, chunk_size);
                dst += chunk_size;
                decoded_len += chunk_size;
            }
            src += chunk_size;
            
            // 跳过块后的换行
            while (src < response + content_len && (*src == '\r' || *src == '\n')) src++;
        }
        
        // 更新body指针和长度
        body_start = decoded_body;
        body_len = decoded_len;
        // 保存原始response以便后续free
        free(response);
        response = decoded_body;
    }
    
    // 调试：打印body前8字节（PNG签名应该是 89 50 4E 47 0D 0A 1A 0A）
    printf("Body first 8 bytes (hex): ");
    for (int i = 0; i < 8 && i < body_len; i++) {
        printf("%02X ", (unsigned char)body_start[i]);
    }
    printf("\n");
    
    // 检查PNG签名
    unsigned char png_signature[] = {0x89, 0x50, 0x4E, 0x47, 0x0D, 0x0A, 0x1A, 0x0A};
    if (body_len >= 8 && memcmp(body_start, png_signature, 8) != 0) {
        printf("Error: Invalid PNG signature!\n");
        // 打印实际的签名
        printf("Expected: 89 50 4E 47 0D 0A 1A 0A (PNG signature)\n");
        printf("Got: ");
        for (int i = 0; i < 8 && i < body_len; i++) {
            printf("%02X ", (unsigned char)body_start[i]);
        }
        printf("\n");
        free(response);
        return -1;
    }
    
    // 检查是否是JSON错误响应
    if (is_json_error(body_start)) {
        printf("API error: %s\n", body_start);
        free(response);
        return -1;
    }
    
    // 如果body长度太小，可能是错误响应
    if (body_len < 50) {
        printf("Warning: body is too small (%d bytes). Content: ", body_len);
        for (int i = 0; i < body_len && i < 100; i++) {
            printf("%c", body_start[i]);
        }
        printf("\n");
        free(response);
        return -1;
    }
    
    // 检查内容类型（PNG图片）
    char *content_type = strstr(response, "Content-Type:");
    if (content_type) {
        content_type += 13; // 跳过 "Content-Type:"
        if (strstr(content_type, "image/png") == NULL &&
                strstr(content_type, "image/jpeg") == NULL) {
                printf("response is not an image, content: %s\n", body_start);
                free(response);
                return -1;
            }
    }
    
    // 写入文件
    FILE *fp = fopen(save_path, "wb");
    if (!fp) {
        printf("file open failed: %s\n", save_path);
        free(response);
        return -1;
    }
    
    size_t written = fwrite(body_start, 1, body_len, fp);
    fclose(fp);

    // ==============================================
    // ✅【关键】自动给权限 777，LVGL 才能读取
    // ==============================================
    chmod(save_path, 0777);

    free(response);
    
    if (written != body_len) {
        printf("file write failed\n");
        return -1;
    }
    
    printf("Map downloaded successfully, size: %d bytes\n", (int)written);
    return 0;
}

// ------------------------------
// 搜索栏回调函数
// ------------------------------
static void search_event_handler(lv_event_t *e) {
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_CLICKED) {
        lv_obj_t *search_input = lv_event_get_user_data(e);
        const char *search_text = lv_textarea_get_text(search_input);
        
        if (search_text && strlen(search_text) > 0) {
            double lon, lat;
            
            // 尝试地理编码
            char adcode[100] = {0};
            if (amap_geocode_ext(search_text, &lon, &lat, adcode) == 0) {
                
                // 更新设备位置信息
                g_device_location.lon = lon;
                g_device_location.lat = lat;
                if (strlen(adcode) > 0) {
                    strncpy(g_device_location.adcode, adcode, sizeof(g_device_location.adcode) - 1);
                }
                
                printf("[地图] 搜索成功，更新设备位置：经度%.6f, 纬度%.6f, 区域编码%s\n", 
                       g_device_location.lon, g_device_location.lat, g_device_location.adcode);
                
                // 刷新地图显示
                map_refresh(lon, lat);
            } else {
                printf("Search failed for: %s\n", search_text);
            }
        }
    }
}

// ------------------------------
// 4. 刷新LVGL地图显示
// ------------------------------
void map_refresh(double lon, double lat) {
    char map_url[512];
    const char *map_save_path = "/IOT/tao/picture/amap_map.png";
    char map_path[512];
    // 拼接高德地图API URL
    amap_build_static_map_url(map_url, sizeof(map_url), lon, lat);
    printf("Request map URL: %s\n", map_url);
    
    // 下载地图图片
    if (amap_download_map(map_url, map_save_path) != 0) {
        printf("Map download failed, using default image\n");
        return;
    }
    
    // 更新LVGL图片源
    if (map_img != NULL) {
        snprintf(map_path, sizeof(map_path), "S:%s", map_save_path);
        lv_img_set_src(map_img, map_path);
        lv_obj_invalidate(map_img); // 强制刷新显示
    }
}

// ------------------------------
// 辅助函数：地理编码API（地址转经纬度）
// ------------------------------
int amap_geocode(const char *address, double *lon, double *lat) {
    char url[1024];
    char *response = NULL;
    int content_len = 0;
    
    // 构建地理编码API请求URL
    snprintf(url, sizeof(url),
        "http://restapi.amap.com/v3/geocode/geo?"
        "key=%s&address=%s",
        AMAP_WEB_KEY, address);
    
    printf("Geocode request: %s\n", url);
    
    // 发送HTTP请求
    if (http_get(url, &response, &content_len) != 0) {
        printf("Geocode HTTP request failed\n");
        return -1;
    }
    
    // 查找响应体开始位置
    char *body_start = strstr(response, "\r\n\r\n");
    if (!body_start) body_start = strstr(response, "\n\n");
    if (!body_start) {
        printf("Geocode response format error\n");
        free(response);
        return -1;
    }
    body_start += (body_start[1] == '\n') ? 2 : 4;
    
    // 解析JSON响应
    cJSON *root = cJSON_Parse(body_start);
    if (!root) {
        printf("Failed to parse geocode JSON\n");
        free(response);
        return -1;
    }
    
    // 检查状态码
    cJSON *status = cJSON_GetObjectItem(root, "status");
    if (!status || status->valuestring == NULL || strcmp(status->valuestring, "1") != 0) {
        cJSON *info = cJSON_GetObjectItem(root, "info");
        printf("Geocode API error: %s\n", info ? info->valuestring : "unknown");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    // 提取经纬度
    cJSON *geocodes = cJSON_GetObjectItem(root, "geocodes");
    if (!geocodes || !cJSON_IsArray(geocodes) || cJSON_GetArraySize(geocodes) == 0) {
        printf("No geocode results\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    cJSON *first_result = cJSON_GetArrayItem(geocodes, 0);
    cJSON *location = cJSON_GetObjectItem(first_result, "location");
    if (!location || location->valuestring == NULL) {
        printf("No location found in geocode result\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    // 解析经纬度
    if (sscanf(location->valuestring, "%lf,%lf", lon, lat) != 2) {
        printf("Failed to parse location: %s\n", location->valuestring);
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    printf("Geocode success: %s -> lon=%.6f, lat=%.6f\n", address, *lon, *lat);
    
    cJSON_Delete(root);
    free(response);
    return 0;
}

int amap_geocode_ext(const char *address, double *lon, double *lat, char *adcode) {
    char url[1024];
    char *response = NULL;
    int content_len = 0;
    
    // 构建地理编码API请求URL
    snprintf(url, sizeof(url),
        "http://restapi.amap.com/v3/geocode/geo?"
        "key=%s&address=%s",
        AMAP_WEB_KEY, address);
    
    printf("Geocode request: %s\n", url);
    
    // 发送HTTP请求
    if (http_get(url, &response, &content_len) != 0) {
        printf("Geocode HTTP request failed\n");
        return -1;
    }
    
    // 查找响应体开始位置
    char *body_start = strstr(response, "\r\n\r\n");
    if (!body_start) body_start = strstr(response, "\n\n");
    if (!body_start) {
        printf("Geocode response format error\n");
        free(response);
        return -1;
    }
    body_start += (body_start[1] == '\n') ? 2 : 4;
    
    // 解析JSON响应
    cJSON *root = cJSON_Parse(body_start);
    if (!root) {
        printf("Failed to parse geocode JSON\n");
        free(response);
        return -1;
    }
    
    // 检查状态码
    cJSON *status = cJSON_GetObjectItem(root, "status");
    if (!status || status->valuestring == NULL || strcmp(status->valuestring, "1") != 0) {
        cJSON *info = cJSON_GetObjectItem(root, "info");
        printf("Geocode API error: %s\n", info ? info->valuestring : "unknown");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    // 提取经纬度
    cJSON *geocodes = cJSON_GetObjectItem(root, "geocodes");
    if (!geocodes || !cJSON_IsArray(geocodes) || cJSON_GetArraySize(geocodes) == 0) {
        printf("No geocode results\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    cJSON *first_result = cJSON_GetArrayItem(geocodes, 0);
    // 获取区域编码
    if (adcode) {
        cJSON *adcode_item = cJSON_GetObjectItem(first_result, "adcode");
        if (adcode_item && adcode_item->valuestring) {
            strncpy(adcode, adcode_item->valuestring, 15);
        }
    }

    cJSON *location = cJSON_GetObjectItem(first_result, "location");
    if (!location || location->valuestring == NULL) {
        printf("No location found in geocode result\n");
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    // 解析经纬度
    if (sscanf(location->valuestring, "%lf,%lf", lon, lat) != 2) {
        printf("Failed to parse location: %s\n", location->valuestring);
        cJSON_Delete(root);
        free(response);
        return -1;
    }
    
    printf("Geocode success: %s -> lon=%.6f, lat=%.6f, adcode=%s\n", address, *lon, *lat, adcode);
    
    cJSON_Delete(root);
    free(response);
    return 0;
}

// ------------------------------
// 5. 你的原map_start函数改造
// ------------------------------
void map_start(void) {
    // 清理旧的全局变量（以防返回后再次进入）
    map_cleanup();
    
    // 先创建地图图片对象
    map_img = lv_img_create(lv_scr_act());
    lv_obj_set_pos(map_img, 0, 0);
    
    // 初始加载默认位置的地图
    map_refresh(g_device_location.lon, g_device_location.lat);
    printf("当前经纬度为：经度：%lf，维度： %lf\n",g_device_location.lon, g_device_location.lat);
    printf("Loading Amap\n");

    // -------------- 返回按钮 --------------
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    lv_obj_add_flag(back_btn, LV_OBJ_FLAG_FLOATING);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_move_foreground(back_btn);
    
    // -------------- 搜索栏 --------------
    // 创建搜索输入框（使用全局变量）
    search_input = lv_textarea_create(lv_scr_act());
    lv_obj_set_size(search_input, 300, 40);
    lv_obj_set_pos(search_input, 150, 20);
    lv_textarea_set_placeholder_text(search_input, "search location...");
    lv_obj_set_style_bg_color(search_input, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_border_width(search_input, 1, 0);
    lv_obj_set_style_border_color(search_input, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_radius(search_input, 5, 0);
    lv_obj_add_flag(search_input, LV_OBJ_FLAG_FLOATING);
    
    // 添加键盘事件监听
    lv_obj_add_event_cb(search_input, ta_event_cb, LV_EVENT_ALL, NULL);
    
    // 创建搜索按钮（使用全局变量）
    search_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(search_btn, 60, 40);
    lv_obj_set_pos(search_btn, 460, 20);
    lv_obj_set_style_bg_color(search_btn, lv_color_hex(0x007BFF), 0);
    lv_obj_set_style_radius(search_btn, 5, 0);
    lv_obj_add_flag(search_btn, LV_OBJ_FLAG_FLOATING);
    
    lv_obj_t *search_label = lv_label_create(search_btn);
    lv_label_set_text(search_label, "search");
    lv_obj_set_style_text_font(search_label, &lv_font_montserrat_14, 0);
    lv_obj_center(search_label);
    
    // 绑定搜索事件（将输入框作为用户数据传递）
    lv_obj_add_event_cb(search_btn, search_event_handler, LV_EVENT_CLICKED, search_input);
    
    // 将搜索栏提升到顶层
    lv_obj_move_foreground(search_input);
    lv_obj_move_foreground(search_btn);
    
    // 创建键盘（初始隐藏）
    kb = lv_keyboard_create(lv_scr_act());
    lv_obj_set_size(kb, 800, 240);
    lv_obj_align(kb, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_add_flag(kb, LV_OBJ_FLAG_HIDDEN);
}