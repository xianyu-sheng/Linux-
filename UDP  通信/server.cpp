/*
	目标：实现一个基于UDP通信的服务器
*/
#include "head.hpp"

int main(){
	//先创建socket
	int lfd;
	char buf[1024];
	//建立地址结构体
	struct sockaddr_in ser_addr,clie_addr;
	ser_addr.sin_family=AF_INET;
	socklen_t client_len=sizeof(clie_addr);
	ser_addr.sin_port=htons(3333);
	ser_addr.sin_addr.s_addr=htonl(INADDR_ANY);
	lfd=Socket(AF_INET,SOCK_DGRAM,0);
	//绑定套接字
	int opt = 1;
	setsockopt(lfd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	Bind(lfd,(struct sockaddr*)&ser_addr,sizeof(ser_addr));

	//在UDP通信中不需要设置监听上限，因为我们这里并不使用堵塞监听 同时我们只使用recvfrom   sendto来完成收发数据
	while(1){
		//接收数据
		ssize_t n=recvfrom(lfd, buf, 1024,0,(struct sockaddr*)&clie_addr,&client_len);
		//取到数据之后就开始操作
		if(n<0){
			perror("recvfrom error");
		}
		else if(n==0){
			//继续下一轮搜寻就行  UDP通信并没有建立连接也不用关闭cfd
			continue;
		}
		else{
			printf("server received %zd bytes from %s:%d\n",
       				n, inet_ntoa(clie_addr.sin_addr), ntohs(clie_addr.sin_port));
			fflush(stdout);
			//将其转大写
			for(int i=0;i<n;i++)
				buf[i]=toupper(buf[i]);
			write(1,buf,n);
			ssize_t send=sendto(lfd,buf,n,0,(struct sockaddr*)&clie_addr,client_len);
		}

	}
	close(lfd);
	return 0;
}