#ifndef NET_H
#define NET_H

#include <stddef.h>

// ================================
// 网络工具函数
// ================================

/**
 * @brief HTTP GET 请求（支持域名解析）
 * 
 * @param url       完整的 URL（如 "http://example.com/api"）
 * @param response  输出参数：返回的响应数据（需要调用者 free）
 * @param content_len 输出参数：响应数据长度
 * @return          0 = 成功，-1 = 失败
 */
int http_get(const char *url, char **response, int *content_len);

/**
 * @brief HTTP GET 请求（简化版本，直接指定 host/port/path）
 * 
 * @param host      服务器主机名或 IP
 * @param port      端口号
 * @param path      请求路径
 * @return          返回响应体字符串（需要调用者 free），失败返回 NULL
 */
char* http_get_simple(const char *host, int port, const char *path);

/**
 * @brief URL 编码（UTF-8 中文支持）
 * 
 * @param dest      输出缓冲区（需足够大）
 * @param src       要编码的源字符串
 */
void url_encode(char *dest, const char *src);

#endif // NET_H