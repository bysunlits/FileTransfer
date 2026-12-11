#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

//#define MAX_PACKET_SIZE 1048576
#define MAX_PACKET_SIZE 32768

int send_all(const int fd,const char* buf,ssize_t buf_size){
    ssize_t sent=0;
    while (sent<buf_size){
        ssize_t n=send(fd,buf+sent,buf_size-sent,MSG_NOSIGNAL);//MSG_NOSIGNAL used to prevent function send return SIGPIPE from killing the server process.
        if (n == -1) {
            if (errno == EINTR) {
                continue;
            }
            perror("Error occurs while send");
            close(fd);
            return -1;
        }else if(n==0){
            printf("Peer closed the connection.");
            close(fd);
            return 0;
        }
        sent+=n;
    }
    return 0;
}

ssize_t recv_all(int fd,char* buf,ssize_t buf_size){
    ssize_t bytes= recv(fd, buf, 4, MSG_NOSIGNAL);

    if (bytes < 0) {
        perror("received failed");
        close(fd);
        return -1;
    } else if (bytes == 0) {
        perror("Peer disconnected cleanly");
        close(fd);
        return 0;
    }
    if(buf_size<bytes||bytes>MAX_PACKET_SIZE){
        perror("Recv error:buffer size smaller than bytes would be received.");
        return -1;
    }
    ssize_t ret=recv(fd,buf,bytes,MSG_NOSIGNAL);

    if (ret < 0) {
        perror("Warning,received failed");
        close(fd);
        return -1;
    } else if (ret == 0) {
        perror("Peer exited while transfering");
        close(fd);
        return 0;
    }
    return ret;
}

int main(void) {
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);

    struct sockaddr_in addr = {0};
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = INADDR_ANY;
    addr.sin_port = htons(8080);

    int opt=1;
    setsockopt(server_fd,SOL_SOCKET,SO_REUSEADDR,&opt, sizeof(opt));

    if(bind(server_fd, (struct sockaddr *)&addr, sizeof(addr))<0){
        perror("Bind failed.");
    }

    listen(server_fd, 5);
    while (1) {
        struct sockaddr_in client_addr;
        socklen_t client_len=sizeof(client_addr);
        int client_fd = accept(server_fd,(struct sockaddr *)&client_addr,&client_len);
        if (client_fd == -1) {
            if (errno == EINTR) continue;
            perror("Accept failed");
            continue;
        }
        printf("New client connected (fd=%d)\n", client_fd);

        while (1) {
            ssize_t received;
            char buf[1024];
            ssize_t ret= recv_all(client_fd,buf, sizeof(buf)-1);
            if (ret <= 0) {
                if(errno==EINTR) continue;
                close(client_fd);
                break;
            } else {
                char ip_str[INET_ADDRSTRLEN];
                inet_ntop(AF_INET, &(client_addr.sin_addr), ip_str, INET_ADDRSTRLEN);
                printf("From %s:%d Received:%.*s\n",
                       ip_str,
                       ntohs(client_addr.sin_port),
                       (int)ret,
                       buf);
                send_all(client_fd, buf, ret);
            }
        }
    }
}
