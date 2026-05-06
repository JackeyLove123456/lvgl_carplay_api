#include "../include/menu.h"

menu_ui_t menu_ui;

// 全局时间变量，用于在界面间传递
int global_hour = 7;
int global_minute = 55;

// 保存音乐播放状态的全局变量
bool saved_is_playing = false;
music_list_p saved_current_music = NULL;

// 保存当前播放进度的全局变量
static int saved_current_time = 0;
static lv_timer_t *menu_music_timer = NULL;
static music_list_p music_list_head = NULL;

/**
 * @brief 创建音乐列表
 * 
 */
int music_count = 0;

music_list_p init_head(void)
{
    music_list_p head = (music_list_p)malloc(sizeof(music_list_t));
    if (head == NULL)
    {
        printf("malloc fail\n");
        return NULL;
    }
    head->music.index = 0;
    strcpy(head->music.title, "");
    strcpy(head->music.img, "");
    strcpy(head->music.artist, "");
    head->music.time = 0;
    head->next_node = head;
    head->prev_node = head;
    return head;
}

music_list_p init_node(music_item_t music)
{
    music_list_p node = (music_list_p)malloc(sizeof(music_list_t));
    if (node == NULL)
    {
        printf("malloc fail\n");
        return NULL;
    }
    music_count++;
    node->music.index = music_count;
    strcpy(node->music.title, music.title);
    strcpy(node->music.img, music.img);
    strcpy(node->music.artist, music.artist);
    node->music.time = music.time;
    node->next_node = NULL;
    node->prev_node = NULL;
    return node;
}

int insert_node_tail(music_list_p head, music_item_t music)
{
    music_list_p node = init_node(music);
    music_list_p temp = head;
    if (node == NULL)
    {
        printf("malloc fail\n");
        return -1;
    }
    while (temp->next_node != head)
    {
        temp = temp->next_node;
    }

    node->next_node = head;
    node->prev_node = temp;
    temp->next_node = node;
    head->prev_node = node;
    return 0;
}

music_list_p music_list_init(void)
{
    music_list_p head = init_head();
    music_item_t music1 = {0,"ENEMY","S:/IOT/tao/picture/song1.png","Imagine Dragons",173};
    music_item_t music2 = {0,"浮夸","S:/IOT/tao/picture/song2.png", "陈奕迅",283};
    music_item_t music3 = {0,"够钟","S:/IOT/tao/picture/song3.png","周柏豪",228};
    
    insert_node_tail(head, music1);
    insert_node_tail(head, music2);
    insert_node_tail(head, music3);

    return head;
}

void music_list_delete(music_list_p head)
{
    if (head == NULL)
    {
        printf("head is NULL\n");
        return;
    }
    music_list_p temp = head->next_node;
    while (temp != head)
    {
        music_list_p next = temp->next_node;
        free(temp);
        temp = next;
    }
    free(head);
}



