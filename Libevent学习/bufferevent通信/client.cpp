#include <event2/event.h>
#include <event2/listener.h>
#include <event2/bufferevent.h>
#include <event2/buffer.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>

struct event_base* base;

// 客户端连接的读回调
void read_cb(struct bufferevent *bev, void *arg){
    char buf[1024];
    int r = bufferevent_read(bev, buf, sizeof(buf));
    if (r > 0) {
        buf[r] = '\0';
        printf("Received from server: %s\n", buf);
    }
}

// 客户端连接的事件回调（错误、关闭等）
void event_cb(struct bufferevent *bev, short events, void *arg){
    if (events & BEV_EVENT_ERROR) {
        printf("Error on bev\n");
    }
    if (events & BEV_EVENT_EOF) {
        printf("Client disconnected.\n");
    }
    if (events & BEV_EVENT_CONNECTED) {
        printf("Client connected successfully (for outbound connections).\n");
    }

    // 清理资源：bufferevent_free 会自动关闭底层 socket（因 BEV_OPT_CLOSE_ON_FREE）
    if (events & (BEV_EVENT_ERROR | BEV_EVENT_EOF)) {
        bufferevent_free(bev);
    }
}



int main(int argc, char* argv[]){
    if (argc != 2) {
        fprintf(stderr, "Usage: %s <server_ip>\n", argv[0]);
        exit(1);
    }

    // 创建 event_base
    struct event_base* base = event_base_new();
    if (!base) {
        perror("event_base_new error");
        exit(-1);
    }

    // 创建 socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd < 0) {
        perror("socket error");
        exit(-1);
    }

    struct sockaddr_in servaddr;
    memset(&servaddr, 0, sizeof(servaddr));
    servaddr.sin_family = AF_INET;
    servaddr.sin_port = htons(8888);
    servaddr.sin_addr.s_addr = inet_addr(argv[1]);

    // 然后创建一个 Bufferevent
    struct bufferevent* bev = bufferevent_socket_new(base, sockfd, BEV_OPT_CLOSE_ON_FREE);
    if (!bev) {
        perror("bufferevent_socket_new error");
        close(sockfd);
        exit(-1);
    }

    // 设置回调函数
    bufferevent_setcb(bev, read_cb, NULL, event_cb, NULL);
    bufferevent_enable(bev, EV_READ);

    // 链接服务器
    if (bufferevent_socket_connect(bev, (struct sockaddr*)&servaddr, sizeof(servaddr)) < 0) {
        perror("bufferevent_socket_connect error");
        bufferevent_free(bev);
        exit(-1);
    }

    // 如果我想要客户端能够读取键盘输入然后并且将其传入到服务器
    // 我就需要创建一个新的事件用来监听标准输入
    auto stdin_read_cb = [](evutil_socket_t fd, short events, void* arg) {
        char buf[1024];
        int r = read(fd, buf, sizeof(buf)-1);
        if (r <= 0) {
            perror("read error");
            return;
        }
        buf[r] = '\0';
        struct bufferevent* bev = (struct bufferevent*)arg;
        bufferevent_write(bev, buf, strlen(buf));
    };
    struct event* ev = event_new(base, fileno(stdin), EV_READ | EV_PERSIST, stdin_read_cb, bev);
    if (!ev) {
        perror("event_new error");
        bufferevent_free(bev);
        exit(-1);
    }
    // 添加事件
    event_add(ev, NULL);

    // 启动事件循环
    event_base_dispatch(base);

    event_free(ev);
    bufferevent_free(bev);
    event_base_free(base);

    return 0;
}