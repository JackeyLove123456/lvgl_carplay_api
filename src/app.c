/**
 * @file app.c
 * @brief 应用列表和功能模块实现
 * 
 * 本文件包含以下功能模块：
 * 1. 应用列表页面（支持左右滑动切换）
 * 2. 电话功能（数字键盘输入和拨打界面）
 * 3. 小说阅读功能（从文件读取小说内容）
 * 4. 时间设置功能（使用滚轮组件选择时间）
 */

#include "../include/app.h"

/* 应用列表页面数量 */
#define APPLIST_PAGE_COUNT 3 

// 全局变量用于存储输入的电话号码
static char phone_number[20] = {0};

// 应用列表页面相关全局变量
static lv_obj_t *page_parent = NULL;        // 应用列表页面父容器
static lv_obj_t *page[APPLIST_PAGE_COUNT];  // 应用列表页面数组
static lv_obj_t *dot_container = NULL;      // 应用列表页面指示器父容器
static lv_obj_t *dot[APPLIST_PAGE_COUNT];   // 应用列表页面指示器数组

// 时间设置相关全局变量
static lv_obj_t *g_roller_hour = NULL;      // 小时选择滚轮
static lv_obj_t *g_roller_min = NULL;       // 分钟选择滚轮
static lv_obj_t *g_time_status_label = NULL; // 时间状态显示标签

/**
 * @brief 返回事件处理函数
 * 
 * 处理从子页面返回主菜单的逻辑：
 * 1. 停止音乐播放器定时器
 * 2. 保存当前播放状态
 * 3. 清理当前屏幕
 * 4. 初始化主菜单
 * 
 * @param e LVGL事件对象
 */
void back_event_handler(lv_event_t *e)
{
    lv_obj_t *scr = lv_scr_act();
    if (scr != NULL)
    {
        // 先停止音乐播放器的所有定时器，避免回调访问已销毁的对象
        music_stop_timers();
        
        // 调用 menu_deinit() 保存当前播放状态
        menu_deinit();
        
        // 清理当前屏幕
        lv_obj_clean(scr);
        
        // 初始化主菜单
        menu_init();
    }
}


/**
 * @brief 数字键盘点击回调函数
 * 
 * 当用户点击数字键盘按钮时，将数字添加到电话号码中
 * 
 * @param e LVGL事件对象
 */
static void numpad_btn_cb(lv_event_t *e) {
    lv_obj_t *btn = lv_event_get_target(e);
    const char *num = lv_event_get_user_data(e);

    int len = strlen(phone_number);
    // 限制电话号码长度不超过19位
    if (len < 19 && num != NULL) {
        strcat(phone_number, num);  // 字符串拼接
        // 更新输入框显示
        lv_obj_t *input_label = lv_obj_get_user_data(btn);
        if (input_label) {
            lv_label_set_text(input_label, phone_number);
        }
    }
}

/**
 * @brief 清除按钮回调函数
 * 
 * 清空当前输入的电话号码
 * 
 * @param e LVGL事件对象
 */
static void clear_btn_cb(lv_event_t *e) {
    phone_number[0] = '\0';
    // 更新输入框显示
    lv_obj_t *btn = lv_event_get_target(e);
    lv_obj_t *input_label = lv_obj_get_user_data(btn);
    if (input_label) {
        lv_label_set_text(input_label, "");
    }
}

/**
 * @brief 删除按钮回调函数
 * 
 * 删除电话号码的最后一位
 * 
 * @param e LVGL事件对象
 */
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

/**
 * @brief 拨打按钮回调函数
 * 
 * 显示拨打界面，显示正在拨打的电话号码
 * 
 * @param e LVGL事件对象
 */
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

    // 电话号码标签（绿色高亮显示）
    lv_obj_t *phone_label = lv_label_create(lv_scr_act());
    lv_label_set_text(phone_label, phone_number);
    lv_obj_set_style_text_font(phone_label, &lv_font_montserrat_48, 0);
    lv_obj_set_style_text_color(phone_label, lv_color_hex(0x00ff88), 0);
    lv_obj_align(phone_label, LV_ALIGN_TOP_MID, 0, 180);
}

