// client.cpp
#include "head.hpp"
#include <sys/un.h>
#include <stddef.h>
#include <string.h>
#include <iostream>

#define SERVER_ADDR "server.socket"

int main(){
    // 创建一个socket
    int client_fd = Socket(AF_UNIX, SOCK_STREAM, 0);
    
    // 创建服务器地址结构
    struct sockaddr_un server_addr;
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sun_family = AF_UNIX;
    strncpy(server_addr.sun_path, SERVER_ADDR, sizeof(server_addr.sun_path) - 1);
    
    socklen_t ser_len = offsetof(struct sockaddr_un, sun_path) + strlen(SERVER_ADDR);
    
    // 建立连接
    Connect(client_fd, (struct sockaddr*)&server_addr, ser_len);
    
    std::cout << "已连接到服务器" << std::endl;
    
    // 然后开始不断的发数据
    while(1){
        // 发数据
        char buf[1024];
        std::cout << "请输入消息 (输入'quit'退出): ";
        std::cin.getline(buf, sizeof(buf));
        
        // 检查退出条件
        if (strcmp(buf, "quit") == 0) {
            break;
        }
        
        // 发送数据到服务器
        if (write(client_fd, buf, strlen(buf)) < 0) {
            perror("write error");
            break;
        }
        
        // 读取服务器响应
        int r = read(client_fd, buf, sizeof(buf)-1);
        if (r < 0) {
            perror("read error");
            break;
        } else if (r == 0) {
            std::cout << "服务器关闭连接" << std::endl;
            break;
        } else {
            buf[r] = '\0'; // 确保字符串结束
            std::cout << "服务器回应: " << buf << std::endl;
        }
        write(1,buf,r);
    }
    
    close(client_fd);
    std::cout << "客户端已退出" << std::endl;
    return 0;
}