// 菜单界面音乐定时器回调
static void menu_music_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && menu_ui.current_music) {
        menu_ui.current_time++;
        int total_time_sec = menu_ui.current_music->music.time;
        
        if (menu_ui.current_time >= total_time_sec) {
            // 歌曲播放完毕，自动切换到下一首
            if (menu_ui.current_music->next_node) {
                menu_ui.current_music = menu_ui.current_music->next_node;
                
                // 如果跳转到了头节点（index=0），继续跳转到下一首
                if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
                    menu_ui.current_music = menu_ui.current_music->next_node;
                }
            }
            
            // 重置进度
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

// 释放主界面
void menu_deinit(void) {
    // 停止定时器
    if (menu_music_timer) {
        lv_timer_del(menu_music_timer);
        menu_music_timer = NULL;
    }
    
    // 保存音乐播放状态（包括进度）
    saved_is_playing = menu_ui.is_playing;
    saved_current_music = menu_ui.current_music;
    saved_current_time = menu_ui.current_time;
    
    if (menu_ui.screen) {
        lv_obj_clean(menu_ui.screen);
    }
}


// 顶部图标点击回调函数
void top_icon_cb(lv_event_t *e) {
    printf("top icon clicked\n");
    menu_deinit();
    set_start();
}

// 地图图标点击回调函数
void map_btn_cb(lv_event_t *e) {
    printf("map btn clicked\n");
    menu_deinit();
    map_start();
}

// 音乐按钮点击回调函数
void music_play_btn_cb(lv_event_t *e) {
    printf("music play btn clicked\n");
    menu_deinit();
    music_start();
}

// 电话按钮点击回调函数
void phone_btn_cb(lv_event_t *e) {
    printf("phone btn clicked\n");
    menu_deinit();
    phone_start();
}


//应用列表点击回调函数
static void app_list_cb(lv_event_t *e) {
    menu_deinit();
    applist_start();
    printf("app list clicked\n");
}

void quote_cb(lv_event_t *e) {
    printf("quote btn clicked\n");
    menu_deinit();
    quote_start();
}


/**
 * @brief 创建左侧应用图标
 * 
 */
static void create_app_icons(void) {

    // 创建左侧背景区域
    lv_obj_t *left_bg = lv_obj_create(menu_ui.screen);
    lv_obj_set_size(left_bg, 100, 480);
    lv_obj_set_pos(left_bg, 0, 0);
    lv_obj_set_style_bg_color(left_bg, lv_color_hex(0x1A1A1A), 0);
    lv_obj_set_style_border_width(left_bg, 0, 0);

    // 创建样式
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    // 设置按下状态的缩放变换
    lv_style_set_transform_zoom(&style_pressed, 281);

    /*----------------------------顶部图标(显示时间以及网络状态)----------------------------*/
    lv_obj_t *top_icon = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(top_icon, 100, 60);
    lv_obj_set_pos(top_icon, 0, 0);
    lv_obj_set_style_radius(top_icon, 15, 0);
    lv_obj_set_style_bg_color(top_icon, lv_color_hex(0x1A1A1A), 0); // 设置与左侧背景相同的颜色
    // 设置白色外轮廓
    lv_obj_set_style_border_width(top_icon, 2, 0);    // 边框宽度为 2
    lv_obj_set_style_border_color(top_icon, lv_color_hex(0xFFFFFF), 0); 
    // 时间
    menu_ui.time_label = lv_label_create(menu_ui.screen);
    char time_str[20];
    sprintf(time_str, "%02d:%02d", global_hour, global_minute);
    lv_label_set_text(menu_ui.time_label, time_str);
    lv_obj_set_pos(menu_ui.time_label, 20, 20);
    lv_obj_set_style_text_color(menu_ui.time_label, lv_color_hex(0xFFFFFF), 0);
    
    // 网络状态
    menu_ui.network_label = lv_label_create(menu_ui.screen);
    lv_label_set_text(menu_ui.network_label, "4G LTE");
    lv_obj_set_pos(menu_ui.network_label, 20, 40);
    lv_obj_set_style_text_color(menu_ui.network_label, lv_color_hex(0xAAAAAA), 0);

    // 添加点击事件
    lv_obj_add_event_cb(top_icon, top_icon_cb, LV_EVENT_CLICKED, NULL);

    /*----------------------------地图图标(使用图像按键)----------------------------*/
    lv_obj_t *map_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(map_btn, 60, 60);
    lv_obj_set_pos(map_btn, 20, 100);
    lv_obj_set_style_radius(map_btn, 15, 0);
    
    // 为按钮添加样式
    lv_obj_add_style(map_btn, &style_pressed, LV_STATE_PRESSED);

    // 设置图像路径
    lv_imgbtn_set_src(map_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/map.png", NULL);

    // 添加点击事件
    lv_obj_add_event_cb(map_btn, map_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------音乐图标(使用图像按键)----------------------------*/
    lv_obj_t *music_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(music_btn, 60, 60);
    lv_obj_set_pos(music_btn, 20, 180);
    lv_obj_set_style_radius(music_btn, 15, 0);
    // 为按钮添加样式
    lv_obj_add_style(music_btn, &style_pressed, LV_STATE_PRESSED);
    
    // 设置图像路径
    lv_imgbtn_set_src(music_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/music.png", NULL);
    
    // 添加点击事件
    lv_obj_add_event_cb(music_btn, music_play_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------电话图标(使用图像按键)----------------------------*/
    lv_obj_t *phone_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(phone_btn, 60, 60);
    lv_obj_set_pos(phone_btn, 20, 260);
    lv_obj_set_style_radius(phone_btn, 15, 0);
    // 为按钮添加样式
    lv_obj_add_style(phone_btn, &style_pressed, LV_STATE_PRESSED);
    
    // 设置图像路径
    lv_imgbtn_set_src(phone_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/phone.png", NULL);

    // 添加点击事件
    lv_obj_add_event_cb(phone_btn, phone_btn_cb, LV_EVENT_CLICKED, NULL);
    
    /*----------------------------应用列表图标(使用图像按键)----------------------------*/
    lv_obj_t *app_btn = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(app_btn, 60, 60);
    lv_obj_set_pos(app_btn, 20, 340);
    lv_obj_set_style_radius(app_btn, 15, 0);
    // 为按钮添加样式
    lv_obj_add_style(app_btn, &style_pressed, LV_STATE_PRESSED);
    
    // 设置图像路径
    lv_imgbtn_set_src(app_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/app.png", NULL);

    // 添加点击事件
    lv_obj_add_event_cb(app_btn, app_list_cb, LV_EVENT_CLICKED, NULL);

}

// 创建速度表
static void create_speed_meter(void) {
    // 速度表背景
    menu_ui.speed_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.speed_bg, 200, 200);
    lv_obj_set_pos(menu_ui.speed_bg, 180, 100);
    lv_obj_set_style_radius(menu_ui.speed_bg, 100, 0);
    lv_obj_set_style_bg_color(menu_ui.speed_bg, lv_color_hex(0x222222), 0);
    
    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.speed_bg, 2, 0);    // 边框宽度为 2
    lv_obj_set_style_border_color(menu_ui.speed_bg, lv_color_hex(0xFFFFFF), 0); 

    // 速度值
    menu_ui.speed_label = lv_label_create(menu_ui.speed_bg);
    lv_label_set_text(menu_ui.speed_label, "96");
    lv_obj_align(menu_ui.speed_label, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_text_font(menu_ui.speed_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(menu_ui.speed_label, lv_color_hex(0xFFFFFF), 0);
    
    // km/h 单位
    lv_obj_t *speed_unit = lv_label_create(menu_ui.speed_bg);
    lv_label_set_text(speed_unit, "km/h");
    lv_obj_align(speed_unit, LV_ALIGN_CENTER, 0, 30);
    lv_obj_set_style_text_color(speed_unit, lv_color_hex(0xFFFFFF), 0);
}

static void create_car(void) {
    // 创建样式
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    // 设置按下状态的缩放变换
    lv_style_set_transform_zoom(&style_pressed, 281);
    
    // 车辆图标
    menu_ui.car_image = lv_imgbtn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.car_image, 120, 200);
    lv_obj_set_pos(menu_ui.car_image, 390, 100);

    // 为按钮添加样式
    lv_obj_add_style(menu_ui.car_image, &style_pressed, LV_STATE_PRESSED);
    
    // 设置图像路径
    lv_imgbtn_set_src(menu_ui.car_image, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/car.png", NULL);
    
    // 添加点击事件
}

// 创建温度和天气信息
static void create_weather_info(void) {
    // 天气背景
    menu_ui.weather_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.weather_bg, 200, 200);
    lv_obj_set_pos(menu_ui.weather_bg, 520, 100);
    lv_obj_set_style_radius(menu_ui.weather_bg, 5, 0);
    lv_obj_set_style_bg_color(menu_ui.weather_bg, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.weather_bg, 2, 0);    // 边框宽度为 2
    lv_obj_set_style_border_color(menu_ui.weather_bg, lv_color_hex(0xFFFFFF), 0); 

    // 温度值
    menu_ui.temp_label = lv_label_create(menu_ui.weather_bg);
    lv_label_set_text(menu_ui.temp_label, "7°C");
    lv_obj_align(menu_ui.temp_label, LV_ALIGN_CENTER, 0, -30);
    lv_obj_set_style_text_font(menu_ui.temp_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(menu_ui.temp_label, lv_color_hex(0xFFFFFF), 0);
    
    // 天气图标
    lv_obj_t *weather_icon = lv_img_create(menu_ui.weather_bg);
    lv_img_set_src(weather_icon, "S:/IOT/tao/picture/weather.png");
    lv_obj_set_size(weather_icon, 40, 40);
    lv_obj_align(weather_icon, LV_ALIGN_CENTER, -60, 30);
    lv_obj_set_style_radius(weather_icon, 20, 0);
    lv_obj_set_style_clip_corner(weather_icon, 1, 0);
    
    // 天气描述
    menu_ui.weather_label = lv_label_create(menu_ui.weather_bg);
    lv_label_set_text(menu_ui.weather_label, "Partly Cloudy\nGuangzhou,China");
    lv_obj_align(menu_ui.weather_label, LV_ALIGN_CENTER, 30, 30);
    lv_obj_set_style_text_color(menu_ui.weather_label, lv_color_hex(0xFFFFFF), 0);
}

// 播放/暂停按钮点击回调函数
static void music_play_pause_cb(lv_event_t *e) {
    menu_ui.is_playing = !menu_ui.is_playing;
    
    if (menu_ui.is_playing) {
        // 切换到暂停图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/pause.png", NULL);
        
        // 播放时：专辑封面暗淡
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_70, 0); // 70%透明度，微微暗淡
        }
        
        // 显示播放动效gif
        if (menu_ui.music_playing_gif) {
            lv_obj_clear_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN);
        }
        
        // 启动播放进度定时器
        if (!menu_music_timer) {
            menu_music_timer = lv_timer_create(menu_music_timer_cb, 1000, NULL);
        }
    } else {
        // 切换到播放图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/play.png", NULL);
        
        // 暂停时：恢复专辑封面亮度
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_COVER, 0); // 完全不透明
        }
        
        // 隐藏播放动效gif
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

// 上一首按钮点击回调函数
static void music_prev_cb(lv_event_t *e) {
    if (menu_ui.current_music != NULL) {
        // 切换到上一首音乐
        menu_ui.current_music = menu_ui.current_music->prev_node;
        // 跳过头节点
        if (menu_ui.current_music->music.index == 0) {
            menu_ui.current_music = menu_ui.current_music->prev_node;
        }
        // 更新显示
        menu_update_music(menu_ui.current_music);
    }
}

// 下一首按钮点击回调函数
static void music_next_cb(lv_event_t *e) {
    if (menu_ui.current_music != NULL) {
        // 切换到下一首音乐
        menu_ui.current_music = menu_ui.current_music->next_node;
        // 跳过头节点
        if (menu_ui.current_music->music.index == 0) {
            menu_ui.current_music = menu_ui.current_music->next_node;
        }
        // 更新显示
        menu_update_music(menu_ui.current_music);
    }
}

// 创建音乐播放器
static void create_music_player(void) {
    
    // 播放器背景
    lv_obj_t *music_bg = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(music_bg, 320, 150);
    lv_obj_set_pos(music_bg, 460, 320);
    lv_obj_set_style_radius(music_bg, 10, 0);
    lv_obj_set_style_bg_color(music_bg, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(music_bg, 2, 0);    // 边框宽度为 2
    lv_obj_set_style_border_color(music_bg, lv_color_hex(0xFFFFFF), 0); 


    // 添加点击事件（和音乐播放按钮点击事件相同）
    lv_obj_add_event_cb(music_bg, music_play_btn_cb, LV_EVENT_CLICKED, NULL);
    
    // 专辑封面
    menu_ui.music_album_art = lv_img_create(music_bg);
    lv_img_set_src(menu_ui.music_album_art, menu_ui.current_music->music.img);
    lv_obj_set_size(menu_ui.music_album_art, 60, 60);
    lv_obj_set_pos(menu_ui.music_album_art, 10, 10);
    lv_obj_set_style_radius(menu_ui.music_album_art, 5, 0);
    lv_obj_set_style_clip_corner(menu_ui.music_album_art, 1, 0);
    
    // 播放动效gif（初始隐藏）
    menu_ui.music_playing_gif = lv_gif_create(music_bg);
    lv_gif_set_src(menu_ui.music_playing_gif, "S:/IOT/tao/picture/playing.gif");
    lv_obj_set_size(menu_ui.music_playing_gif, 40, 40);
    lv_obj_set_pos(menu_ui.music_playing_gif, 20, 20); // 60-40=20, 20/2=10, 10+10=20
    lv_obj_set_style_radius(menu_ui.music_playing_gif, 5, 0);
    lv_obj_set_style_clip_corner(menu_ui.music_playing_gif, 1, 0);
    lv_obj_add_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN); // 初始隐藏
    
    // 音乐标题
    menu_ui.music_title_label = lv_label_create(music_bg);
    lv_label_set_text(menu_ui.music_title_label, menu_ui.current_music->music.title);
    lv_obj_set_style_text_font(menu_ui.music_title_label, &chinese_ziku, 0);
    lv_obj_set_pos(menu_ui.music_title_label, 80, 15);
    lv_obj_set_style_text_color(menu_ui.music_title_label, lv_color_hex(0xFFFFFF), 0);
    
    // 音乐艺术家
    menu_ui.music_artist_label = lv_label_create(music_bg);
    lv_label_set_text(menu_ui.music_artist_label, menu_ui.current_music->music.artist);
    lv_obj_set_style_text_font(menu_ui.music_artist_label, &chinese_ziku, 0);
    lv_obj_set_pos(menu_ui.music_artist_label, 80, 35);
    lv_obj_set_style_text_color(menu_ui.music_artist_label, lv_color_hex(0xAAAAAA), 0);
    
    // 创建样式
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    // 设置按下状态的缩放变换
    lv_style_set_transform_zoom(&style_pressed, 281);

    // 上一首按钮
    menu_ui.music_prev_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_prev_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_prev_btn, 70, 80);
    // 为按钮添加样式
    lv_obj_add_style(menu_ui.music_prev_btn, &style_pressed, LV_STATE_PRESSED);
    // 设置图像路径
    lv_imgbtn_set_src(menu_ui.music_prev_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/prev.png", NULL);
    // 添加点击事件
    lv_obj_add_event_cb(menu_ui.music_prev_btn, music_prev_cb, LV_EVENT_CLICKED, NULL);
    
    // 播放按钮
    menu_ui.music_play_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_play_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_play_btn, 120, 80);
    lv_obj_set_style_radius(menu_ui.music_play_btn, 20, 0); // 圆形按钮
    // 为按钮添加样式
    lv_obj_add_style(menu_ui.music_play_btn, &style_pressed, LV_STATE_PRESSED);
    // 设置图像路径
    lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/play.png", NULL);
    // 添加点击事件
    lv_obj_add_event_cb(menu_ui.music_play_btn, music_play_pause_cb, LV_EVENT_CLICKED, NULL);
    
    // 下一首按钮
    menu_ui.music_next_btn = lv_imgbtn_create(music_bg);
    lv_obj_set_size(menu_ui.music_next_btn, 40, 40);
    lv_obj_set_pos(menu_ui.music_next_btn, 170, 80);
    // 为按钮添加样式
    lv_obj_add_style(menu_ui.music_next_btn, &style_pressed, LV_STATE_PRESSED);
    // 设置图像路径
    lv_imgbtn_set_src(menu_ui.music_next_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/next.png", NULL);
    // 添加点击事件
    lv_obj_add_event_cb(menu_ui.music_next_btn, music_next_cb, LV_EVENT_CLICKED, NULL);
}

// 创建引用文字
static void create_quote(void) {
    // 播放器背景
    menu_ui.quote_label = lv_btn_create(menu_ui.screen);
    lv_obj_set_size(menu_ui.quote_label, 320, 150);
    lv_obj_set_pos(menu_ui.quote_label, 120, 320);
    lv_obj_set_style_radius(menu_ui.quote_label, 10, 0);
    lv_obj_set_style_bg_color(menu_ui.quote_label, lv_color_hex(0x222222), 0);

    // 设置白色外轮廓
    lv_obj_set_style_border_width(menu_ui.quote_label, 2, 0);    // 边框宽度为 2
    lv_obj_set_style_border_color(menu_ui.quote_label, lv_color_hex(0xFFFFFF), 0); 

    lv_obj_t *quote_text = lv_label_create(menu_ui.quote_label);
    lv_label_set_text(quote_text, "\"斗破苍穹\n第一章:陨落的天才\"\n\"斗之力，三段！......\"\n");
    lv_obj_set_style_text_font(quote_text, &chinese, 0);
    lv_obj_align(quote_text, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_text_color(quote_text, lv_color_hex(0xAAAAAA), 0);

    // 添加点击事件
    lv_obj_add_event_cb(menu_ui.quote_label, quote_cb, LV_EVENT_CLICKED, NULL);
}



// 初始化主界面
void menu_init(void) {
    // 创建主屏幕
    menu_ui.screen = lv_scr_act();
    
    // 设置背景颜色
    lv_obj_set_style_bg_color(menu_ui.screen, lv_color_hex(0x111111), 0);
    
    // 初始化音乐列表
    if (music_list_head == NULL) {
        music_list_head = music_list_init();
    }
    
    // 恢复音乐播放状态（包括进度）
    if (saved_current_music != NULL) {
        // 如果有保存的状态，恢复它
        menu_ui.current_music = saved_current_music;
        menu_ui.is_playing = saved_is_playing;
        menu_ui.current_time = saved_current_time;
    } else {
        // 第一次进入，使用默认值
        menu_ui.is_playing = false;
        menu_ui.current_music = music_list_head->next_node;
        menu_ui.current_time = 0;
    }

    // 创建各个元素
    create_app_icons();
    create_speed_meter();
    create_car();
    create_weather_info();
    create_quote();
    create_music_player();
    
    // 如果恢复时正在播放，更新播放按钮状态和动效
    if (menu_ui.is_playing && menu_ui.music_play_btn) {
        // 设置为暂停图标
        lv_imgbtn_set_src(menu_ui.music_play_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/pause.png", NULL);
        // 显示播放动效gif
        if (menu_ui.music_playing_gif) {
            lv_obj_clear_flag(menu_ui.music_playing_gif, LV_OBJ_FLAG_HIDDEN);
        }
        // 暗淡专辑封面
        if (menu_ui.music_album_art) {
            lv_obj_set_style_opa(menu_ui.music_album_art, LV_OPA_70, 0);
        }
        // 启动播放进度定时器
        if (!menu_music_timer) {
            menu_music_timer = lv_timer_create(menu_music_timer_cb, 1000, NULL);
        }
    }
}

// 更新时间
void menu_update_time(const char *time) {
    if(menu_ui.time_label) {
        lv_label_set_text(menu_ui.time_label, time);
    }
}

// 更新速度
void menu_update_speed(int speed) {
    if(menu_ui.speed_label) {
        char buf[10];
        sprintf(buf, "%d", speed);
        lv_label_set_text(menu_ui.speed_label, buf);
    }
}

// 更新温度
void menu_update_temp(int temp) {
    if(menu_ui.temp_label) {
        char buf[10];
        sprintf(buf, "%d°", temp);
        lv_label_set_text(menu_ui.temp_label, buf);
    }
}

// 更新音乐信息
void menu_update_music(music_list_p head) {
    if(menu_ui.music_title_label) {
        lv_label_set_text(menu_ui.music_title_label, head->music.title);
    }
    if(menu_ui.music_artist_label) {
        lv_label_set_text(menu_ui.music_artist_label, head->music.artist);
    }
    if(menu_ui.music_album_art) {
        lv_img_set_src(menu_ui.music_album_art, head->music.img);
    }
}

