#include "../include/app.h"

//extern menu_ui_t menu_ui;
/* 应用列表页面数量 */
#define APPLIST_PAGE_COUNT 3 

// 全局变量用于存储输入的电话号码
static char phone_number[20] = {0};

// 音乐播放进度条
static lv_obj_t *progress_bar = NULL;
static lv_obj_t *current_time_label = NULL;
static lv_obj_t *total_time_label = NULL;
static lv_timer_t *music_timer = NULL;

// 旋转专辑封面相关全局变量
#if spin_album_art
static lv_obj_t *album_art_obj = NULL;
static int album_rotate_angle = 0;
static lv_timer_t *rotate_timer = NULL;
#endif

// 应用列表页面相关全局变量
static lv_obj_t *page_parent = NULL;        // 应用列表页面父容器
static lv_obj_t *page[APPLIST_PAGE_COUNT];  // 应用列表页面数组
static lv_obj_t *dot_container = NULL;      // 应用列表页面指示器父容器
static lv_obj_t *dot[APPLIST_PAGE_COUNT];   // 应用列表页面指示器数组

// 时间设置相关全局变量
static lv_obj_t *g_roller_hour = NULL;
static lv_obj_t *g_roller_min = NULL;
static lv_obj_t *g_time_status_label = NULL;

static void back_event_handler(lv_event_t *e)
{
    lv_obj_t *scr = lv_scr_act();
    if (scr != NULL)
    {
        // 停止定时器
        if (music_timer) {
            lv_timer_del(music_timer);
            music_timer = NULL;
        }
        #if spin_album_art
        // 停止封面旋转定时器
        if (rotate_timer) {
            lv_timer_del(rotate_timer);
            rotate_timer = NULL;
        }
        #endif
        // 先调用 menu_deinit() 保存当前播放状态
        menu_deinit();
        lv_obj_clean(scr);
        menu_init();
    }
}


// 数字键盘点击回调函数
static void numpad_btn_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    const char *num = lv_event_get_user_data(e);

    int len = strlen(phone_number);
    if (len < 19 && num != NULL) {
        strcat(phone_number, num);      //字符串拼接，每点击一个数字，就拼接一个数字
        // 更新输入框显示
        lv_obj_t *input_label = lv_obj_get_user_data(btn);
        if (input_label) {
            lv_label_set_text(input_label, phone_number);
        }
    }
}

// 清除按钮回调函数
static void clear_btn_cb(lv_event_t *e) {
    phone_number[0] = '\0';
    // 更新输入框显示
    lv_obj_t *btn = lv_event_get_target(e);     // 获取当前点击的按钮
    lv_obj_t *input_label = lv_obj_get_user_data(btn); // 获取当前点击的按钮的用户数据，即输入框
    if (input_label) {
        lv_label_set_text(input_label, "");
    }
}

// 删除按钮回调函数
static void delete_btn_cb(lv_event_t *e) {
    int len = strlen(phone_number);
    if (len > 0) {
        phone_number[len - 1] = '\0';
        // 更新输入框显示
        lv_obj_t *btn = lv_event_get_target(e);
        lv_obj_t *input_label = lv_obj_get_user_data(btn);
        if (input_label) {
            lv_label_set_text(input_label, phone_number);
        }
    }
}

// 拨打按钮回调函数
static void call_btn_cb(lv_event_t *e) {
    printf("拨打电话: %s\n", phone_number);

    // 获取屏幕分辨率
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 清除当前屏幕
    lv_obj_clean(lv_scr_act());

    // 渐变背景
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x1a1a2e), 0);

    // 返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 100, 50);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(back_btn, 10, 0);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);

    // 正在拨打标签
    lv_obj_t *calling_title = lv_label_create(lv_scr_act());
    lv_label_set_text(calling_title, "正在拨打");
    lv_obj_set_style_text_font(calling_title, &chinese, 0);
    lv_obj_set_style_text_color(calling_title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(calling_title, LV_ALIGN_TOP_MID, 0, 100);

    // 电话号码标签
    lv_obj_t *phone_label = lv_label_create(lv_scr_act());
    lv_label_set_text(phone_label, phone_number);
    lv_obj_set_style_text_font(phone_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(phone_label, lv_color_hex(0x00ff88), 0);
    lv_obj_align(phone_label, LV_ALIGN_TOP_MID, 0, 180);

}

// 音乐进度更新定时器回调
static void music_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && progress_bar && menu_ui.current_music) {
        menu_ui.current_time++;
        // 使用当前歌曲的时长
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
            
            // 更新界面
            music_start();
            return;  // 重新开始，不再执行后续更新
        }
        
        // 更新滑动条
        lv_slider_set_value(progress_bar, menu_ui.current_time, LV_ANIM_ON);
        
        // 更新时间标签
        if (current_time_label) {
            char time_str[10];
            sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
            lv_label_set_text(current_time_label, time_str);
        }
    }
}

#if spin_album_art
// 封面旋转定时器回调
static void rotate_timer_cb(lv_timer_t *timer) {
    if (menu_ui.is_playing && album_art_obj) {
        album_rotate_angle += 2;  // 每次旋转2度，约3秒完成一圈（360度）
        if (album_rotate_angle >= 360) {
            album_rotate_angle = 0;
        }
        lv_obj_set_style_transform_angle(album_art_obj, album_rotate_angle*10, 0);
    }
}
#endif

