/*
	目标：实现一个使用select的多路转接服务器，以替代多线程、多进程服务器
*/
#include "head.hpp"
#include <sys/select.h>

int main(){
	//先创建socket
	int lfd,cfd,maxfd;
	char buf[1024];
	//建立地址结构体
	struct sockaddr_in ser_addr,clie_addr;
	ser_addr.sin_family=AF_INET;
	socklen_t client_len;
	ser_addr.sin_port=htons(9999);
	ser_addr.sin_addr.s_addr=htonl(INADDR_ANY);
	lfd=Socket(AF_INET,SOCK_STREAM,0);
	//绑定套接字
	Bind(lfd,(struct sockaddr*)&ser_addr,sizeof(ser_addr));
	//设置监听上限
	listen(lfd,10);

	//下一步为select做准备  为什么有allfd  用来存储完整的文件描述符 试想我们如果再一次select中，没有新的连接请求，只有客户端的写，
	//那么我们返回的rfd就没有lfd了，那么下次我们想要监听lfd，就找不到它了 我们必须先给select传入我们需要监听的文件描述符，然后select再
	//进一步的为我们筛选 此时活跃的文件描述符  通俗的一点理解就是 rfd只是一次select的消耗品 而allfd则存放着我们一共有哪些文件描述符需要
	//监听    点击链接查看和 Kimi 的对话 https://www.kimi.com/share/d2nd7u8lrq4vh2gend00
	fd_set rfd,allfd;
	FD_ZERO(&allfd);
	FD_SET(lfd,&allfd);
	maxfd=lfd;
	while(1){
		rfd=allfd;
		//使用select去监听,返回值ret代表是否监听到了 有读的请求  如果没有读请求，那么返回的rfd为空，如果有则返回的rfd里面应该还有
		//lfd   然后
		int ret=select(maxfd+1,&rfd,NULL,NULL,NULL);
		//检查结果值
		if(ret<=0){
			perror("select error");
		}
		//大于0 说明有读的连接 但是我们需要先检查lfd是否在rfd中，目的是看看有没有新的请求连接
		if(FD_ISSET(lfd, &rfd)){
			client_len=sizeof(clie_addr);
			//不阻塞accept
			cfd=accept(lfd,(struct sockaddr*)& clie_addr,&client_len);
			//然后将cfd添加到allfd
			FD_SET(cfd,&allfd);
			if(maxfd<cfd){
				maxfd=cfd;
			}
			if(--ret==0){
				continue;
				//还是只有lfd
			}
		}
		//然后开始来处理这些cfd请求
		for(int i=lfd+1;i<=maxfd;i++){
			//先检查是否是在rfd中
			if(FD_ISSET(i,&rfd)){
				--ret;
				int n=read(i,buf,sizeof(buf));
				if(n==0){
					close(i);
					FD_CLR(i,&allfd);
				}
				for(int j=0;j<n;j++)
					buf[j]=toupper(buf[j]);
				write(i,buf,n);
				write(1,buf,n);
			}
		}

	}
	return 0;
}