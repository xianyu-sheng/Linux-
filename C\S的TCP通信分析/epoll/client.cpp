 #include<iostream>
#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <unistd.h> // for close()
#include "head.hpp"

int main(int argc,char* argv[]){
    /*
        书写一个模拟客户端的程序，有以下功能：
        1. 连接服务器
        2. 向服务器发送数据
        3. 接收服务器返回的数据
接收服务器返回的数据        4. 断开连接
    */ 
    //创建一个套接字
    int sockfd=Socket(AF_INET,SOCK_STREAM,0);
    //建立连接之前应该先要设置服务器的套接字的地址结构
    struct  sockaddr_in server_addr;
    server_addr.sin_family=AF_INET; //设置地址族
    server_addr.sin_port=htons(7777); //设置端口号
    inet_pton(AF_INET,argv[1],&server_addr.sin_addr);

    //然后建立连接
    int connect_result=Connect(sockfd,(struct sockaddr*)&server_addr,sizeof(server_addr));

    while(1){
        //链接成功后，向服务器发送数据
        char message[1024];
        std::cout<<"please input message:";
        std::cin.getline(message, sizeof(message));

        write(sockfd,message,strlen(message));
        //使用一个缓冲区来接受服务器返回的数据
        char buffer[1024];
        int r=read(sockfd,buffer,1024);
        if(r<0){
            perror("read error");
            return -1;
        }
        //输出服务器返回的数据 并显示到屏幕
        write(1,buffer,r);
        printf("\n");
    }
    //关闭套接字
    close(sockfd);
    return 0;
}
