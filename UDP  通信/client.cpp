#include "head.hpp"

int main(int arg,char* argv[]){
	
	int sockfd=socket(AF_INET,SOCK_DGRAM,0);

	sockaddr_in server;
	socklen_t serv_len=sizeof(server);
	server.sin_family=AF_INET;
	server.sin_port=htons(3333);
	inet_pton(AF_INET, argv[1], &server.sin_addr.s_addr);

	while(1){
		char buf[1024];
		//开始写数据
		std::cout<<"请输入数据";
		std::cin.getline(buf, sizeof(buf));
		//发送数据
		ssize_t send=sendto(sockfd,buf,strlen(buf),0,(struct sockaddr*)&server,serv_len);
		ssize_t ret=recvfrom(sockfd,buf,1024,0,nullptr,nullptr);
		write(1,buf,strlen(buf));
		printf("\n");
	}
	close(sockfd);
	return 0;
}