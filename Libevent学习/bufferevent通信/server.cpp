/*
  编写目标：实现一个基于libevent中的bufferevent通信的服务端结构
*/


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

// 全局事件循环
struct event_base *base;

// 客户端连接的读回调
void read_cb(struct bufferevent *bev, void *arg){
  char buf[1024];
  int r=bufferevent_read(bev,buf,sizeof(buf));
  for(int i=0;i<r;i++)
      buf[i]=toupper(buf[i]);
  buf[r]='\0';
  bufferevent_write(bev,buf,strlen(buf));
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
        // 注意：这个事件在服务器 accept 的连接中通常不会触发
    }

    // 清理资源：bufferevent_free 会自动关闭底层 socket（因 BEV_OPT_CLOSE_ON_FREE）
    if (events & (BEV_EVENT_ERROR | BEV_EVENT_EOF)) {
        bufferevent_free(bev);
    }
}

// 监听回调函数（新连接到来时触发）
void listener_cb(struct evconnlistener *listener, evutil_socket_t fd,
                 struct sockaddr *addr, int socklen, void *ptr){

  //为新链接创建bufferevent      每一个连接应该都对一个唯一的bufferevent用来通信
  struct bufferevent* bev=bufferevent_socket_new(
        base,           // event_base
        fd,             // 客户端 socket fd
        BEV_OPT_CLOSE_ON_FREE  // 自动关闭 fd 并释放 bev
    );
  if (!bev) {
        fprintf(stderr, "Error creating bufferevent for client %d\n", fd);
        close(fd);
        return;
    }

    //给bufferevent设置回调
    bufferevent_setcb(
        bev,read_cb,NULL,event_cb,NULL
      );
    //启用读事件
    bufferevent_enable(bev,EV_READ);
}


int main(){
  //创建底座  base
  base=event_base_new();
  if(!base){
    perror("event_base_new error");
    exit(-1);
  }

  //设置监听地址 并 创建监听事件
  struct sockaddr_in serv;
  memset(&serv, 0, sizeof(serv));//将属于ser的地址空间全部置为0
  serv.sin_family=AF_INET;
  serv.sin_port=htons(8888);
  serv.sin_addr.s_addr=htonl(INADDR_ANY);


  //监听事件 类似于 accept
  struct evconnlistener* listener=evconnlistener_new_bind(base,listener_cb,NULL,LEV_OPT_CLOSE_ON_FREE|
    LEV_OPT_REUSEABLE,-1,(struct sockaddr*)&serv,sizeof(serv));
  if (!listener) {
    fprintf(stderr, "Could not create listener!\n");
    exit(1);
  }
  //定义监听回调函数  处理新链接
  //启动事件循环
  event_base_dispatch(base);
  evconnlistener_free(listener);
  event_base_free(base);


  return 0;
}