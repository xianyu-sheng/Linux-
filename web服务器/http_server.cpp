/*
    目标：适用一个基于 libevent库框架的http服务器
    1.只需要支持get请求
    2.能够支持持久化的连接  使用http1.1及以上的版本进行连接
    3.使用evhtttp连接
    4.支持持久化链接
 */
#include <event2/event.h>
#include <event2/listener.h>
#include <event2/bufferevent.h>
#include <event2/buffer.h>
#include <event2/http.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <strings.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>
#include <limits.h>
#include <errno.h>
#include <stdio.h>

#define MAX_PATH_LENGTH PATH_MAX
struct event_base* base; //事件循环
char server_root[PATH_MAX]; 

// 函数前向声明
void send_custom_error_page(struct evhttp_request *req, int error_code, const char* error_msg);

//添加一个用来处理文件夹请求的函数
// 修改 send_directory_listing 函数的参数类型
//添加一个用来处理文件夹请求的函数
// 修改 send_directory_listing 函数的参数类型
void send_directory_listing(struct evhttp_request *req, const char* dirpath, const char* uri) {
    DIR* dir = opendir(dirpath);
    //检查目录是否打开成功
    if(!dir) {
        fprintf(stderr,"[ERROR] opendir failed for '%s': %s (errno=%d)\n", dirpath, strerror(errno), errno);
        send_custom_error_page(req, HTTP_NOTFOUND, "Directory not found");
        return;
    }
    
    //创建一个响应缓冲区
    struct evbuffer* evb = evbuffer_new();
    if(!evb) {
        closedir(dir);
        send_custom_error_page(req, HTTP_NOTFOUND, "Directory not found");
        return;
    }
    
    //向里面添加HTML目录页面的代码
    evbuffer_add_printf(evb,
        "<!DOCTYPE html>"
        "<html>"
        "<head><title>Index of %s</title></head>"
        "<body>"
        "<h1>Index of %s</h1>"
        "<hr><ul>", uri, uri);
    
    //然后开始遍历目录
    struct dirent* entry;
    while((entry = readdir(dir)) != NULL) {
        //跳过当前目录和父目录
        if(strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        //判断当前条目 是不是一个子目录
        if(entry->d_type == DT_DIR) {
            //如果是就需要生成超链接 以让其也能够进行访问
            evbuffer_add_printf(evb, "<li><a href=\"%s%s/\">%s/</a></li>", 
                              strcmp(uri, "/") == 0 ? "/" : uri, entry->d_name, entry->d_name);
        } else {
            //代表不是一个子目录 而是一个文件
            evbuffer_add_printf(evb, "<li><a href=\"%s%s\">%s</a></li>", 
                              strcmp(uri, "/") == 0 ? "/" : uri, entry->d_name, entry->d_name);
        }  
    }
    
    //给目录页HTML代码添加尾部
    evbuffer_add_printf(evb, "</ul><hr><address>My HTTP Server</address></body></html>");
    closedir(dir);
    
    //设置Content-Type头部
    evhttp_add_header(evhttp_request_get_output_headers(req), "Content-Type", "text/html; charset=utf-8");
    
    //发送响应
    evhttp_send_reply(req, HTTP_OK, "OK", evb);
    
    //释放资源
    evbuffer_free(evb);
}
// 发送自定义错误页面
void send_custom_error_page(struct evhttp_request *req, int error_code, const char* error_msg) {
    struct evbuffer *evb = evbuffer_new();
    
    // 根据错误码生成不同的HTML页面
    switch(error_code) {
        case HTTP_NOTFOUND: // 404
            evbuffer_add_printf(evb, 
                "<!DOCTYPE html>"
                "<html>"
                "<head><title>404 Not Found</title></head>"
                "<body>"
                "<h1>404 Not Found</h1>"
                "<p>抱歉，您请求的页面 '%s' 不存在。</p>"
                "<hr>"
                "<address>My HTTP Server</address>"
                "</body>"
                "</html>", evhttp_request_get_uri(req));
            break;
            
        case HTTP_BADMETHOD: // 405
            evbuffer_add_printf(evb,
                "<!DOCTYPE html>"
                "<html>"
                "<head><title>405 Method Not Allowed</title></head>"
                "<body>"
                "<h1>405 Method Not Allowed</h1>"
                "<p>此服务器只支持GET请求。</p>"
                "<hr>"
                "<address>My HTTP Server</address>"
                "</body>"
                "</html>");
            break;
            
        case 403: // 403 Forbidden
            evbuffer_add_printf(evb,
                "<!DOCTYPE html>"
                "<html>"
                "<head><title>403 Forbidden</title></head>"
                "<body>"
                "<h1>403 Forbidden</h1>"
                "<p>您没有权限访问此资源。</p>"
                "<hr>"
                "<address>My HTTP Server</address>"
                "</body>"
                "</html>");
            break;
            
        default: // 默认错误页面
            evbuffer_add_printf(evb,
                "<!DOCTYPE html>"
                "<html>"
                "<head><title>%d %s</title></head>"
                "<body>"
                "<h1>%d %s</h1>"
                "<p>发生错误：%s</p>"
                "<hr>"
                "<address>My HTTP Server</address>"
                "</body>"
                "</html>", error_code, error_msg, error_code, error_msg, error_msg);
            break;
    }
    
    // 设置Content-Type
    evhttp_add_header(evhttp_request_get_output_headers(req), 
                      "Content-Type", "text/html; charset=utf-8");
    // 发送错误响应
    evhttp_send_reply(req, error_code, error_msg, evb);
    
    // 清理资源
    evbuffer_free(evb);
}
// 发送文件内容
// 发送文件内容
void send_file_content(struct evhttp_request *req, const char* filepath) {
    struct stat sbuf;
    int st = stat(filepath, &sbuf);
    if (st == -1) {
        //现在服务器端打印错误信息，方便调试  然后将错误信息发送到客户端
        fprintf(stderr, "[ERROR] stat failed for '%s': %s (errno=%d)\n", filepath, strerror(errno), errno);
        send_custom_error_page(req, HTTP_NOTFOUND, "File not found");
        return;
    }
    //检查是否为文件夹
    // 在 send_file_content 函数中修改调用
    if(S_ISDIR(sbuf.st_mode)){  // 这里应该是 sbuf 而不是 stbuf
        //如果是文件夹则调用文件夹处理函数
        const char* uri = evhttp_request_get_uri(req);
        size_t uri_len = strlen(uri);
        if (uri_len > 0 && uri[uri_len - 1] != '/') {
            // 重定向到带斜杠的URI
            char *new_uri;
            if (asprintf(&new_uri, "%s/", uri) < 0) {
                send_custom_error_page(req, HTTP_SERVUNAVAIL, "Internal error");
                return;
            }
            
            evhttp_add_header(evhttp_request_get_output_headers(req), 
                            "Location", new_uri);
            evhttp_send_reply(req, HTTP_MOVETEMP, "Moved", NULL);
            free(new_uri);
            return;
        }
        
        // 显示目录内容
        send_directory_listing(req, filepath, uri);  // 参数类型已修正
        return;
    }
    if (!S_ISREG(sbuf.st_mode)) {
        fprintf(stderr, "[ERROR] not a regular file: %s\n", filepath);
        send_custom_error_page(req, HTTP_NOTFOUND, "File not found");
        return;
    }
    int fd = open(filepath, O_RDONLY);
    if (fd == -1) {
        fprintf(stderr, "[ERROR] Cannot open file '%s': %s (errno=%d)\n", filepath, strerror(errno), errno);
        send_custom_error_page(req, HTTP_NOTFOUND, "Cannot open file");
        return;
    }
    
    // 创建响应缓冲区
    struct evbuffer *evb = evbuffer_new();
    if (!evb) {
        close(fd);
       send_custom_error_page(req, HTTP_SERVUNAVAIL, "Internal error");
        return;
    }
    
    // 将文件内容添加到缓冲区
    if (evbuffer_add_file(evb, fd, 0, sbuf.st_size) == -1) {
        evbuffer_free(evb);
        close(fd);
        send_custom_error_page(req, HTTP_SERVUNAVAIL, "Cannot read file");
        return;
    }
    
    // 设置Content-Type头部
    const char* content_type = "application/octet-stream";
    if (strstr(filepath, ".html")) {
        content_type = "text/html";
    } else if (strstr(filepath, ".css")) {
        content_type = "text/css";
    } else if (strstr(filepath, ".js")) {
        content_type = "application/javascript";
    } else if (strstr(filepath, ".jpg") || strstr(filepath, ".jpeg")) {
        content_type = "image/jpeg";
    } else if (strstr(filepath, ".png")) {
        content_type = "image/png";
    } else if (strstr(filepath, ".txt")) {
        content_type = "text/plain";
    }
    
    evhttp_add_header(evhttp_request_get_output_headers(req), "Content-Type", content_type);
    
    // 发送响应
    evhttp_send_reply(req, HTTP_OK, "OK", evb);
    
    // 清理资源
    evbuffer_free(evb);
    close(fd);  // 添加关闭文件描述符
}
// 检查路径安全性
int is_safe_path(const char* path) {
    // 禁止访问隐藏文件
    //strstr函数用于检查字符串中是否包含指定的子字符串
    if (strstr(path, "/.") != NULL) {
        return 0;
    }
    
    // 检查路径遍历攻击
    if (strstr(path, "..") != NULL) {
        return 0;
    }
    
    return 1;
}

// HTTP请求处理回调函数
void http_request_handler(struct evhttp_request *req, void *arg) {
    // 只处理GET请求
    if (evhttp_request_get_command(req) != EVHTTP_REQ_GET) {
        send_custom_error_page(req, HTTP_BADMETHOD, "Method not allowed");
        return;
    }
    
    // 获取请求路径
    const char* uri = evhttp_request_get_uri(req);
    printf("Request URI: %s\n", uri);
    
    // 处理根路径请求
    if (strcmp(uri, "/") == 0) {
        char default_path[MAX_PATH_LENGTH];
        int path_len = snprintf(default_path, sizeof(default_path), "%s/index.html", server_root);
        if (path_len < 0 || path_len >= sizeof(default_path)) {
            send_custom_error_page(req, HTTP_BADREQUEST, "Path too long");
            return;
        }
        struct stat sbuf;
        int st = stat(default_path, &sbuf);
        if (st == -1) {
            fprintf(stderr, "[ERROR] stat failed for index.html '%s': %s (errno=%d)\n", default_path, strerror(errno), errno);
            send_custom_error_page(req, HTTP_NOTFOUND, "index.html not found");
            return;
        }
        if (!S_ISREG(sbuf.st_mode)) {
            fprintf(stderr, "[ERROR] index.html is not a regular file: %s\n", default_path);
            send_custom_error_page(req, HTTP_NOTFOUND, "index.html not found");
            return;
        }
        printf("Request server_root: %s\n", server_root);
        send_file_content(req, default_path);
        return;
    }
    
    // 检查路径安全性
    if (!is_safe_path(uri)) {
        send_custom_error_page(req, 403, "Access forbidden");
        return;
    }
        
    // 构建完整文件路径
    char full_path[MAX_PATH_LENGTH];
    const char* path = uri;

    // 处理路径开头的斜杠
    if (uri[0] == '/') {
        path = uri + 1; // 跳过第一个字符
    } else {
        path = uri;
    }

    // 拼接路径
    int path_len = snprintf(full_path, sizeof(full_path), "%s/%s", server_root, path);
    if (path_len < 0 || path_len >= sizeof(full_path)) {
        send_custom_error_page(req, HTTP_BADREQUEST, "URI too long");
        return;
    }
    
    printf("Full path: %s\n", full_path);
    
    // 发送文件内容
    send_file_content(req, full_path);
}
//传入两个参数  一个是端口号 一个是项目路径
int  main(int argc, char* argv[]){
    if(argc != 3) {
        fprintf(stderr, "Usage: %s <port> <absolute_path_to_server_root>\n", argv[0]);
        fprintf(stderr, "Example: %s 9999 /home/zj/学习测试/Linux网络编程/web服务器\n", argv[0]);
        return -1;
    }
    char cwd[PATH_MAX];
    if (getcwd(cwd, sizeof(cwd)) != NULL) {
        printf("Current working directory: %s\n", cwd);
    } else {
        perror("getcwd error");
    }
    //创建事件循环
    base=event_base_new();
    if(base==NULL){
        perror("event_base_new");
        return -1;
    }
    // 保存并解析根目录为绝对路径，避免相对路径导致重复前缀
    if (realpath(argv[2], server_root) == NULL) {
        fprintf(stderr, "[ERROR] invalid server_root '%s': ", argv[2]);
        perror(NULL);
        return -1;
    }
    printf("Resolved server_root: %s\n", server_root);
    //创建evhttp服务器
    struct evhttp* http_server=evhttp_new(base);
    if(!http_server){
        perror("evhttp_new");
        return -1;
    }
    //绑定端口号
    int port=atoi(argv[1]);
    if(evhttp_bind_socket(http_server,"0.0.0.0",port)!=0){
        perror("evhttp_bind_socket");
        return -1;
    }
    //下一步  设置回调函数
    evhttp_set_gencb(http_server,http_request_handler,NULL);
    printf("Server started on port %d, serving directory: %s\n", port, server_root);
    //循环监听
    event_base_dispatch(base);
    //释放资源
    evhttp_free(http_server);
    event_base_free(base);
    
    return 0;
}