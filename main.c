#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <netdb.h>
#include <arpa/inet.h>
#include <sys/wait.h>
#include <signal.h>

#define HOST "127.0.0.1"
#define SERVER_PORT "8080"
#define BACKLOG 10

void sigchild_handler(int sig) {
    (void)sig;

    int saved_errno = errno;

    while (waitpid(-1, NULL, WNOHANG) > 0) {}

    errno = saved_errno;
}

void* get_in_addr(struct sockaddr* sa) {
    if (sa->sa_family == AF_INET) {
        return &((struct sockaddr_in*)sa)->sin_addr;
    }

    return &((struct sockaddr_in6*)sa)->sin6_addr;
}

int main() {
    struct addrinfo hints = {0}, *server_info, *p;
    int sockfd, yes = 1;

    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    if (getaddrinfo(HOST, SERVER_PORT, &hints, &server_info) != 0) {
        perror("getaddrinfo");
        exit(1);
    }

    for (p = server_info; p != NULL; p = p->ai_next) {
        if ((sockfd = socket(p->ai_family, p->ai_socktype, p->ai_protocol)) == -1) {
            perror("server: socket");
            continue;
        }

        if (setsockopt(sockfd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(int)) != 0) {
            close(sockfd);
            perror("setsockopt");
            continue;
        }

        if (bind(sockfd, p->ai_addr, p->ai_addrlen) != 0) {
            perror("bind");
            continue;
        }

        break;
    }

    freeaddrinfo(server_info);

    if (p == NULL) {
        fprintf(stderr, "server: failed to bind\n");
        exit(1);
    }

    if (listen(sockfd, BACKLOG) != 0) {
        perror("listen");
        exit(1);
    }

    struct sigaction sa;
    sa.sa_handler = sigchild_handler;
    sigemptyset(&sa.sa_mask);
    sa.sa_flags = SA_RESTART;

    if (sigaction(SIGCHLD, &sa, NULL) != 0) {
        perror("sigaction");
        exit(1);
    }

    printf("Waiting for connections...\n");

    while (1) {
        struct sockaddr_storage their_address;
        socklen_t sin_size = sizeof their_address;
        int new_socketfd;

        new_socketfd = accept(sockfd, (struct sockaddr*) &their_address, &sin_size);
        if (new_socketfd < 0) {
            perror("accept");
            exit(1);
        }

        char client_ip[INET6_ADDRSTRLEN];
        inet_ntop(their_address.ss_family, get_in_addr((struct sockaddr*)&their_address),
                  client_ip, sizeof(client_ip));

        printf("Client IP: %s\n", client_ip);

        if (!fork()) {
            close(sockfd);

            char msg[] = "Yeaah it worked!";
            if (send(new_socketfd, msg, sizeof(msg), 0) == -1) {
                perror("send");
            }
            close(new_socketfd);
            exit(0);
        }
        close(new_socketfd);
    }


}