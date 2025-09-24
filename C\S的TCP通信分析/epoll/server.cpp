/*
	目标：实现一个使用epoll的多路转接服务器，以替代多线程、多进程服务器
*/
#include "head.hpp"
#include <sys/epoll.h>

int main(){
	//先创建socket
	int lfd,cfd,maxfd;
	char buf[1024];
	//建立地址结构体
	struct sockaddr_in ser_addr,clie_addr;
	socklen_t client_len=sizeof(clie_addr);

	ser_addr.sin_family=AF_INET;
	ser_addr.sin_port=htons(7777);
	ser_addr.sin_addr.s_addr=htonl(INADDR_ANY);
	lfd=Socket(AF_INET,SOCK_STREAM,0);
	int on = 1;
	setsockopt(lfd, SOL_SOCKET, SO_REUSEPORT, &on, sizeof(on));
	//绑定套接字
	Bind(lfd,(struct sockaddr*)&ser_addr,sizeof(ser_addr));
	//设置监听上限
	listen(lfd,10);

	/*
		接下来使用epoll来实现多路IO转接服务器，epoll的多路IO转接实现需要依赖于三个函数，epoll_create：创建红黑树，方便挂节点
		epoll_ctl:往书上添加节点
		epoll_wait:监听请求
	*/

	//第一步：创建epoll红黑树
	int epfd=epoll_create(1024);
	//第二步，先将lfd挂到树上
	struct epoll_event temp,ev[1024];
	temp.events=EPOLLIN;
	temp.data.fd=lfd;
	ev[0]=temp;
	epoll_ctl(epfd,EPOLL_CTL_ADD,lfd,&temp);
	//第三步，阻塞监听  并且处理请求
	while(1){
		int nready=epoll_wait(epfd,ev,1024,-1);
		if(nready<=0){
			perror("epoll_wait error");
			return -1;
		}
		//否则 就开始遍历嘛
		for(int i=0;i<nready;i++){
			if(!(ev[i].events&EPOLLIN))
				continue;
			if(ev[i].data.fd==lfd){
				//说明此时有连接请求
				cfd=accept(lfd,(struct sockaddr*)&clie_addr,&client_len);
				//然后将其挂在树上
				temp.events=EPOLLIN;
				temp.data.fd=cfd;
				epoll_ctl(epfd,EPOLL_CTL_ADD,cfd,&temp);
			}
			else{
				//代表是cfd的写过来了
				int n=read(ev[i].data.fd,buf,1024);
				if(n<0){
					perror("read erorr");
					continue;
				}
				else if(n==0){
					//关闭连接代表，从树上取下来
					epoll_ctl(epfd,EPOLL_CTL_DEL,ev[i].data.fd,NULL);
				}
				else{
					//真正的处理逻辑
					for(int j=0;j<n;j++)
						buf[j]=toupper(buf[j]);
					write(1,buf,n);
					write(cfd,buf,n);
					printf("\n");
				}
			}
		}
	}
	return 0;
}