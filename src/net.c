/**
 * @file net.c
 * @brief 网络通信模块
 * 
 * 提供URL编码和HTTP GET请求功能，支持域名解析和超时设置，
 * 包含完整版本和简化版本两种HTTP请求接口。
 */
#include "../include/net.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <unistd.h>
#include <errno.h>

#define HTTP_TIMEOUT 5  // HTTP超时时间（秒）

/**
 * @brief URL编码函数（UTF-8中文支持）
 * 
 * 将URL中的特殊字符（如中文、空格等）编码为%XX格式，
 * 字母数字和部分特殊字符（_-.）保持不变。
 * 
 * @param dest 输出缓冲区
 * @param src 输入字符串
 */
void url_encode(char *dest, const char *src) {
    while (*src) {
        unsigned char c = (unsigned char)*src;

        // 字母数字和安全字符直接保留
        if ((c >= '0' && c <= '9') ||
            (c >= 'a' && c <= 'z') ||
            (c >= 'A' && c <= 'Z') ||
            c == '_' || c == '-' || c == '.') {
            *dest++ = c;
        }
        // 中文/特殊字符编码成 %XX 格式
        else {
            sprintf(dest, "%%%02X", c);
            dest += 3;
        }
        src++;
    }
    *dest = '\0';  // 添加字符串结束符
}

/**
 * @brief HTTP GET请求（完整版本，支持域名解析）
 * 
 * 解析完整URL，建立TCP连接，发送HTTP GET请求，接收响应。
 * 响应包含完整的HTTP headers和body，需要调用方自行处理。
 * 
 * @param url 完整的HTTP URL
 * @param response 输出参数，存储响应数据（需要调用方free）
 * @param content_len 输出参数，响应数据长度
 * @return 成功返回0，失败返回-1
 */
int http_get(const char *url, char **response, int *content_len) {
    // 参数校验
    if (!url || !response || !content_len) {
        printf("[NET] 参数错误\n");
        return -1;
    }

    char host[256] = {0};   // 主机名
    char path[512] = {0};   // 请求路径
    int port = 80;          // 默认HTTP端口

    // 解析URL
    const char *p = url;
    if (strncmp(p, "http://", 7) == 0) {
        p += 7;  // 跳过 "http://"
    }

    // 分离主机名和路径
    const char *path_start = strchr(p, '/');
    if (path_start) {
        int host_len = path_start - p;
        strncpy(host, p, host_len);
        host[host_len] = '\0';
        strcpy(path, path_start);
    } else {
        strcpy(host, p);
        strcpy(path, "/");
    }

    // 检查是否指定了端口（格式：host:port）
    char *port_colon = strchr(host, ':');
    if (port_colon) {
        *port_colon = '\0';
        port = atoi(port_colon + 1);
    }

    // 创建socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("[NET] socket create failed: %s\n", strerror(errno));
        return -1;
    }

    // 设置超时时间
    struct timeval timeout = {HTTP_TIMEOUT, 0};
    setsockopt(sockfd, SOL_SOCKET, SO_RCVTIMEO, &timeout, sizeof(timeout));
    setsockopt(sockfd, SOL_SOCKET, SO_SNDTIMEO, &timeout, sizeof(timeout));

    // 准备服务器地址结构
    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // DNS解析或直接使用IP地址
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) > 0) {
        // 已经是IP地址，直接使用
    } else {
        // 是域名，需要DNS解析
        struct hostent *host_info = gethostbyname(host);
        if (!host_info) {
            printf("[NET] DNS resolve failed: %s\n", host);
            close(sockfd);
            return -1;
        }
        memcpy(&server_addr.sin_addr, host_info->h_addr, host_info->h_length);
    }

    // 连接服务器
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("[NET] connect failed: %s\n", strerror(errno));
        close(sockfd);
        return -1;
    }

    // 构建HTTP请求
    char request[1024];
    snprintf(request, sizeof(request),
             "GET %s HTTP/1.1\r\n"
             "Host: %s:%d\r\n"
             "User-Agent: LVGL-Car-Display/1.0\r\n"
             "Connection: close\r\n\r\n",
             path, host, port);

    // 发送请求
    if (send(sockfd, request, strlen(request), 0) < 0) {
        printf("[NET] send failed: %s\n", strerror(errno));
        close(sockfd);
        return -1;
    }

    // 接收响应（动态内存分配）
    *response = (char*)malloc(1);
    **response = '\0';
    *content_len = 0;

    char buffer[4096];
    int bytes_received;
    while ((bytes_received = recv(sockfd, buffer, sizeof(buffer), 0)) > 0) {
        // 扩展缓冲区
        char *new_response = (char*)realloc(*response, *content_len + bytes_received + 1);
        if (!new_response) {
            printf("[NET] memory allocation failed\n");
            close(sockfd);
            free(*response);
            *response = NULL;
            return -1;
        }
        *response = new_response;
        memcpy(*response + *content_len, buffer, bytes_received);
        *content_len += bytes_received;
        (*response)[*content_len] = '\0';
    }

    close(sockfd);

    // 检查响应是否为空
    if (*content_len == 0) {
        free(*response);
        *response = NULL;
        printf("[NET] empty response\n");
        return -1;
    }

    printf("[NET] HTTP GET success: %d bytes\n", *content_len);
    return 0;
}

