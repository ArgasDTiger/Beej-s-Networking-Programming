#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#define SERVER_PORT "8081"
#define SERVER_HOSTNAME "localhost"
#define MAX_MSG_LEN 1024

int main()
{
    int sockfd;
    struct addrinfo hints = {0}, *server_info;

    hints.ai_family = AF_INET6;
    hints.ai_socktype = SOCK_STREAM;

    int getaddr_res = getaddrinfo(SERVER_HOSTNAME, SERVER_PORT, &hints, &server_info);
    if (getaddr_res != 0) {
        fprintf(stderr, "getaddrinfo: %s\n", gai_strerror(getaddr_res));
        exit(1);
    }

    struct addrinfo *res;
    for (res = server_info; res != NULL; res = res->ai_next) {
        if ((sockfd = socket(res->ai_family, res->ai_socktype, res->ai_protocol)) == -1) {
            perror("socket");
            continue;
        }

        break;
    }

    if (res == NULL) {
        perror("failed to connect to server");
        exit(1);
    }


    if (connect(sockfd, res->ai_addr, res->ai_addrlen) == -1) {
        perror("failed to connect");
        exit(1);
    }

    freeaddrinfo(server_info);

    while (1) {
        printf("To receive message, press 0, to send press 1. To exit press 2.");
        int option;
        char msg[MAX_MSG_LEN];

        scanf("%d", &option);
        getchar();
        if (option == 0) {
            int received_bytes_count = recv(sockfd, msg, MAX_MSG_LEN - 1, 0);

            if (received_bytes_count == -1) {
                perror("recv");
                exit(1);
            }

            if (received_bytes_count == 0) {
                printf("Connection closed.\n");
                break;
            }

            msg[received_bytes_count] = '\0';
            printf("Server: %s.\n", msg);
        } else if (option == 1) {
            printf("Client: ");
            fgets(msg, sizeof(msg), stdin);
            msg[strcspn(msg, "\n")] = 0;
            printf("\n");

            int bytes_sent = send(sockfd, msg, strlen(msg), 0);
            if (bytes_sent == -1) {
                perror("send");
                exit(1);
            }
        } else if (option == 2) {
            break;
        }
    }

    close(sockfd);
}
