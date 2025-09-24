// head.hpp
#ifndef HEAD_HPP
#define HEAD_HPP

#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <unistd.h> // for close()
#include <ctype.h>
#include <iostream>
#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <unistd.h> // for close()
#include <ctype.h>
#include <thread>
#include <cstring>
#include <atomic>
#include <unistd.h>
#include <ctype.h>
#include <signal.h>
#include <sys/wait.h>

int Socket(int domain, int type, int protocol){
    int sockfd=socket(domain,type,protocol);
    if(sockfd <0){
        perror("socket error");
        exit(-1);
    }
    return sockfd;
}

int Connect(int sockfd, const struct sockaddr *addr,socklen_t addrlen){
    int connect_result=connect(sockfd,addr,addrlen);
    if(connect_result < 0){
        perror("connect error");
        exit(-1);
    }
    return connect_result;
}

int Bind(int sockfd, const struct sockaddr *addr,socklen_t addrlen){
    int bind_result=bind(sockfd,addr,addrlen);
    if(bind_result < 0){
        perror("bind error");
        exit(-1);
    }
    return bind_result;
}

#endif



