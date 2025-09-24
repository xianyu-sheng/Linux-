// server.cpp
#include "head.hpp"
#include <sys/un.h>
#include <stddef.h>
#include <string.h>
#include <errno.h>

#define SERVER_ADDR "server.socket"

int main(){
    // 1、socket建立
    int sockfd = Socket(AF_UNIX, SOCK_STREAM, 0);
    
    // 绑定bind
    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SERVER_ADDR, sizeof(server_addr.sun_path) - 1);

    unlink(SERVER_ADDR);
    socklen_t ser_len = offsetof(struct sockaddr_un, sun_path) + strlen(server_addr.sun_path);
    
    Bind(sockfd, (struct sockaddr*)&server_addr, ser_len);
    
    // 设置监听上限
    listen(sockfd, 10);
    
    std::cout << "服务器启动，等待客户端连接..." << std::endl;
    
    while(1){
        // 阻塞监听
        struct sockaddr_un client_addr;
        memset(&client_addr, 0, sizeof(client_addr));
        socklen_t clie_len = sizeof(client_addr);
        
        int cfd = accept(sockfd, (struct sockaddr*)&client_addr, &clie_len);
        if (cfd < 0) {
            perror("accept error");
            continue;
        }
        
        std::cout << "客户端已连接" << std::endl;
        
        while(1){
            // 读数据
            char buf[1024];
            int r = read(cfd, buf, sizeof(buf)-1);
            if(r < 0){
                perror("read error");
                break;
            }
            else if(r == 0){
                std::cout << "客户端断开连接" << std::endl;
                break;
            }
            else{
                buf[r] = '\0'; // 确保字符串结束
                std::cout << "收到客户端消息: " << buf << std::endl;
                
                // 转换大小写
                for(int i=0; i<r; i++)
                    buf[i] = toupper(buf[i]);
                
                // 发送回客户端
                if (write(cfd, buf, r) < 0) {
                    perror("write error");
                    break;
                }
            }
        }
        close(cfd);
    }
    close(sockfd);
    unlink(SERVER_ADDR);
    return 0;
}
