#ifndef __LIST_H__
#define __LIST_H__

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    int index;
    char title[50];
    char img[50];
    char artist[50];
    char albummid[50];
    char songmid[50];
    int time;
} music_item_t;

typedef struct music_list{
    music_item_t music;
    struct music_list *next_node;
    struct music_list *prev_node;
}music_list_t, *music_list_p;

// 全局变量声明
extern int music_count;

// 链表操作函数声明
music_list_p init_head(void);
music_list_p init_node(music_item_t music);
int insert_node_tail(music_list_p head, music_item_t music);
music_list_p music_list_init(void);
void music_list_delete(music_list_p head);

#endif /* __LIST_H__ */
