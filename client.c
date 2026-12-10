//
// Created by wx on 2026/12/7.
//
#include <arpa/inet.h>
#include <errno.h>
#include <netinet/in.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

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

int main() {
    int sock_fd= socket(AF_INET,SOCK_STREAM,0);

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family=AF_INET;
    server_addr.sin_port=htons(8080);
    int ret=inet_pton(AF_INET,"127.0.0.1",&server_addr.sin_addr);
    if(ret!=1)perror("UNKNOWN Error in inet_pton");

    if((ret=connect(sock_fd,(struct sockaddr *)&server_addr, sizeof(server_addr)))<0){
        printf("Connection failed.%d",ret);
    }

    char buf[1024]={0};
    while (1) {
        printf("> ");
        fflush(stdout);
        if(fgets(buf, sizeof(buf)-1,stdin)!=NULL){
            buf[strcspn(buf, "\n")] = '\0';
        } else{
            printf("\nEOF detected, closing connection...\n");
            break;
        }
//        strcpy(buf,"Server!hello!");
        printf("fgetsed:%s,%zu\n",buf, strlen(buf));
        if(send_all(sock_fd, buf, (ssize_t)strlen(buf))<0){
            break;
        }
        send_all(sock_fd, "MSG_A", 5);
        send_all(sock_fd, "MSG_B", 5);
        send_all(sock_fd, "MSG_C", 5);

        sleep(1);
    }
    close(sock_fd);


}