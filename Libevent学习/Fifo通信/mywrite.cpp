#include <event2/event.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <cstring>

void write_cb(evutil_socket_t fd, short what, void* arg) {
    const char* msg = "hello libevent";
    ssize_t len = write(fd, msg, strlen(msg));
    if (len == -1) {
        perror("write");
    } else {
        printf("Wrote %zd bytes to FIFO\n", len);
    }
    event_base_loopexit((struct event_base*)arg, NULL); // 退出事件循环
}

int main() {
    int writefd = open("myfifo", O_WRONLY | O_NONBLOCK);
    if (writefd == -1) {
        perror("open writer");
        exit(1);
    }

    struct event_base* base = event_base_new();
    struct event* ss = event_new(base, writefd, EV_WRITE, write_cb, base);
    event_add(ss, NULL);
    event_base_dispatch(base);
    event_free(ss);
    event_base_free(base);
    close(writefd);
    return 0;
}