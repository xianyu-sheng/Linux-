#include <iostream>
#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <unistd.h> // for close()
#include <ctype.h>
#include "head.h"
#include <thread>
#include <atomic>


void  handle_client(int sockfd){
    char buf[1024];
    while (true) {
        ssize_t n = read(sockfd, buf, sizeof(buf));
        if (n <= 0) break;               // 客户端断开或出错
        for (ssize_t i = 0; i < n; ++i) buf[i] = toupper(buf[i]);

        write(1,buf,n);
        write(sockfd, buf, n);
    }
    close(sockfd);
}
int main(){
    //创建一个socket
    int sockfd=Socket(AF_INET, SOCK_STREAM, 0);

    //绑定ip地址与端口
    struct sockaddr_in server_addr,client_addr;
    socklen_t client_addr_len;
    server_addr.sin_family = AF_INET; //设置地址族
    server_addr.sin_port = htons(8080); //设置端口号  htons将本字节序转换为网络字节序 并且是短整形的
    server_addr.sin_addr.s_addr=htonl(INADDR_ANY); //设置IP地址为任意地址 系统自动分配

    //绑定套接字
    Bind(sockfd,(struct sockaddr*)&server_addr,sizeof(server_addr));
    //设置监听上线
    listen(sockfd,5);
    while(1){
        //accept函数会阻塞等待客户端的连接 其接受到的参数包括客户端的地址结构
        client_addr_len=sizeof(client_addr);
        int new_sockfd=accept(sockfd,(struct sockaddr*)&client_addr,&client_addr_len);
        char client_ip[1024];
        printf("client_ip:%s   client_port:%d\n",
               inet_ntop(AF_INET,&client_addr.sin_addr,client_ip,sizeof(client_ip)),
               ntohs(client_addr.sin_port));
        //如果accept函数返回的套接字小于0 则表示出错
        if(new_sockfd < 0){
            perror("accept error");
            return -1;
        }
        std::thread(handle_client, new_sockfd).detach();
    }
    return 0;
}