/**
 * @brief HTTP GET请求（简化版本）
 * 
 * 直接传入主机名、端口和路径，发送HTTP GET请求，
 * 自动跳过headers，只返回响应体内容。
 * 
 * @param host 主机名或IP地址
 * @param port 端口号
 * @param path 请求路径
 * @return 成功返回响应体字符串（需要调用方free），失败返回NULL
 */
char* http_get_simple(const char *host, int port, const char *path) {
    // 参数校验
    if (!host || !path) {
        printf("[NET] 参数错误\n");
        return NULL;
    }

    // 创建socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        printf("[NET] socket create failed: %s\n", strerror(errno));
        return NULL;
    }

    // 准备服务器地址结构
    struct sockaddr_in server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);

    // 处理IP地址或域名
    if (inet_pton(AF_INET, host, &server_addr.sin_addr) <= 0) {
        // 尝试DNS解析
        struct hostent *host_info = gethostbyname(host);
        if (!host_info) {
            printf("[NET] invalid address: %s\n", host);
            close(sockfd);
            return NULL;
        }
        memcpy(&server_addr.sin_addr, host_info->h_addr, host_info->h_length);
    }

    // 连接服务器
    if (connect(sockfd, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        printf("[NET] connect failed: %s\n", strerror(errno));
        close(sockfd);
        return NULL;
    }

    // 构建HTTP请求
    char request[512];
    snprintf(request, sizeof(request), 
             "GET %s HTTP/1.1\r\nHost: %s:%d\r\nConnection: close\r\n\r\n", 
             path, host, port);

    // 发送请求
    if (send(sockfd, request, strlen(request), 0) < 0) {
        printf("[NET] send failed: %s\n", strerror(errno));
        close(sockfd);
        return NULL;
    }

    // 接收响应
    char buffer[4096] = {0};
    int total_len = 0;
    int len;

    while ((len = recv(sockfd, buffer + total_len, sizeof(buffer) - total_len - 1, 0)) > 0) {
        total_len += len;
        if (total_len >= sizeof(buffer) - 1) break;
    }

    close(sockfd);

    // 检查响应是否为空
    if (total_len == 0) return NULL;

    // 查找HTTP响应体的起始位置（跳过headers）
    char *body = strstr(buffer, "\r\n\r\n");
    if (body) {
        body += 4;  // 跳过 "\r\n\r\n"
        return strdup(body);
    }

    // 如果找不到分隔符，返回整个响应
    return strdup(buffer);
}