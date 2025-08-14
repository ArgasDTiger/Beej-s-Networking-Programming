#include <stdio.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>
#include <unistd.h>
#include <netinet/in.h>

#define MYPORT "3490" // the port users will be connecting to
#define BACKLOG 10 // how many pending connections will queue hold

int main(int argc, char *argv[]) {
    struct sockaddr_storage their_addr;
    struct addrinfo hints, *res;
    int sockfd, status;

    memset(&hints, 0, sizeof hints);
    hints.ai_family = AF_UNSPEC; // doesn't matter whether it is IPv4 or IPv6
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE; // fills in my current IP address automagically

    if ((status = getaddrinfo(NULL, MYPORT, &hints, &res)) != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(status));
        return 1;
    }

    if ((sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1) {
        perror("socket");
        freeaddrinfo(res);
        return 1;
    }

    if (bind(sockfd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("bind");
        freeaddrinfo(res);
        return 1;
    }


    if (listen(sockfd, BACKLOG) == -1) {
        perror("listen");
        return 1;
    }

    freeaddrinfo(res);


    socklen_t addr_size = sizeof their_addr;
    const int new_fd = accept(sockfd, (struct sockaddr *)&their_addr, &addr_size);

    if (new_fd == -1) {
        perror("accept");
        return 1;
    }

    const char* msg = "Hello World!\n";
    const size_t len = strlen(msg);
    const size_t bytes_sent = send(new_fd, msg, len , 0);
    if (bytes_sent == -1) {
        perror("send");
    } else {
        printf("Bytes sent: %lu\n", bytes_sent);
    }

    while (1) {
        char buf[1024];
        printf("Enter a message to send:\n" );
        scanf("%s", buf);
        if (strcmp(buf, "exit") == 0) {
            break;
        }
        const size_t buf_length = strlen(buf);
        const size_t bytes_sent1 = send(new_fd, buf, buf_length, 0);
        if (bytes_sent1 == -1) {
            perror("send");
        } else {
            printf("Bytes sent: %lu\n", bytes_sent1);
        }

        send(new_fd, "\n", 1, 0);
    }

    getpeername(sockfd, (struct sockaddr *)&their_addr, &addr_size);


    close(new_fd);
    close(sockfd);
    return 0;
}