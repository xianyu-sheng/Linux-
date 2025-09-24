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
void  read_cb(struct bufferevent* bev,void* arg){
    //读取读缓冲区的数据
    char buf[1024];
    int r=bufferevent_read(bev,buf,sizeof(buf));
    if(r>0){
        //那么就输出到屏幕
        buf[r]='\0';
        write(1,buf,r+1);
    }
}
void event_cb(struct bufferevent* bev,short events,void* arg){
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
void  std_in_cb(evutil_socket_t fd, short events, void* arg){
    char buf[1024];
    int r=read(fd,buf,sizeof(buf));
    //然后将其写入到buffereevent的缓存区中
    struct  bufferevent* bev=(struct bufferevent*)arg;
    bufferevent_write(bev,buf,r);
}
int main(int argc,char* argv[]){
    //第一步  创建 基座
    base=event_base_new();
    //因为创建bufferevent需要传入fd  所以需要创建socket
    int sockfd=socket(AF_INET,SOCK_STREAM,0);
    //初始化  sockaddr_in  地址结构    因为需要在链接时候用
    struct sockaddr_in servaddr;
    memset(&servaddr,0,sizeof(servaddr));
    servaddr.sin_family=AF_INET;
    servaddr.sin_port=htons(8888); //端口号
    servaddr.sin_addr.s_addr=inet_addr(argv[1]);

    struct bufferevent* bev=bufferevent_socket_new(base,sockfd,BEV_OPT_CLOSE_ON_FREE);
    //设置回调函数
    bufferevent_setcb(bev,read_cb,NULL,event_cb,NULL);
    //启用读事件
    bufferevent_enable(bev,EV_READ | EV_PERSIST);
    //链接服务器
    bufferevent_socket_connect(bev,(struct sockaddr*)&servaddr,sizeof(servaddr));
    //还需要一个事件来监听键盘的输入
    struct event* ev=event_new(base,fileno(stdin),EV_READ|EV_PERSIST,std_in_cb,bev);
    event_add(ev,NULL);
    event_base_dispatch(base);
    event_base_free(base);
    bufferevent_free(bev);
    
    return 0;
}