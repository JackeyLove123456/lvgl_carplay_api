/**
 * @file menu.c
 * @brief 主菜单界面模块
 * 
 * 实现车载系统的主界面，包含左侧应用图标栏、速度表、天气信息、
 * 音乐播放器和引用文字等组件。
 */
#include "../include/menu.h"
#include "../include/weather.h"

// 菜单UI全局对象
menu_ui_t menu_ui;

// 全局时间变量，用于在界面间传递
int global_hour = 7;
int global_minute = 55;

// 保存音乐播放状态的全局变量（用于界面切换时保存状态）
bool saved_is_playing = false;
music_list_p saved_current_music = NULL;

// 保存当前播放进度的全局变量
static int saved_current_time = 0;
static lv_timer_t *menu_music_timer = NULL;  // 菜单界面音乐进度定时器
music_list_p music_list_head = NULL;          // 音乐链表头节点

/**
 * @brief 菜单界面音乐定时器回调
 * 
 * 更新音乐播放进度，当歌曲播放完毕时自动切换到下一首。
 * 
 * @param timer 定时器对象
 */
static void menu_music_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && menu_ui.current_music) {
        menu_ui.current_time++;
        int total_time_sec = menu_ui.current_music->music.time;
        
        // 检查是否播放完毕
        if (menu_ui.current_time >= total_time_sec) {
            // 切换到下一首
            if (menu_ui.current_music->next_node) {
                menu_ui.current_music = menu_ui.current_music->next_node;
                
                // 如果跳转到了头节点（index=0，不存储实际音乐），继续跳转到下一首
                if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
                    menu_ui.current_music = menu_ui.current_music->next_node;
                }
            }
            
            // 重置播放进度
            menu_ui.current_time = 0;
            
            // 更新界面显示
            if (menu_ui.music_title_label) {
                lv_label_set_text(menu_ui.music_title_label, menu_ui.current_music->music.title);
            }
            if (menu_ui.music_artist_label) {
                lv_label_set_text(menu_ui.music_artist_label, menu_ui.current_music->music.artist);
            }
            if (menu_ui.music_album_art) {
                lv_img_set_src(menu_ui.music_album_art, menu_ui.current_music->music.img);
            }
        }
    }
}

/**
 * @brief 释放主界面资源
 * 
 * 停止定时器，保存音乐播放状态，清理界面控件。
 */
void menu_deinit(void) {
    // 停止音乐进度定时器
    if (menu_music_timer) {
        lv_timer_del(menu_music_timer);
        menu_music_timer = NULL;
    }
    
    // 保存音乐播放状态（用于返回时恢复）
    saved_is_playing = menu_ui.is_playing;
    saved_current_music = menu_ui.current_music;
    saved_current_time = menu_ui.current_time;
    
    // 重要：不清理屏幕！
    // music_start 会负责清理和重建 UI
    // 这里清理会导致 music_start 访问已删除的对象
}

/**
 * @brief 顶部图标点击回调函数
 * 
 * 点击顶部图标（显示时间和网络状态）时触发，跳转到设置界面。
 * 
 * @param e 事件对象
 */
void top_icon_cb(lv_event_t *e) {
    printf("top icon clicked\n");
    menu_deinit();
    set_start();
}

/**
 * @brief 地图图标点击回调函数
 * 
 * 点击地图图标时触发，跳转到地图界面。
 * 
 * @param e 事件对象
 */
void map_btn_cb(lv_event_t *e) {
    printf("map btn clicked\n");
    menu_deinit();
    map_start();
}

/**
 * @brief 音乐按钮点击回调函数
 * 
 * 点击音乐图标时触发，跳转到音乐播放界面。
 * 
 * @param e 事件对象
 */
void music_play_btn_cb(lv_event_t *e) {
    printf("music play btn clicked\n");
    menu_deinit();
    music_start();
}

/**
 * @brief 电话按钮点击回调函数
 * 
 * 点击电话图标时触发，跳转到电话界面。
 * 
 * @param e 事件对象
 */
void phone_btn_cb(lv_event_t *e) {
    printf("phone btn clicked\n");
    menu_deinit();
    phone_start();
}

/**
 * @brief 天气按钮点击回调函数
 * 
 * 点击天气区域时触发（预留功能）。
 * 
 * @param e 事件对象
 */
void weather_btn_cb(lv_event_t *e) {
    printf("weather btn clicked\n");
}

