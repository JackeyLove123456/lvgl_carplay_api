#项目名称
	基于linux开发板的汽车中控屏（carplay）

#项目介绍
	本项目是基于linux开发板完成的汽车中控屏（carplay）。
	能够实现阅读小说，播放音乐，打开地图，拨打电话，打开应用列表等功能

#环境依赖
	ununtu20.04 、Linux环境、ARM6818开发板、交叉编译工具链

#目录结构
├── bin
	└── demo
├── include/
	├── app.h
	├── logo.h
	├── lv_font_source_han_sans_bold.h
	└── menu.h

├── lib
	//库文件
├── Makefile		//工程管理文件
├── main
	├── main.c	//main函数文件夹
	└── main.o

└──src
	├── app.c
	├── app.o
	├── chinese.c
	├── chinese.o
	├── chinese_ziku.c
	├── chinese_ziku.o
	├── logo.c
	├── logo.o
	├── lv_font_source_han_sans_bold_20.c
	├── lv_font_source_han_sans_bold_20.o
	├── menu.c
	└── menu.o


V1.0.3版本：
	1. 新增了高德地图api，仅仅嵌入了静态地图，没有实现动态地图功能
	2.新增了高德地图中获取天气的功能
	3.新增了music.c功能，调用qq音乐api，实现播放音乐的功能，但音画不同步，有bug，而且搜索功能不能在播放的时候使用


#版本
V1.0.3版本

#作者 	
tao 

#时间
2026.04.29

#联系方式
QQ：