// 滑动条值变化回调函数
static void progress_bar_drag_cb(lv_event_t *e) {
    lv_obj_t *slider = lv_event_get_target(e);
    lv_event_code_t code = lv_event_get_code(e);
    
    if (code == LV_EVENT_VALUE_CHANGED) {
        // 获取滑动条当前值
        menu_ui.current_time = lv_slider_get_value(slider);
        
        // 更新当前时间标签
        if (current_time_label) {
            char time_str[10];
            sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
            lv_label_set_text(current_time_label, time_str);
        }
    }
}

// 播放/暂停按钮回调
static void music_play_pause_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *icon = lv_obj_get_child(btn, 0);
    
    menu_ui.is_playing = !menu_ui.is_playing;
    
    if (menu_ui.is_playing) {
        // 切换到暂停图标
        lv_img_set_src(icon, "S:/IOT/tao/picture/pause.png");
        // 启动定时器
        if (!music_timer) {
            music_timer = lv_timer_create(music_timer_cb, 1000, NULL);
        }
        #if spin_album_art
        // 启动封面旋转定时器
        if (!rotate_timer) {
            rotate_timer = lv_timer_create(rotate_timer_cb, 33, NULL);
        }
        #endif
    } else {
        // 切换到播放图标
        lv_img_set_src(icon, "S:/IOT/tao/picture/play.png");
        // 停止定时器
        if (music_timer) {
            lv_timer_del(music_timer);
            music_timer = NULL;
        }
        #if spin_album_art
        // 停止封面旋转定时器
        if (rotate_timer) {
            lv_timer_del(rotate_timer);
            rotate_timer = NULL;
        }
        #endif
    }
}

// 上一首按钮回调
static void music_prev_cb(lv_event_t *e) {
    if (menu_ui.current_music && menu_ui.current_music->prev_node) {
        menu_ui.current_music = menu_ui.current_music->prev_node;
        
        // 如果跳转到了头节点（index=0），继续跳转到上一首
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->prev_node) {
            menu_ui.current_music = menu_ui.current_music->prev_node;
        }
        
        // 重置进度
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        // 更新界面
        music_start();
    }
}

// 下一首按钮回调
static void music_next_cb(lv_event_t *e) {
    if (menu_ui.current_music && menu_ui.current_music->next_node) {
        menu_ui.current_music = menu_ui.current_music->next_node;
        
        // 如果跳转到了头节点（index=0），继续跳转到下一首
        if (menu_ui.current_music->music.index == 0 && menu_ui.current_music->next_node) {
            menu_ui.current_music = menu_ui.current_music->next_node;
        }
        
        // 重置进度
        menu_ui.current_time = 0;
        lv_slider_set_value(progress_bar, 0, LV_ANIM_OFF);
        lv_label_set_text(current_time_label, "00:00");
        
        // 更新界面
        music_start();
    }
}

// 读取歌词文件
static char* read_lyrics(int song_index) {
    char filename[20];
    sprintf(filename, "song%d.txt", song_index);
    
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("open %s failed\n", filename);
        return NULL;
    }
    
    fseek(fp, 0, SEEK_END);
    int size = ftell(fp);
    rewind(fp);
    
    char *content = malloc(size + 1);
    if (!content) {
        fclose(fp);
        return NULL;
    }
    
    fread(content, sizeof(char), size, fp);
    content[size] = '\0';
    fclose(fp);
    
    return content;
}


void map_start(void) {

    // 创建地图图片
    lv_obj_t *map = lv_img_create(lv_scr_act());
    lv_obj_set_pos(map, 0, 0);
    lv_img_set_src(map, "S:/IOT/tao/picture/map_app.png");
    printf("show jpg200\n");

    // 添加返回按钮（创建在屏幕上，确保固定位置）
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);  // 使用绝对定位固定在左上角
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    //让按钮悬浮固定，不跟着滚动
    lv_obj_add_flag(back_btn, LV_OBJ_FLAG_FLOATING);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    // 将按钮提升到顶层，确保在地图之上
    lv_obj_move_foreground(back_btn);
}

