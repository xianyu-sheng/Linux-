
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
//客户端的bufferevent    错误号  错误描述  会发文件类型 文件长度
void  send_respond(struct bufferevent* bev,const char* status,const char* type,int length){
    char buffer[1024];
    //构造响应头内容
    sprintf(buffer,"HTTP/1.1 %s\r\n"
    "Content-Type:%s\r\n"
    "Content-Length:%d\r\n"
    "\r\n",status,type,length);

    //发送响应头
    bufferevent_write(bev,buffer,strlen(buffer));
}
//发送文件内容给客户端
void  send_file(struct bufferevent* bev,const char* path){
    //打开文件
    int  fd=open(path,O_RDONLY);
    char buffer[1024];
     if(fd==-1){
        peroor("open error");
        return;
    }
    //否则就开始读取文件内容并写
    ssize_t bytes_read;
    while(bytes_read=read(fd,buffer,sizeof(buffer))>0){
        bufferevent_write(bev,buffer,bytes_read);
    }
    if(bytes_read==-1){
        perror("read error");
    }
    close(fd);
}
void http_request_handler(struct bufferevent* bev,const char* path){
    //处理文件  判断文件是否存在  并写回去 
    struct  stat sbuf;
    int ret=stat(path,&sbuf);
    if(ret !=0){
        //文件不存在
        perror("stat");
        return;
    }
    //第一步 回发Http协议应答   第二步 再返回文件内容
    if(S_ISREG(sbuf.st_mode)){
        //1.回发http协议
        send_respond(bev,"200 OK","text/plain; charset=utf-8",sbuf.st_size);
        //2.返回文件内容
        send_file(bev,path); 
    }
}
void read_cb(struct bufferevent* bev,void* arg){
    char line[1024];

    //读取一行的http协议 拆分  获取get 文件名 协议版本号等
    int  len=bufferevent_read(bev,line,sizeof(line));
    if(len==0){
        perror("bufferevent_error");
        //关闭连接
        bufferevent_free(bev);
    }else{
        //那么就读取请求头
        char method[16],path[256],protocol[16];
        sscanf(line,"%[^ ] %[ ^] %[^\r\n]",method,path,protocol);
        printf("method=%s,path=%s,protocol=%s\n",method,path,protocol);
        while(1){
            char buf[1024]={0};
            len=bufferevent_read(bev,buf,sizeof(buf));
            if(len=='\n'){
                break;
            }
            else if(len==-1){
                break;
            }
        }
        //判断是不是get请求
        if(strcasecmp(method,"GET",3)!=0){
            //不等于0代表此时不是get请求 那么我们处理不了 直接返回错误
            bufferevent_write(bev,"HTTP/1.1 405 Method Not Allowed\r\n\r\n",strlen("HTTP/1.1 405 Method Not Allowed\r\n\r\n"));
            bufferevent_free(bev);
            return;
        }
        //是get请求 那么就处理此次请求
        //然后继续处理path路径 交给文件处理函数去处理
        char* file=path+1;
        http_request_handler(bev,file);
    } 
}