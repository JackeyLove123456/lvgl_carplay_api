/**
 * @file list.c
 * @brief 音乐链表管理模块
 * 
 * 实现音乐播放列表的双向循环链表数据结构，提供链表初始化、节点创建、
 * 插入、删除等操作，并包含默认音乐数据的初始化。
 */
#include "list.h"

// 全局变量：已添加的音乐总数
int music_count = 0;

/**
 * @brief 初始化链表头节点
 * 
 * 创建一个空的双向循环链表头节点，头节点不存储实际音乐数据（index=0）
 * 
 * @return 成功返回头节点指针，失败返回 NULL
 */
music_list_p init_head(void)
{
    music_list_p head = (music_list_p)malloc(sizeof(music_list_t));
    if (head == NULL)
    {
        printf("malloc fail\n");
        return NULL;
    }
    // 初始化头节点数据为空
    head->music.index = 0;
    strcpy(head->music.title, "");
    strcpy(head->music.img, "");
    strcpy(head->music.artist, "");
    strcpy(head->music.albummid, "");
    strcpy(head->music.songmid, "");
    head->music.time = 0;
    // 循环链表：头尾相连
    head->next_node = head;
    head->prev_node = head;
    return head;
}

/**
 * @brief 创建音乐节点
 * 
 * 根据传入的音乐信息创建一个新的链表节点
 * 
 * @param music 音乐项结构体
 * @return 成功返回新节点指针，失败返回 NULL
 */
music_list_p init_node(music_item_t music)
{
    music_list_p node = (music_list_p)malloc(sizeof(music_list_t));
    if (node == NULL)
    {
        printf("malloc fail\n");
        return NULL;
    }
    // 自增音乐计数作为索引
    music_count++;
    node->music.index = music_count;
    // 复制音乐数据
    strcpy(node->music.title, music.title);
    strcpy(node->music.img, music.img);
    strcpy(node->music.artist, music.artist);
    strcpy(node->music.albummid, music.albummid);
    strcpy(node->music.songmid, music.songmid);
    node->music.time = music.time;
    // 初始化指针为空
    node->next_node = NULL;
    node->prev_node = NULL;
    return node;
}

/**
 * @brief 在链表尾部插入新节点
 * 
 * 将新的音乐节点插入到双向循环链表的尾部
 * 
 * @param head 链表头节点
 * @param music 音乐项结构体
 * @return 成功返回 0，失败返回 -1
 */
int insert_node_tail(music_list_p head, music_item_t music)
{
    if (head == NULL)
    {
        printf("head is NULL\n");
        return -1;
    }
    // 创建新节点
    music_list_p node = init_node(music);
    music_list_p temp = head;
    if (node == NULL)
    {
        printf("malloc fail\n");
        return -1;
    }
    // 找到最后一个节点
    while (temp->next_node != head)
    {
        temp = temp->next_node;
    }

    // 插入到尾部，维护双向链表关系
    node->next_node = head;      // 新节点指向头
    node->prev_node = temp;      // 新节点前驱指向原尾部
    temp->next_node = node;      // 原尾部指向新节点
    head->prev_node = node;      // 头节点前驱指向新节点
    return 0;
}

/**
 * @brief 初始化音乐播放列表
 * 
 * 创建一个包含默认三首歌曲的双向循环链表
 * 
 * @return 成功返回头节点指针，失败返回 NULL
 */
music_list_p music_list_init(void)
{
    music_list_p head = init_head();
    if (head == NULL)
    {
        printf("init_head fail\n");
        return NULL;
    }
    
    // 初始化三首默认歌曲
    // 格式：{索引, 歌名, 封面路径, 歌手, 专辑ID, 歌曲ID, 时长(秒)}
    music_item_t music1 = {0, "ENEMY", "S:/IOT/tao/picture/song1.png", "Imagine Dragons", "000XSGq02cLryO", "000PrVH61RayLn", 173};
    music_item_t music2 = {0, "浮夸", "S:/IOT/tao/picture/song2.png", "陈奕迅", "003J6fvc0bVJon", "002ejEdb4KTwBw", 283};
    music_item_t music3 = {0, "够钟", "S:/IOT/tao/picture/song3.png", "周柏豪", "003rRgZY4NWnKn", "000ifGrD2lq0w1", 228};

    // 依次插入链表
    insert_node_tail(head, music1);
    insert_node_tail(head, music2);
    insert_node_tail(head, music3);

    return head;
}

/**
 * @brief 释放链表所有节点内存
 * 
 * 遍历整个链表并释放所有节点的内存空间
 * 
 * @param head 链表头节点
 */
void music_list_delete(music_list_p head)
{
    if (head == NULL)
    {
        printf("head is NULL\n");
        return;
    }
    // 从头节点的下一个节点开始遍历
    music_list_p temp = head->next_node;
    while (temp != head)
    {
        music_list_p next = temp->next_node;
        free(temp);
        temp = next;
    }
    // 释放头节点
    free(head);
}