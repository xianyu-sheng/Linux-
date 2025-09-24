#include <iostream>
#include <sys/socket.h>
#include <stdio.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string>
#include <unistd.h> // for close()
#include <ctype.h>
#include "function.hpp"
#include <thread>
#include <cstring>
#include <atomic>
#include <unistd.h>
#include <ctype.h>
#include <signal.h>
#include <sys/wait.h>


#define serv_port 6666

//回收子进程资源
void sigchld_handler(int) {
    while (waitpid(-1, nullptr, WNOHANG) > 0) {}
}

int main(){
	signal(SIGCHLD, sigchld_handler);   // 1. 注册回收器
	
	int lfd,cfd;
	pid_t pid;
	char buffer[1024];

	struct sockaddr_in serv,client_addr;
	memset(&serv,0,sizeof(serv));//将地址结构清零
	serv.sin_family=AF_INET;
	serv.sin_port=htons(serv_port);
	serv.sin_addr.s_addr=htonl(INADDR_ANY);

	socklen_t client_addr_len=sizeof(client_addr);

	//1.创建套接字
	lfd=Socket(AF_INET,SOCK_STREAM,0);
	//2.绑定设备
	Bind(lfd,(struct sockaddr*)&serv,sizeof(serv));
	//3.设置监听上限
	listen(lfd,128);
	//4.accept

	while(1){
		//接受子进程的请求
		cfd=accept(lfd,(struct sockaddr*)&client_addr,&client_addr_len);
		//创建子进程
		pid=fork();
		if(pid<0){
			perror("fork error");
			exit(-1);
		}
		else if(pid==0){
			//子进程  关闭lfd 退出循环 专门去处理数据
			close(lfd);
			break;
		}
		else{
			//父进程  关闭掉与这个客户端建立的vfd
			close(cfd);
			continue;
		}
	}
	//子进程退出循环之后 那么就进行数据的处理
	if(pid==0){
		while(1){
			int ret=read(cfd,buffer,1024);
			if(ret==0) break;
			//否则 进行处理
			for(int i=0;i<ret;i++)
				buffer[i]=toupper(buffer[i]);
			//打印到屏幕上
			write(1,buffer,ret);
			write(cfd,buffer,ret);
		}
		close(cfd);
	}

	return 0;
}