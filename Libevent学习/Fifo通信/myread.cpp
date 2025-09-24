#include <event2/event.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>

void read_cb(evutil_socket_t fd, short what, void* arg) {
    char buf[1024];
    int len = read(fd, buf, sizeof(buf));
    if (len > 0) {
        printf("the write data is:%.*s, the length is:%d\n", len, buf, len);
    } else if (len == 0) {
        printf("Writer closed.\n");
        event_base_loopexit((struct event_base*)arg, NULL); // 退出事件循环
    } else {
        perror("read");
    }
}

int main() {
    unlink("myfifo");
    mkfifo("myfifo", 0664);

    int readfd = open("myfifo", O_RDONLY | O_NONBLOCK);
    if (readfd == -1) {
        perror("open reader");
        exit(1);
    }

    struct event_base* base = event_base_new();
    struct event* ss = event_new(base, readfd, EV_READ | EV_PERSIST, read_cb, base);
    event_add(ss, NULL);
    event_base_dispatch(base);
    event_free(ss);
    event_base_free(base);
    close(readfd);
    return 0;
}