void quote_start(void)
{
    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x1a1a1a), 0);
    lv_obj_set_style_border_width(bg, 0, 0);

    // 添加返回按钮（创建在屏幕上，确保固定位置）
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);  // 使用绝对定位固定在左上角
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    //让按钮悬浮固定，不跟着滚动
    lv_obj_add_flag(back_btn, LV_OBJ_FLAG_FLOATING);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    // 将按钮提升到顶层
    lv_obj_move_foreground(back_btn);

    // 创建标题"斗破苍穹"，顶部居中
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "斗破苍穹");
    lv_obj_set_style_text_font(title, &chinese, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 60);  // 顶部居中，距离顶部60像素

    // 创建副标题"陨落的天才"，在标题下方居中
    lv_obj_t *sub_title = lv_label_create(lv_scr_act());
    lv_label_set_text(sub_title, "陨落的天才");
    lv_obj_set_style_text_font(sub_title, &chinese, 0);
    lv_obj_set_style_text_color(sub_title, lv_color_hex(0xAAAAAA), 0);
    lv_obj_align_to(sub_title, title, LV_ALIGN_OUT_BOTTOM_MID, 0, 15);  // 在标题下方15像素处居中

    // 从novel.txt读取内容

    FILE *fp = fopen("novel.txt", "r");
    if (fp == NULL) {
        printf("open novel.txt failed\n");
        return;
    }
    fseek(fp, 0, SEEK_END);
    int size = ftell(fp);
    rewind(fp);
    char content[size];
    // 读取文件内容
    fread(content, sizeof(char), size, fp);
    fclose(fp);

    // 创建文本标签显示小说内容
    lv_obj_t *text_label = lv_label_create(lv_scr_act());
    lv_label_set_text(text_label, content);
    lv_obj_set_size(text_label, 600, LV_SIZE_CONTENT);  // 宽度600，高度自动
    lv_obj_set_pos(text_label, 100, 180);  // 位置从x=100开始，y=180（在副标题下方）
    lv_obj_set_style_text_font(text_label, &chinese, 0);
    lv_obj_set_style_text_color(text_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_align(text_label, LV_TEXT_ALIGN_LEFT, 0);  // 左对齐
    lv_label_set_long_mode(text_label, LV_LABEL_LONG_WRAP);  // 自动换行
}

