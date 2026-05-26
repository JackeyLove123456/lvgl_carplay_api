#
# Makefile
#-L/home/gec/freetype-2.12.1/tmp/lib -I/home/gec/freetype-2.12.1/tmp/include/freetype2
CC = arm-linux-gcc
LVGL_DIR_NAME ?= lvgl
LVGL_DIR ?= ${shell pwd}
CFLAGS ?= -O3 -g0   -I$(LVGL_DIR)/ -I./include -I./lv_chinese_ime-master -I./lv_chinese_ime-master/src -Wall  -std=gnu99
LDFLAGS ?= -lm -lpthread
BIN = bin/demo


#Collect the files to compile
MAINSRC = ./main/main.c 
#新增测试源文件
TESTSRC = $(wildcard ./src/*.c ./lv_chinese_ime-master/src/*.c) ##1. 添加新的源文件
#TESTSRC = ./tao/mywin.c  ./tao/chinese_ziku.c  ./tao/lv_font_source_han_sans_bold_20.c

include $(LVGL_DIR)/lvgl/lvgl.mk
include $(LVGL_DIR)/lv_drivers/lv_drivers.mk

CSRCS +=$(LVGL_DIR)/mouse_cursor_icon.c 

OBJEXT ?= .o

AOBJS = $(ASRCS:.S=$(OBJEXT))
COBJS = $(CSRCS:.c=$(OBJEXT))

MAINOBJ = $(MAINSRC:.c=$(OBJEXT))
#新增测试对象文件
TESTOBJ = $(TESTSRC:.c=$(OBJEXT))



SRCS = $(ASRCS) $(CSRCS) $(MAINSRC)
OBJS = $(AOBJS) $(COBJS) $(TESTOBJ)

## MAINOBJ -> OBJFILES


all: default

%.o: %.c
	@$(CC)  $(CFLAGS) -c $< -o $@
	@echo "CC $<"
    
default: $(AOBJS) $(COBJS) $(MAINOBJ) $(TESTOBJ)
	$(CC) -o $(BIN) $(MAINOBJ) $(TESTOBJ) $(AOBJS) $(COBJS) $(LDFLAGS)

clean: 
	rm -f $(BIN) $(AOBJS) $(COBJS) $(MAINOBJ) $(TESTOBJ)