/**
 * @brief 应用列表点击回调函数
 * 
 * 点击应用列表图标时触发，跳转到应用列表界面。
 * 
 * @param e 事件对象
 */
static void app_list_cb(lv_event_t *e) {
    menu_deinit();
    applist_start();
    printf("app list clicked\n");
}

/**
 * @brief 引用文字点击回调函数
 * 
 * 点击引用文字区域时触发，跳转到小说阅读界面。
 * 
 * @param e 事件对象
 */
void quote_cb(lv_event_t *e) {
    printf("quote btn clicked\n");
    menu_deinit();
    quote_start();
}


/**
 * @brief 创建左侧应用图标栏
 * 
 * 创建左侧导航栏，包含时间显示、网络状态和应用图标（地图、音乐、电话、应用列表）。
 */
static void create_app_icons(void) {
    // 创建左侧背景区域
    lv_obj_t *left_bg = lv_obj_create(menu_ui.screen);
    lv_obj_set_size(left_bg, 100, 480);
    lv_obj_set_pos(left_bg, 0, 0);
    lv_obj_set_style_bg_color(left_bg, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(left_bg, 0, 0);

    // 创建按钮按下样式（缩放效果）
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    lv_style_set_transform_zoom(&style_pressed, 281);  // 设置按下状态的缩放变换

    /*----------------------------顶部图标(显示时间以及网络状态)----------------------------*/
    lv_obj_t *top_icon = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(top_icon, 100, 60);
    lv_obj_set_pos(top_icon, 0, 0);
    lv_obj_set_style_radius(top_icon, 15, 0);
    lv_obj_set_style_bg_color(top_icon, lv_color_hex(0x1A1A1A), 0); // 设置与左侧背景相同的颜色
    
    // 设置白色外轮廓
    lv_obj_set_style_border_width(top_icon, 2, 0);
    lv_obj_set_style_border_color(top_icon, lv_color_hex(0xFFFFFF), 0); 

    // 时间显示标签
    menu_ui.time_label = lv_label_create(menu_ui.screen);
    char time_str[20];
    sprintf(time_str, "%02d:%02d", global_hour, global_minute);
    lv_label_set_text(menu_ui.time_label, time_str);
    lv_obj_set_pos(menu_ui.time_label, 20, 20);
    lv_obj_set_style_text_color(menu_ui.time_label, lv_color_hex(0xFFFFFF), 0);
    
    // 网络状态标签
    menu_ui.network_label = lv_label_create(menu_ui.screen);
    lv_label_set_text(menu_ui.network_label, "4G LTE");
    lv_obj_set_pos(menu_ui.network_label, 20, 40);
    lv_obj_set_style_text_color(menu_ui.network_label, lv_color_hex(0xAAAAAA), 0);

    // 添加点击事件（跳转到设置界面）
    lv_obj_add_event_cb(top_icon, top_icon_cb, LV_EVENT_CLICKED, NULL);

    /*----------------------------地图图标(使用图像按键)----------------------------*/
    lv_obj_t *map_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(map_btn, 60, 60);
    lv_obj_set_pos(map_btn, 20, 100);
    lv_obj_set_style_radius(map_btn, 15, 0);
    lv_obj_add_style(map_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(map_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/map.png", NULL);
    lv_obj_add_event_cb(map_btn, map_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------音乐图标(使用图像按键)----------------------------*/
    lv_obj_t *music_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(music_btn, 60, 60);
    lv_obj_set_pos(music_btn, 20, 180);
    lv_obj_set_style_radius(music_btn, 15, 0);
    lv_obj_add_style(music_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(music_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/music.png", NULL);
    lv_obj_add_event_cb(music_btn, music_play_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------电话图标(使用图像按键)----------------------------*/
    lv_obj_t *phone_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(phone_btn, 60, 60);
    lv_obj_set_pos(phone_btn, 20, 260);
    lv_obj_set_style_radius(phone_btn, 15, 0);
    lv_obj_add_style(phone_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(phone_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/phone.png", NULL);
    lv_obj_add_event_cb(phone_btn, phone_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------应用列表图标(使用图像按键)----------------------------*/
    lv_obj_t *app_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(app_btn, 60, 60);
    lv_obj_set_pos(app_btn, 20, 340);
    lv_obj_set_style_radius(app_btn, 15, 0);
    lv_obj_add_style(app_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(app_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/app.png", NULL);
    lv_obj_add_event_cb(app_btn, app_list_cb, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 创建速度表组件
 * 
 * 创建圆形速度表，显示当前车速和单位。
 */
static void create_speed_meter(void) {
    // 速度表圆形背景
    menu_ui.speed_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.speed_bg, 200, 200);
    lv_obj_set_pos(menu_ui.speed_bg, 180, 100);
    lv_obj_set_style_radius(menu_ui.speed_bg, 100, 0);  // 圆形
    lv_obj_set_style_bg_color(menu_ui.speed_bg, lv_color_hex(0x222222), 0);
    
    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.speed_bg, 2, 0);
    lv_obj_set_style_border_color(menu_ui.speed_bg, lv_color_hex(0xFFFFFF), 0); 

    // 速度值显示
    menu_ui.speed_label = lv_label_create(menu_ui.speed_bg);
    lv_label_set_text(menu_ui.speed_label, "96");
    lv_obj_align(menu_ui.speed_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(menu_ui.speed_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(menu_ui.speed_label, lv_color_hex(0xFFFFFF), 0);
    
    // km/h 单位标签
    lv_obj_t *speed_unit = lv_label_create(menu_ui.speed_bg);
    lv_label_set_text(speed_unit, "km/h");
    lv_obj_align(speed_unit, LV_ALIGN_CENTER, 0, 30);
    lv_obj_set_style_text_color(speed_unit, lv_color_hex(0xFFFFFF), 0);
}

/**
 * @brief 创建车辆图标组件
 * 
 * 创建车辆图片展示区域，用于显示车辆状态或进入车辆设置。
 */
static void create_car(void) {
    // 创建按钮按下样式
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    lv_style_set_transform_zoom(&style_pressed, 281);
    
    // 车辆图标（使用图像按钮）
    menu_ui.car_image = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.car_image, 120, 200);
    lv_obj_set_pos(menu_ui.car_image, 390, 100);
    lv_obj_add_style(menu_ui.car_image, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(menu_ui.car_image, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/car.png", NULL);
}

/**
 * @brief 创建天气信息组件
 * 
 * 创建天气显示区域，包含温度、天气图标和天气描述。
 */
static void create_weather_info(void) {
    // 获取天气数据（使用设备位置的区域编码）
    get_weather(g_device_location.adcode);

    // 获取缓存的天气数据
    weather_data_t weather_data = {0};
    get_weather_data(&weather_data);

    // 天气背景容器
    menu_ui.weather_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.weather_bg, 200, 200);
    lv_obj_set_pos(menu_ui.weather_bg, 520, 100);
    lv_obj_set_style_radius(menu_ui.weather_bg, 5, 0);
    lv_obj_set_style_bg_color(menu_ui.weather_bg, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.weather_bg, 2, 0);
    lv_obj_set_style_border_color(menu_ui.weather_bg, lv_color_hex(0xFFFFFF), 0); 

    // 温度值显示
    char temp_text[32];
    if (weather_data.is_valid && strlen(weather_data.temperature) > 0) {
        snprintf(temp_text, sizeof(temp_text), "%s°C", weather_data.temperature);
    } else {
        snprintf(temp_text, sizeof(temp_text), "--°C");
    }
    menu_ui.temp_label = lv_label_create(menu_ui.weather_bg);
    lv_label_set_text(menu_ui.temp_label, temp_text);
    lv_obj_align(menu_ui.temp_label, LV_ALIGN_TOP_MID, 0, 15);
    lv_obj_set_style_text_font(menu_ui.temp_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(menu_ui.temp_label, lv_color_hex(0xFFFFFF), 0);
    
    // 天气图标
    lv_obj_t *weather_icon = lv_img_create(menu_ui.weather_bg);
    lv_img_set_src(weather_icon, "S:/IOT/tao/picture/weather.png");
    lv_obj_set_size(weather_icon, 40, 40);
    lv_obj_align(weather_icon, LV_ALIGN_TOP_MID, -50, 70);
    lv_obj_set_style_radius(weather_icon, 20, 0);
    lv_obj_set_style_clip_corner(weather_icon, 1, 0);
    
    // 天气描述
    // 天气描述 - 显示天气和城市
    char weather_text[64];
    if (weather_data.is_valid) 
    {
        snprintf(weather_text, sizeof(weather_text), "%s，%s\n%s风:%s级\n湿度:%s%%\n", 
                 (weather_data.weather[0] ? weather_data.weather : "天气"), 
                 (weather_data.city[0] ? weather_data.city : "城市"),
                 (weather_data.wind_direction[0] ? weather_data.wind_direction : "无"),
                 (weather_data.wind_power[0] ? weather_data.wind_power : "--"),
                 (weather_data.humidity[0] ? weather_data.humidity : "--"));
    } 
    else
    {
        snprintf(weather_text, sizeof(weather_text), "天气，城市\n无风--级\n湿度 --%%\n");
    }
    menu_ui.weather_label = lv_label_create(menu_ui.weather_bg);
    lv_label_set_text(menu_ui.weather_label, weather_text);
    //lv_obj_align(menu_ui.weather_label, LV_ALIGN_CENTER, 30, 30);
    lv_obj_align(menu_ui.weather_label, LV_ALIGN_TOP_MID, 35, 70);
    lv_obj_set_style_text_color(menu_ui.weather_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_font(menu_ui.weather_label, &chinese, 0);

     // 添加点击事件
    lv_obj_add_event_cb(menu_ui.weather_bg, weather_btn_cb, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 播放/暂停按钮点击回调函数
 * 
 * 切换音乐播放状态，更新UI显示和定时器。
 * 
 * @param e 事件对象
 */
static void music_play_pause_cb(lv_event_t *e) {
    menu_ui.is_playing = !menu_ui.is_playing;
    
    if (menu_ui.is_playing) {
        // 切换到暂停图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/pause.png", NULL);
        
        // 播放时：专辑封面暗淡（70%透明度）
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_70, 0);
        }
        
        // 显示播放动效GIF
        if (menu_ui.music_playing_gif) {
            lv_obj_clear_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 启动播放进度定时器（每秒更新）
        if (!menu_music_timer) {
            menu_music_timer = lv_timer_create(menu_music_timer_cb, 1000, NULL);
        }
    } else {
        // 切换到播放图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/play.png", NULL);
        
        // 暂停时：恢复专辑封面亮度（完全不透明）
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_COVER, 0);
        }
        
        // 隐藏播放动效GIF
        if (menu_ui.music_playing_gif) {
            lv_obj_add_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 停止播放进度定时器
        if (menu_music_timer) {
            lv_timer_del(menu_music_timer);
            menu_music_timer = NULL;
        }
    }
}

/**
 * @brief 上一首按钮点击回调函数
 * 
 * 切换到上一首音乐，跳过链表头节点。
 * 
 * @param e 事件对象
 */
static void music_prev_cb(lv_event_t *e) {
    if (menu_ui.current_music != NULL) {
        // 切换到上一首音乐
        menu_ui.current_music = menu_ui.current_music->prev_node;
        // 跳过头节点（index=0的节点不存储实际音乐）
        if (menu_ui.current_music->music.index == 0) {
            menu_ui.current_music = menu_ui.current_music->prev_node;
        }
        // 更新界面显示
        menu_update_music(menu_ui.current_music);
    }
}

/**
 * @brief 下一首按钮点击回调函数
 * 
 * 切换到下一首音乐，跳过链表头节点。
 * 
 * @param e 事件对象
 */
static void music_next_cb(lv_event_t *e) {
    if (menu_ui.current_music != NULL) {
        // 切换到下一首音乐
        menu_ui.current_music = menu_ui.current_music->next_node;
        // 跳过头节点（index=0的节点不存储实际音乐）
        if (menu_ui.current_music->music.index == 0) {
            menu_ui.current_music = menu_ui.current_music->next_node;
        }
        // 更新界面显示
        menu_update_music(menu_ui.current_music);
    }
}

/**
 * @brief 创建音乐播放器组件
 * 
 * 创建底部音乐播放器区域，包含专辑封面、播放控制按钮和歌曲信息显示。
 */
static void create_music_player(void) {
    // 播放器背景容器
    lv_obj_t *music_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(music_bg, 320, 150);
    lv_obj_set_pos(music_bg, 460, 320);
    lv_obj_set_style_radius(music_bg, 10, 0);
    lv_obj_set_style_bg_color(music_bg, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(music_bg, 2, 0);
    lv_obj_set_style_border_color(music_bg, lv_color_hex(0xFFFFFF), 0); 

    // 点击播放器区域跳转到音乐播放界面
    lv_obj_add_event_cb(music_bg, music_play_btn_cb, LV_EVENT_CLICKED, NULL);
    
    // 专辑封面
    menu_ui.music_album_art = lv_img_create(music_bg);
    if (menu_ui.current_music != NULL) {
        lv_img_set_src(menu_ui.music_album_art, menu_ui.current_music->music.img);
    } else {
        lv_img_set_src(menu_ui.music_album_art, "S:/IOT/tao/picture/album2.jpg");
    }
    lv_obj_set_size(menu_ui.music_album_art, 60, 60);
    lv_obj_set_pos(menu_ui.music_album_art, 10, 10);
    lv_obj_set_style_radius(menu_ui.music_album_art, 5, 0);
    lv_obj_set_style_clip_corner(menu_ui.music_album_art, 1, 0);
    
    // 播放动效GIF（初始隐藏）
    menu_ui.music_playing_gif = lv_gif_create(music_bg);
    lv_gif_set_src(menu_ui.music_playing_gif, "S:/IOT/tao/picture/playing.gif");
    lv_obj_set_size(menu_ui.music_playing_gif, 40, 40);
    lv_obj_set_pos(menu_ui.music_playing_gif, 20, 20);
    lv_obj_set_style_radius(menu_ui.music_playing_gif, 5, 0);
    lv_obj_set_style_clip_corner(menu_ui.music_playing_gif, 1, 0);
    lv_obj_add_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN); // 初始隐藏
    
    // 音乐标题
    menu_ui.music_title_label = lv_label_create(music_bg);
    if (menu_ui.current_music != NULL) {
        lv_label_set_text(menu_ui.music_title_label, menu_ui.current_music->music.title);
    } else {
        lv_label_set_text(menu_ui.music_title_label, "暂无音乐");
    }
    lv_obj_set_style_text_font(menu_ui.music_title_label, &chinese_ziku, 0);
    lv_obj_set_pos(menu_ui.music_title_label, 80, 15);
    lv_obj_set_style_text_color(menu_ui.music_title_label, lv_color_hex(0xFFFFFF), 0);
    
    // 音乐艺术家
    menu_ui.music_artist_label = lv_label_create(music_bg);
    if (menu_ui.current_music != NULL) {
        lv_label_set_text(menu_ui.music_artist_label, menu_ui.current_music->music.artist);
    } else {
        lv_label_set_text(menu_ui.music_artist_label, "-");
    }
    lv_obj_set_style_text_font(menu_ui.music_artist_label, &chinese_ziku, 0);
    lv_obj_set_pos(menu_ui.music_artist_label, 80, 35);
    lv_obj_set_style_text_color(menu_ui.music_artist_label, lv_color_hex(0xAAAAAA), 0);
    
    // 创建按钮按下样式（缩放效果）
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    lv_style_set_transform_zoom(&style_pressed, 281);

    // 上一首按钮
    menu_ui.music_prev_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_prev_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_prev_btn, 70, 80);
    lv_obj_add_style(menu_ui.music_prev_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(menu_ui.music_prev_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/prev.png", NULL);
    lv_obj_add_event_cb(menu_ui.music_prev_btn, music_prev_cb, LV_EVENT_CLICKED, NULL);
    
    // 播放按钮（圆形）
    menu_ui.music_play_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_play_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_play_btn, 120, 80);
    lv_obj_set_style_radius(menu_ui.music_play_btn, 20, 0); // 圆形按钮
    lv_obj_add_style(menu_ui.music_play_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/play.png", NULL);
    lv_obj_add_event_cb(menu_ui.music_play_btn, music_play_pause_cb, LV_EVENT_CLICKED, NULL);
    
    // 下一首按钮
    menu_ui.music_next_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_next_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_next_btn, 170, 80);
    lv_obj_add_style(menu_ui.music_next_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(menu_ui.music_next_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/next.png", NULL);
    lv_obj_add_event_cb(menu_ui.music_next_btn, music_next_cb, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 创建引用文字组件
 * 
 * 创建小说/阅读引用区域，显示小说标题和内容预览，点击跳转阅读界面。
 */
static void create_quote(void) {
    // 引用文字背景容器
    menu_ui.quote_label = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.quote_label, 320, 150);
    lv_obj_set_pos(menu_ui.quote_label, 120, 320);
    lv_obj_set_style_radius(menu_ui.quote_label, 10, 0);
    lv_obj_set_style_bg_color(menu_ui.quote_label, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.quote_label, 2, 0);
    lv_obj_set_style_border_color(menu_ui.quote_label, lv_color_hex(0xFFFFFF), 0); 

    // 引用文字内容
    lv_obj_t *quote_text = lv_label_create(menu_ui.quote_label);
    lv_label_set_text(quote_text, "\"斗破苍穹\n第一章:陨落的天才\"\n\"斗之力，三段！......\"\n");
    lv_obj_set_style_text_font(quote_text, &chinese, 0);
    lv_obj_align(quote_text, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_text_color(quote_text, lv_color_hex(0xAAAAAA), 0);

    // 添加点击事件（跳转到阅读界面）
    lv_obj_add_event_cb(menu_ui.quote_label, quote_cb, LV_EVENT_CLICKED, NULL);
}

/**
 * @brief 初始化主界面
 * 
 * 创建主界面的所有组件，包括应用图标栏、速度表、车辆图标、天气信息、
 * 引用文字和音乐播放器，同时恢复之前保存的音乐播放状态。
 */
void menu_init(void) {
    // 获取当前屏幕
    menu_ui.screen = lv_scr_act();
    
    // 设置背景颜色（深灰色）
    lv_obj_set_style_bg_color(menu_ui.screen, lv_color_hex(0x111111), 0);
    
    // 初始化音乐列表（仅第一次进入时）
    if (music_list_head == NULL) {
        music_list_head = music_list_init();
    }
    
    // 恢复音乐播放状态（从其他界面返回时）
    if (saved_current_music != NULL) {
        // 恢复保存的状态
        menu_ui.current_music = saved_current_music;
        menu_ui.is_playing = saved_is_playing;
        menu_ui.current_time = saved_current_time;
    } else {
        // 第一次进入，使用默认值
        menu_ui.is_playing = false;
        if (music_list_head != NULL) {
            menu_ui.current_music = music_list_head->next_node; // 跳过链表头节点
        } else {
            menu_ui.current_music = NULL;
        }
        menu_ui.current_time = 0;
    }

    // 创建各个UI组件
    create_app_icons();       // 左侧应用图标栏
    create_speed_meter();     // 速度表
    create_car();             // 车辆图标
    create_weather_info();    // 天气信息
    create_quote();           // 引用文字
    create_music_player();    // 音乐播放器
    
    // 如果恢复时正在播放，更新播放按钮状态和动效
    if (menu_ui.is_playing && menu_ui.music_play_btn) {
        // 设置为暂停图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/pause.png", NULL);
        // 显示播放动效GIF
        if (menu_ui.music_playing_gif) {
            lv_obj_clear_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN);
        }
        // 暗淡专辑封面（播放状态效果）
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_70, 0);
        }
        // 启动播放进度定时器
        if (!menu_music_timer) {
            menu_music_timer = lv_timer_create(menu_music_timer_cb, 1000, NULL);
        }
    }
}

/**
 * @brief 更新时间显示
 * 
 * @param time 时间字符串（格式：HH:MM）
 */
void menu_update_time(const char *time) {
    if (menu_ui.time_label) {
        lv_label_set_text(menu_ui.time_label, time);
    }
}

/**
 * @brief 更新速度显示
 * 
 * @param speed 速度值（km/h）
 */
void menu_update_speed(int speed) {
    if (menu_ui.speed_label) {
        char buf[10];
        sprintf(buf, "%d", speed);
        lv_label_set_text(menu_ui.speed_label, buf);
    }
}

/**
 * @brief 更新温度显示
 * 
 * @param temp 温度值（摄氏度）
 */
void menu_update_temp(int temp) {
    if (menu_ui.temp_label) {
        char buf[10];
        sprintf(buf, "%d°", temp);
        lv_label_set_text(menu_ui.temp_label, buf);
    }
}

/**
 * @brief 更新音乐信息显示
 * 
 * 更新专辑封面、歌曲标题和艺术家信息。
 * 
 * @param head 音乐节点指针
 */
void menu_update_music(music_list_p head) {
    if (menu_ui.music_title_label) {
        lv_label_set_text(menu_ui.music_title_label, head->music.title);
    }
    if (menu_ui.music_artist_label) {
        lv_label_set_text(menu_ui.music_artist_label, head->music.artist);
    }
    if (menu_ui.music_album_art) {
        lv_img_set_src(menu_ui.music_album_art, head->music.img);
    }
}