void phone_start(void)
{
    // 获取屏幕分辨率
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 清空电话号码
    phone_number[0] = '\0';

    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x1a1a1a), 0);
    lv_obj_set_style_border_width(bg, 0, 0);

    // 添加返回按钮（创建在屏幕上，确保固定位置）
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);  // 使用绝对定位固定在左上角
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    // 将按钮提升到顶层
    lv_obj_move_foreground(back_btn);

    // 创建标题"通话"，顶部居中
    lv_obj_t *title = lv_label_create(lv_scr_act());
    lv_label_set_text(title, "通话");
    lv_obj_set_style_text_font(title, &chinese, 0);
    lv_obj_set_style_text_color(title, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(title, LV_ALIGN_TOP_MID, 0, 20);

    // 创建输入框背景（上移）
    lv_obj_t *input_bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(input_bg, disp_w - 60, 60);
    lv_obj_set_pos(input_bg, 30, 70);
    lv_obj_set_style_bg_color(input_bg, lv_color_hex(0x2d2d2d), 0);
    lv_obj_set_style_radius(input_bg, 10, 0);
    lv_obj_set_style_border_width(input_bg, 0, 0);

    // 创建输入标签显示电话号码
    lv_obj_t *input_label = lv_label_create(input_bg);
    lv_label_set_text(input_label, "");
    lv_obj_set_style_text_font(input_label, &chinese, 0);
    lv_obj_set_style_text_color(input_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_set_style_text_align(input_label, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_center(input_label);

    // 创建数字键盘容器
    lv_obj_t *numpad = lv_obj_create(lv_scr_act());
    lv_obj_set_size(numpad, 350, 320);
    lv_obj_align(numpad, LV_ALIGN_BOTTOM_MID, 0, -10);
    lv_obj_set_style_bg_color(numpad, lv_color_hex(0x252525), 0);
    lv_obj_set_style_radius(numpad, 15, 0);
    lv_obj_set_style_border_width(numpad, 0, 0);

    // 数字键盘布局：4行3列
    const char *nums[12] = {"1", "2", "3", "4", "5", "6", "7", "8", "9", "*", "0", "#"};

    int i;
    for (i = 0; i < 12; i++) {
        lv_obj_t *btn = lv_btn_create(numpad);
        lv_obj_set_size(btn, 65, 65);

        int row = i / 3;
        int col = i % 3;
        lv_obj_set_pos(btn, col * 80 + 10, row * 68 + 10);

        lv_obj_set_style_bg_color(btn, lv_color_hex(0x333333), 0);
        lv_obj_set_style_bg_color(btn, lv_color_hex(0x444444), LV_STATE_PRESSED);
        lv_obj_set_style_radius(btn, 32, 0);
        lv_obj_set_style_border_width(btn, 0, 0);

        // 创建数字标签
        lv_obj_t *num_label = lv_label_create(btn);
        lv_label_set_text(num_label, nums[i]);
        lv_obj_set_style_text_font(num_label, &chinese_ziku, 0);
        lv_obj_set_style_text_color(num_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(num_label);

        // 设置用户数据用于回调
        lv_obj_set_user_data(btn, input_label);

        // 添加点击事件
        if (strcmp(nums[i], "*") == 0) {
            lv_obj_add_event_cb(btn, numpad_btn_cb, LV_EVENT_CLICKED, (void*)"*");
        } else if (strcmp(nums[i], "#") == 0) {
            lv_obj_add_event_cb(btn, numpad_btn_cb, LV_EVENT_CLICKED, (void*)"#");
        } else {
            lv_obj_add_event_cb(btn, numpad_btn_cb, LV_EVENT_CLICKED, (void*)nums[i]);
        }
    }

    // 添加清除按钮（在键盘顶部左侧）
    lv_obj_t *clear_btn = lv_btn_create(numpad);
    lv_obj_set_size(clear_btn, 50, 50);
    lv_obj_set_pos(clear_btn, 250, 80);
    lv_obj_set_style_bg_color(clear_btn, lv_color_hex(0x444444), 0);
    lv_obj_set_style_radius(clear_btn, 22, 0);

    lv_obj_t *clear_label = lv_label_create(clear_btn);
    lv_label_set_text(clear_label, "C");
    lv_obj_set_style_text_font(clear_label, &chinese, 0);
    lv_obj_set_style_text_color(clear_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(clear_label);

    lv_obj_set_user_data(clear_btn, input_label);
    lv_obj_add_event_cb(clear_btn, clear_btn_cb, LV_EVENT_CLICKED, NULL);

    // 添加删除按钮（在清除按钮下方）
    lv_obj_t *delete_btn = lv_btn_create(numpad);
    lv_obj_set_size(delete_btn, 50, 50);
    lv_obj_set_pos(delete_btn, 250, 187);
    lv_obj_set_style_bg_color(delete_btn, lv_color_hex(0x444444), 0);
    lv_obj_set_style_radius(delete_btn, 22, 0);

    lv_obj_t *delete_img = lv_img_create(delete_btn);
    lv_img_set_src(delete_img, "S:/IOT/tao/picture/delete.png");
    lv_obj_set_size(delete_img, 30, 30);
    lv_obj_center(delete_img);

    lv_obj_set_user_data(delete_btn, input_label);
    lv_obj_add_event_cb(delete_btn, delete_btn_cb, LV_EVENT_CLICKED, NULL);

    // 添加拨打按钮（绿色，缩小尺寸）
    lv_obj_t *call_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(call_btn, 80, 80);
    lv_obj_align(call_btn, LV_ALIGN_BOTTOM_RIGHT, -20, -10);
    lv_obj_set_style_bg_color(call_btn, lv_color_hex(0x00c853), 0);
    lv_obj_set_style_radius(call_btn, 40, 0);  // 圆形按钮
    lv_obj_set_style_border_width(call_btn, 0, 0);

    lv_obj_t *call_img = lv_img_create(call_btn);
    lv_img_set_src(call_img, "S:/IOT/tao/picture/call.png");
    lv_obj_set_size(call_img, 40, 40);
    lv_obj_center(call_img);

    lv_obj_add_event_cb(call_btn, call_btn_cb, LV_EVENT_CLICKED, NULL);
}

void music_start(void)
{
    // 获取屏幕分辨率
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 停止之前的定时器
    if (music_timer) {
        lv_timer_del(music_timer);
        music_timer = NULL;
    }
    #if spin_album_art
    // 停止之前的旋转定时器
    if (rotate_timer) {
        lv_timer_del(rotate_timer);
        rotate_timer = NULL;
    }
    #endif

    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0xFFFFFF), 0);

    // 添加返回按钮（创建在屏幕上，确保固定位置）
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 80, 30);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_border_width(back_btn, 0, 0);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(back_btn, 5, 0);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_ziku, 0);
    lv_obj_center(back_label);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);
    lv_obj_move_foreground(back_btn);

    // 获取当前音乐信息
    music_list_p current = menu_ui.current_music;
    if (!current) return;

    // 专辑封面图片（60*60等比例缩放到180*180）
    lv_obj_t *album_art = lv_img_create(lv_scr_act());
    lv_img_set_src(album_art, current->music.img);
    lv_obj_set_size(album_art, 60, 60);
    lv_obj_set_pos(album_art, 100, 150);
    lv_obj_set_style_transform_zoom(album_art, 768, 0);
    lv_obj_set_style_radius(album_art, 100, 0);
    lv_obj_set_style_clip_corner(album_art, 1, 0);

    #if spin_album_art
    // 设置旋转中心点为图片中心（相对于对象自身，缩放3倍后180x180）
    lv_obj_set_style_transform_pivot_x(album_art, 30, 0);  // 圆心中心点x（180/2）
    lv_obj_set_style_transform_pivot_y(album_art, 30, 0);  // 圆心中心点y（180/2）
    // 保存封面图片对象指针
    album_art_obj = album_art;
    // 如果正在播放，启动旋转定时器
    if (menu_ui.is_playing && !rotate_timer) {
        rotate_timer = lv_timer_create(rotate_timer_cb, 33, NULL);  // 约30fps，流畅无卡顿
    }
    #endif
    // 右侧信息区域
    // 标题
    lv_obj_t *title_label = lv_label_create(lv_scr_act());
    lv_label_set_text(title_label, current->music.title);
    lv_obj_set_style_text_font(title_label, &chinese, 0);
    lv_obj_set_style_text_color(title_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_pos(title_label, 280, 50);

    // 艺术家
    lv_obj_t *artist_label = lv_label_create(lv_scr_act());
    lv_label_set_text(artist_label, current->music.artist);
    lv_obj_set_style_text_font(artist_label, &chinese, 0);
    lv_obj_set_style_text_color(artist_label, lv_color_hex(0xAAAAAA), 0);
    lv_obj_set_pos(artist_label, 280, 80);

    // 歌词区域
    char *lyrics = read_lyrics(current->music.index);

    // 1. 创建一个带滚动功能的容器（LVGL V8 正确用法）
    lv_obj_t *lyric_cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(lyric_cont, 400, 230);    // 宽400 高230
    lv_obj_set_pos(lyric_cont, 280, 110);     // 你的位置

    // 2. 开启滚动（最关键）
    lv_obj_set_scroll_dir(lyric_cont, LV_DIR_VER);  // 允许垂直滚动

    // 3. 美化：无边框、无背景、无滚动条
    lv_obj_set_style_border_width(lyric_cont, 0, 0);
    lv_obj_set_style_bg_opa(lyric_cont, LV_OPA_TRANSP, 0);
    lv_obj_set_scrollbar_mode(lyric_cont, LV_SCROLLBAR_MODE_OFF);

    lv_obj_t *lyrics_label = lv_label_create(lyric_cont);
    if (lyrics) {
        lv_label_set_text(lyrics_label, lyrics);
        free(lyrics);
    } else {
        lv_label_set_text(lyrics_label, "暂无歌词");
    }
    //lv_obj_set_size(lyrics_label, 400, 230);
    //lv_obj_set_pos(lyrics_label, 280, 110);
    lv_obj_set_style_text_font(lyrics_label, &chinese, 0);
    lv_obj_set_style_text_color(lyrics_label, lv_color_hex(0xCCCCCC), 0);
    lv_obj_set_style_text_align(lyrics_label, LV_TEXT_ALIGN_LEFT, 0);
    lv_label_set_long_mode(lyrics_label, LV_LABEL_LONG_WRAP);

    // 底部控制区域
    // 获取当前歌曲时长（秒）
    int total_time_sec = current->music.time;
    
    // 当前时间标签（左边）
    current_time_label = lv_label_create(lv_scr_act());
    char time_str[10];
    sprintf(time_str, "%02d:%02d", menu_ui.current_time / 60, menu_ui.current_time % 60);
    lv_label_set_text(current_time_label, time_str);
    lv_obj_set_style_text_font(current_time_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(current_time_label, lv_color_hex(0x444444), 0);
    lv_obj_set_pos(current_time_label, 80, disp_h - 100);

    // 滑动条（中间）
    progress_bar = lv_slider_create(lv_scr_act());
    lv_obj_set_size(progress_bar, 520, 15);
    lv_obj_set_pos(progress_bar, 150, disp_h - 100);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0x444444), LV_PART_MAIN);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0xFF69B4), LV_PART_INDICATOR);
    lv_obj_set_style_bg_color(progress_bar, lv_color_hex(0xFF69B4), LV_PART_KNOB);
    lv_slider_set_range(progress_bar, 0, total_time_sec);  // 使用当前歌曲时长
    lv_slider_set_value(progress_bar, menu_ui.current_time, LV_ANIM_OFF);
    // 添加值变化事件
    lv_obj_add_event_cb(progress_bar, progress_bar_drag_cb, LV_EVENT_VALUE_CHANGED, NULL);

    // 总时间标签（右边）
    total_time_label = lv_label_create(lv_scr_act());
    char total_time_str[10];
    sprintf(total_time_str, "%02d:%02d", total_time_sec / 60, total_time_sec % 60);
    lv_label_set_text(total_time_label, total_time_str);
    lv_obj_set_style_text_font(total_time_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(total_time_label, lv_color_hex(0x444444), 0);
    lv_obj_set_pos(total_time_label, 680, disp_h - 100);

    // 上一首按钮
    lv_obj_t *prev_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(prev_btn, 50, 50);
    lv_obj_set_pos(prev_btn, 280, disp_h - 60);
    lv_obj_set_style_bg_color(prev_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(prev_btn, 25, 0);
    lv_obj_set_style_border_width(prev_btn, 0, 0);

    lv_obj_t *prev_img = lv_img_create(prev_btn);
    lv_img_set_src(prev_img, "S:/IOT/tao/picture/prev.png");
    lv_obj_set_size(prev_img, 30, 30);
    lv_obj_center(prev_img);
    lv_obj_add_event_cb(prev_btn, music_prev_cb, LV_EVENT_CLICKED, NULL);

    // 播放/暂停按钮
    lv_obj_t *play_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(play_btn, 60, 60);
    lv_obj_set_pos(play_btn, 350, disp_h - 65);
    lv_obj_set_style_bg_color(play_btn, lv_color_hex(0xFF69B4), 0);
    lv_obj_set_style_radius(play_btn, 30, 0);
    lv_obj_set_style_border_width(play_btn, 0, 0);

    lv_obj_t *play_img = lv_img_create(play_btn);
    if (menu_ui.is_playing) {
        lv_img_set_src(play_img, "S:/IOT/tao/picture/pause.png");
        music_timer = lv_timer_create(music_timer_cb, 1000, NULL);
    } else {
        lv_img_set_src(play_img, "S:/IOT/tao/picture/play.png");
    }
    lv_obj_set_size(play_img, 30, 30);
    lv_obj_center(play_img);
    lv_obj_add_event_cb(play_btn, music_play_pause_cb, LV_EVENT_CLICKED, NULL);

    // 下一首按钮
    lv_obj_t *next_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(next_btn, 50, 50);
    lv_obj_set_pos(next_btn, 430, disp_h - 60);
    lv_obj_set_style_bg_color(next_btn, lv_color_hex(0x333333), 0);
    lv_obj_set_style_radius(next_btn, 25, 0);
    lv_obj_set_style_border_width(next_btn, 0, 0);

    lv_obj_t *next_img = lv_img_create(next_btn);
    lv_img_set_src(next_img, "S:/IOT/tao/picture/next.png");
    lv_obj_set_size(next_img, 30, 30);
    lv_obj_center(next_img);
    lv_obj_add_event_cb(next_btn, music_next_cb, LV_EVENT_CLICKED, NULL);
}


// 更新底部圆点指示器
static void update_indicator(int cur_page) {
    for (int i = 0; i < APPLIST_PAGE_COUNT; i++) {
        if (i == cur_page) {
            lv_obj_set_style_bg_color(dot[i], lv_color_white(), 0);
            lv_obj_set_size(dot[i], 10, 10);
        } else {
            lv_obj_set_style_bg_color(dot[i], lv_color_hex(0x888888), 0);
            lv_obj_set_size(dot[i], 6, 6);
        }
    }
}

// 滑动事件回调（LVGL v8.0 标准写法）
static void scroll_event_cb(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);         // 获取事件目标对象
    lv_coord_t x = lv_obj_get_scroll_x(obj);        // 获取当前滚动位置，滚了多少像素点
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);    // 获取屏幕宽度
    int idx = (x + disp_w / 2) / disp_w;            // 计算当前页面索引（滚>一半，切换下一页）
    update_indicator(idx);
}

