#include "list.h"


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
    strcpy(head->music.albummid, "");
    strcpy(head->music.songmid, "");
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
    strcpy(node->music.albummid, music.albummid);
    strcpy(node->music.songmid, music.songmid);
    node->music.time = music.time;
    node->next_node = NULL;
    node->prev_node = NULL;
    return node;
}

int insert_node_tail(music_list_p head, music_item_t music)
{
    if (head == NULL)
    {
        printf("head is NULL\n");
        return -1;
    }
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
    if (head == NULL)
    {
        printf("init_head fail\n");
        return NULL;
    }
    
    music_item_t music1 = {0,"ENEMY","S:/IOT/tao/picture/song1.png","Imagine Dragons","000XSGq02cLryO","000PrVH61RayLn",173};
    music_item_t music2 = {0,"浮夸","S:/IOT/tao/picture/song2.png", "陈奕迅","003J6fvc0bVJon","002ejEdb4KTwBw",283};
    music_item_t music3 = {0,"够钟","S:/IOT/tao/picture/song3.png","周柏豪","003rRgZY4NWnKn","000ifGrD2lq0w1",228};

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