/**
 * @brief 小说阅读功能入口
 * 
 * 从 novel.txt 文件读取小说内容并显示
 */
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

    // 让按钮悬浮固定，不跟着滚动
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

/**
 * @brief 电话功能入口
 * 
 * 创建电话拨号界面，包含数字键盘和拨打按钮
 */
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

    // 创建输入框背景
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
        lv_obj_set_style_radius(btn, 32, 0);  // 圆形按钮
        lv_obj_set_style_border_width(btn, 0, 0);

        // 创建数字标签
        lv_obj_t *num_label = lv_label_create(btn);
        lv_label_set_text(num_label, nums[i]);
        lv_obj_set_style_text_font(num_label, &chinese_ziku, 0);
        lv_obj_set_style_text_color(num_label, lv_color_hex(0xFFFFFF), 0);
        lv_obj_center(num_label);

        // 设置用户数据用于回调（传递输入标签指针）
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

    // 添加清除按钮（在键盘顶部右侧）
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

    // 添加拨打按钮（绿色圆形按钮，位于右下角）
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


/**
 * @brief 更新底部圆点指示器
 * 
 * 根据当前页面索引更新圆点的颜色和大小
 * 
 * @param cur_page 当前页面索引
 */
static void update_indicator(int cur_page) {
    for (int i = 0; i < APPLIST_PAGE_COUNT; i++) {
        if (i == cur_page) {
            // 当前页面的圆点：白色，较大
            lv_obj_set_style_bg_color(dot[i], lv_color_white(), 0);
            lv_obj_set_size(dot[i], 10, 10);
        } else {
            // 非当前页面的圆点：灰色，较小
            lv_obj_set_style_bg_color(dot[i], lv_color_hex(0x888888), 0);
            lv_obj_set_size(dot[i], 6, 6);
        }
    }
}

/**
 * @brief 滑动事件回调
 * 
 * 当用户滑动应用列表时，计算当前页面索引并更新指示器
 * 
 * @param e LVGL事件对象
 */
static void scroll_event_cb(lv_event_t *e) {
    lv_obj_t *obj = lv_event_get_target(e);         // 获取事件目标对象
    lv_coord_t x = lv_obj_get_scroll_x(obj);        // 获取当前滚动位置
    lv_coord_t disp_w = lv_disp_get_hor_res(NULL);  // 获取屏幕宽度
    int idx = (x + disp_w / 2) / disp_w;            // 计算当前页面索引（滚动超过一半切换页面）
    update_indicator(idx);
}

/**
 * @brief 应用列表页面入口
 * 
 * 创建支持左右滑动切换的应用列表界面
 */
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
    lv_obj_set_scroll_snap_x(page_parent, LV_SCROLL_SNAP_CENTER); // 分页吸附
    lv_obj_set_scrollbar_mode(page_parent, LV_SCROLLBAR_MODE_OFF); // 隐藏滚动条

    // 绑定滑动事件 → 自动更新圆点指示器
    lv_obj_add_event_cb(page_parent, scroll_event_cb, LV_EVENT_SCROLL, NULL);

    // 创建按钮按下样式（放大效果）
    static lv_style_t style_pressed;
    lv_style_init(&style_pressed);
    lv_style_set_transform_zoom(&style_pressed, 422);

    // ========== 第一页（地图、音乐、电话） ==========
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

    // ========== 第二页（小说、设置） ==========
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

    // ========== 第三页（更多） ==========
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

/******************** 时间设置功能（使用lv_roller组件）********************/
#if top_icon_start

/**
 * @brief 确认按钮回调 - 更新时间显示
 * 
 * 获取滚轮选中的值并更新全局时间变量和显示标签
 * 
 * @param e LVGL事件对象
 */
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

/**
 * @brief 时间设置功能入口
 * 
 * 创建时间设置界面，使用滚轮组件选择小时和分钟
 */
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

    // 容器（用于水平排列滚轮）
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
    
    // 小时滚轮（00-23）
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
    
    // 分钟滚轮（00-59）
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
    lv_obj_align(g_time_status_label, LV_ALIGN_BOTTOM_LEFT, 20, -20);
}

#endif