void applist_start(void) {
    // 获取屏幕分辨率
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 清除当前屏幕
    lv_obj_clean(lv_scr_act());

    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x1a1a2e), 0);

    // 返回按钮
    lv_obj_t *back_btn = lv_btn_create(lv_scr_act());
    lv_obj_set_size(back_btn, 100, 50);
    lv_obj_set_pos(back_btn, 20, 20);
    lv_obj_set_style_bg_color(back_btn, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(back_btn, 10, 0);
    lv_obj_add_event_cb(back_btn, back_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *back_label = lv_label_create(back_btn);
    lv_label_set_text(back_label, "返回");
    lv_obj_set_style_text_font(back_label, &chinese_ziku, 0);
    lv_obj_set_style_text_color(back_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_center(back_label);

    // ========== 创建滑动父容器 ==========
    page_parent = lv_obj_create(lv_scr_act());
    lv_obj_set_size(page_parent, disp_w - 40, disp_h - 160);
    lv_obj_set_pos(page_parent, 20, 80);
    lv_obj_set_style_bg_color(page_parent, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(page_parent, 10, 0);
    lv_obj_set_style_border_width(page_parent, 0, 0);
    lv_obj_set_scroll_dir(page_parent, LV_DIR_HOR);           // 水平滑动
    lv_obj_set_scroll_snap_x(page_parent, LV_SCROLL_SNAP_CENTER); // 分页吸附,滑动超过一半，切换下一页，并居中
    lv_obj_set_scrollbar_mode(page_parent, LV_SCROLLBAR_MODE_OFF); // 隐藏滚动条

    // 绑定滑动事件 → 自动更新圆点
    lv_obj_add_event_cb(page_parent, scroll_event_cb, LV_EVENT_SCROLL, NULL);

    // 创建样式
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    lv_style_set_transform_zoom(&style_pressed, 422);

    // ========== 第一页 ==========
    page[0] = lv_obj_create(page_parent);
    lv_obj_set_size(page[0], disp_w - 40, disp_h - 160);
    lv_obj_align(page[0], LV_ALIGN_TOP_LEFT, 0, 0);
    lv_obj_set_style_bg_color(page[0], lv_color_hex(0x16213e), 0);
    lv_obj_set_style_border_width(page[0], 0, 0);

    // 地图按钮
    lv_obj_t *map_btn = lv_imgbtn_create(page[0]);
    lv_obj_set_size(map_btn, 60, 60);
    lv_obj_set_pos(map_btn, 92, 60);
    lv_obj_set_style_radius(map_btn, 5, 0);
    lv_obj_set_style_clip_corner(map_btn, 1, 0);
    lv_obj_set_style_transform_zoom(map_btn, 384, 0);
    lv_obj_add_style(map_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(map_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/map.png", NULL);
    lv_obj_add_event_cb(map_btn, map_btn_cb, LV_EVENT_CLICKED, NULL);

    // 音乐按钮
    lv_obj_t *music_btn = lv_imgbtn_create(page[0]);
    lv_obj_set_size(music_btn, 60, 60);
    lv_obj_set_pos(music_btn, 244, 60);
    lv_obj_set_style_radius(music_btn, 5, 0);
    lv_obj_set_style_clip_corner(music_btn, 1, 0);
    lv_obj_set_style_transform_zoom(music_btn, 384, 0);
    lv_obj_add_style(music_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(music_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/music.png", NULL);
    lv_obj_add_event_cb(music_btn, music_play_btn_cb, LV_EVENT_CLICKED, NULL);

    // 电话按钮
    lv_obj_t *phone_btn = lv_imgbtn_create(page[0]);
    lv_obj_set_size(phone_btn, 60, 60);
    lv_obj_set_pos(phone_btn, 396, 60);
    lv_obj_set_style_radius(phone_btn, 5, 0);
    lv_obj_set_style_clip_corner(phone_btn, 1, 0);
    lv_obj_set_style_transform_zoom(phone_btn, 384, 0);
    lv_obj_add_style(phone_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(phone_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/phone.png", NULL);
    lv_obj_add_event_cb(phone_btn, phone_btn_cb, LV_EVENT_CLICKED, NULL);

    // ========== 第二页 ==========
    page[1] = lv_obj_create(page_parent);
    lv_obj_set_size(page[1], disp_w - 40, disp_h - 160);
    lv_obj_align(page[1], LV_ALIGN_TOP_LEFT, disp_w - 40, 0);
    lv_obj_set_style_bg_color(page[1], lv_color_hex(0x16213e), 0);
    lv_obj_set_style_border_width(page[1], 0, 0);

    // 小说按钮
    lv_obj_t *novel_btn = lv_imgbtn_create(page[1]);
    lv_obj_set_size(novel_btn, 60, 60);
    lv_obj_set_pos(novel_btn, 92, 60);
    lv_obj_set_style_radius(novel_btn, 5, 0);
    lv_obj_set_style_clip_corner(novel_btn, 1, 0);
    lv_obj_set_style_transform_zoom(novel_btn, 384, 0);
    lv_obj_add_style(novel_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(novel_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/novel.png", NULL);
    lv_obj_add_event_cb(novel_btn, quote_cb, LV_EVENT_CLICKED, NULL);

    // 设置按钮
    lv_obj_t *set_btn = lv_imgbtn_create(page[1]);
    lv_obj_set_size(set_btn, 60, 60);
    lv_obj_set_pos(set_btn, 244, 60);
    lv_obj_set_style_radius(set_btn, 5, 0);
    lv_obj_set_style_clip_corner(set_btn, 1, 0);
    lv_obj_set_style_transform_zoom(set_btn, 384, 0);
    lv_obj_add_style(set_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(set_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/set.png", NULL);
    //lv_obj_add_event_cb(set_btn, set_btn_cb, LV_EVENT_CLICKED, NULL);

    // ========== 第三页 ==========
    page[2] = lv_obj_create(page_parent);
    lv_obj_set_size(page[2], disp_w - 40, disp_h - 160);
    lv_obj_align(page[2], LV_ALIGN_TOP_LEFT, 2 * (disp_w - 40), 0);
    lv_obj_set_style_bg_color(page[2], lv_color_hex(0x16213e), 0);
    lv_obj_set_style_border_width(page[2], 0, 0);

    // 更多按钮
    lv_obj_t *more_btn = lv_imgbtn_create(page[2]);
    lv_obj_set_size(more_btn, 60, 60);
    lv_obj_set_pos(more_btn, 92, 60);
    lv_obj_set_style_radius(more_btn, 5, 0);
    lv_obj_set_style_clip_corner(more_btn, 1, 0);
    lv_obj_set_style_transform_zoom(more_btn, 384, 0);
    lv_obj_add_style(more_btn, &style_pressed, LV_STATE_PRESSED);
    lv_imgbtn_set_src(more_btn, LV_IMGBTN_STATE_RELEASED, NULL, "S:/IOT/tao/picture/more.png", NULL);

    // ========== 底部圆点指示器 ==========
    dot_container = lv_obj_create(lv_scr_act());
    lv_obj_set_size(dot_container, 100, 30);
    lv_obj_align(dot_container, LV_ALIGN_BOTTOM_MID, 0, -20);
    lv_obj_set_style_bg_opa(dot_container, LV_OPA_TRANSP, 0);
    lv_obj_clear_flag(dot_container, LV_OBJ_FLAG_SCROLLABLE);

    // 创建小圆点
    for (int i = 0; i < APPLIST_PAGE_COUNT; i++) {
        dot[i] = lv_obj_create(dot_container);
        lv_obj_set_style_radius(dot[i], LV_RADIUS_CIRCLE, 0);
        lv_obj_align(dot[i], LV_ALIGN_LEFT_MID, 25 * i, 0);
    }

    // 默认显示第 0 页
    update_indicator(0);
}

/********************时间设置功能（使用lv_roller组件）*/
#if top_icon_start

// 确认按钮回调 - 更新menu中的时间显示
static void confirm_time_cb(lv_event_t *e) {
    // 获取滚轮选中的值并更新全局变量
    global_hour = lv_roller_get_selected(g_roller_hour);
    global_minute = lv_roller_get_selected(g_roller_min);
    
    // 更新当前时间状态标签
    if (g_time_status_label) {
        char buf[128];
        snprintf(buf, sizeof(buf), "当前时间：%02d:%02d", global_hour, global_minute);
        lv_label_set_text(g_time_status_label, buf);
    }
}

void set_start(void) {
    // 获取屏幕分辨率
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);
    lv_coord_t disp_h = lv_disp_get_ver_res(NULL);

    // 清除当前屏幕
    lv_obj_clean(lv_scr_act());

    // 设置背景颜色
    lv_obj_t *bg = lv_obj_create(lv_scr_act());
    lv_obj_set_size(bg, disp_w, disp_h);
    lv_obj_set_pos(bg, 0, 0);
    lv_obj_set_style_border_width(bg, 0, 0);
    lv_obj_set_style_bg_color(bg, lv_color_hex(0x1a1a2e), 0);

    // 返回按钮
    lv_obj_t *btn_back = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn_back, 80, 40);
    lv_obj_set_pos(btn_back, 20, 20);
    lv_obj_set_style_bg_color(btn_back, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(btn_back, 5, 0);
    lv_obj_add_event_cb(btn_back, back_event_handler, LV_EVENT_CLICKED, NULL);

    lv_obj_t *label_back = lv_label_create(btn_back);
    lv_label_set_text(label_back, "返回");
    lv_obj_set_style_text_font(label_back, &chinese_ziku, 0);
    lv_obj_center(label_back);

    // 标题
    lv_obj_t *label_title = lv_label_create(lv_scr_act());
    lv_label_set_text(label_title, "时间设置");
    lv_obj_set_style_text_font(label_title, &chinese_ziku, 0);
    lv_obj_set_style_text_color(label_title, lv_color_hex(0x2196F3), 0);
    lv_obj_align(label_title, LV_ALIGN_TOP_MID, 0, 30);

    // 容器
    lv_obj_t *cont = lv_obj_create(lv_scr_act());
    lv_obj_set_size(cont, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
    lv_obj_align(cont, LV_ALIGN_CENTER, 0, 0);
    lv_obj_set_style_bg_color(cont, lv_color_hex(0x16213e), 0);
    lv_obj_set_style_radius(cont, 10, 0);
    lv_obj_set_style_border_width(cont, 0, 0);
    lv_obj_set_flex_flow(cont, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(cont, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_gap(cont, 30, LV_PART_MAIN);

    // 小时标签
    lv_obj_t *label_h = lv_label_create(cont);
    lv_label_set_text(label_h, "时");
    lv_obj_set_style_text_font(label_h, &chinese_ziku, 0);
    lv_obj_set_style_text_color(label_h, lv_color_hex(0xFFFFFF), 0);
    
    // 小时滚轮
    g_roller_hour = lv_roller_create(cont);
    lv_roller_set_options(g_roller_hour,
                           "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n11\n"
                           "12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23",
                           LV_ROLLER_MODE_NORMAL);
    lv_roller_set_selected(g_roller_hour, (uint16_t)global_hour, LV_ANIM_OFF);
    lv_obj_set_size(g_roller_hour, 80, 150);
    lv_obj_align_to(g_roller_hour, label_h, LV_ALIGN_OUT_RIGHT_MID, 20, 0);

    // 分钟标签
    lv_obj_t *label_m = lv_label_create(cont);
    lv_label_set_text(label_m, "分");
    lv_obj_set_style_text_font(label_m, &chinese_ziku, 0);
    lv_obj_set_style_text_color(label_m, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align_to(label_m, g_roller_hour, LV_ALIGN_OUT_RIGHT_MID, 30, 0);
    
    // 分钟滚轮
    g_roller_min = lv_roller_create(cont);
    lv_roller_set_options(g_roller_min,
                           "00\n01\n02\n03\n04\n05\n06\n07\n08\n09\n10\n"
                           "11\n12\n13\n14\n15\n16\n17\n18\n19\n20\n21\n22\n23\n"
                           "24\n25\n26\n27\n28\n29\n30\n31\n32\n33\n34\n35\n"
                           "36\n37\n38\n39\n40\n41\n42\n43\n44\n45\n46\n47\n"
                           "48\n49\n50\n51\n52\n53\n54\n55\n56\n57\n58\n59",
                           LV_ROLLER_MODE_NORMAL);
    lv_roller_set_selected(g_roller_min, (uint16_t)global_minute, LV_ANIM_OFF);
    lv_obj_set_size(g_roller_min, 80, 150);
    lv_obj_align_to(g_roller_min, label_m, LV_ALIGN_OUT_RIGHT_MID, 20, 0);


    // 确认按钮
    lv_obj_t *btn_ok = lv_btn_create(lv_scr_act());
    lv_obj_set_size(btn_ok, 100, 60);
    lv_obj_align(btn_ok, LV_ALIGN_BOTTOM_RIGHT, -100, -20);
    lv_obj_set_style_bg_color(btn_ok, lv_color_hex(0x4CAF50), 0);
    lv_obj_set_style_radius(btn_ok, 10, 0);
    lv_obj_add_event_cb(btn_ok, confirm_time_cb, LV_EVENT_CLICKED, NULL);

    lv_obj_t *lab_ok = lv_label_create(btn_ok);
    lv_label_set_text(lab_ok, "确认");
    lv_obj_set_style_text_font(lab_ok, &chinese, 0);
    lv_obj_center(lab_ok);

    // 当前时间状态标签
    g_time_status_label = lv_label_create(lv_scr_act());
    char buf[128];
    snprintf(buf, sizeof(buf), "当前时间：%02d:%02d", global_hour, global_minute);
    lv_label_set_text(g_time_status_label, buf);
    lv_obj_set_style_text_font(g_time_status_label, &chinese, 0);
    lv_obj_set_style_text_color(g_time_status_label, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(g_time_status_label, LV_ALIGN_BOTTOM_MID, 0, -50);
}
#endif