#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#define PORT "8081"
#define MAX_MSG_LEN 1024
#define BACKLOG 10

void *get_in_addr(struct sockaddr *sa) {
    if (sa->sa_family == AF_INET) {
        return &((struct sockaddr_in*)sa)->sin_addr;
    }

    return &((struct sockaddr_in6*)sa)->sin6_addr;
}

int mainmkdir build() {
    struct addrinfo hints = {0}, *server_info;

	hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = AI_PASSIVE;

    int addr_info_res = getaddrinfo(NULL, PORT, &hints, &server_info);
    if (addr_info_res != 0) {
        fprintf(stderr, "getaddinfo: %s\n", gai_strerror(addr_info_res));
        exit(1);
    }

    struct addrinfo *res;
    int sockfd;
    for (res = server_info; res != NULL; res = res->ai_next) {
        if ((sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1) {
            perror("socket");
            continue;
        }

        if (bind(sockfd, res->ai_addr, res->ai_addrlen) != 0) {
            close(sockfd);
            perror("bind");
            continue;
        }

        if (listen(sockfd, BACKLOG) == -1) {
            perror("listen");
            close(sockfd);
            exit(1);
        }

        break;
    }

    if (res == NULL) {
        perror("failed to create a socket");
        exit(1);
    }

    freeaddrinfo(server_info);

    struct sockaddr_storage client_address;
    socklen_t client_addr_len = sizeof(client_address);
    printf("Waiting for a client to accept connection.\n");
    int client_fd = accept(sockfd, (struct sockaddr*) &client_address, &client_addr_len);
    if (client_fd == -1) {
        perror("accept");
        exit(1);
    }
    char client_address_str[INET_ADDRSTRLEN];
    inet_ntop(client_address.ss_family, get_in_addr((struct sockaddr*)&client_address), client_address_str, sizeof client_address_str);
    printf("Connected to: %s.\n", client_address_str);


    while (1) {
        printf("To receive message, press 0, to send press 1. To exit press 2.");
        int option;
        char msg[MAX_MSG_LEN];

        scanf("%d", &option);
        getchar();
        if (option == 0) {
            int received_bytes_count = recv(client_fd, msg, MAX_MSG_LEN - 1, 0);

            if (received_bytes_count == -1) {
                perror("recv");
                exit(1);
            }

            if (received_bytes_count == 0) {
                printf("Client disconnected.\n");
                return 0;
            }

            msg[received_bytes_count] = '\0';
            printf("Client: %s\n", msg);
        } else if (option == 1) {
            printf("Server: ");
            fgets(msg, sizeof(msg), stdin);
            msg[MAX_MSG_LEN - 1] = '\n';
            msg[strcspn(msg, "\n")] = 0;
            printf("\n");

            int bytes_sent = send(client_fd, msg, strlen(msg), 0);
            if (bytes_sent == -1) {
                perror("send");
                exit(1);
            }
        } else if (option == 2) {
            break;
        }
    }

    close(sockfd);
    close(client_fd);

    return 0;
}