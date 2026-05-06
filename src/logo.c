#include "../include/logo.h"
#include "../include/menu.h"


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
}