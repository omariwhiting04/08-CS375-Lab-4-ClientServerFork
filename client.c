// client.c — chat-style client with async receive (stdin + socket via select)
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>

#define PORT 8080

int main(void) {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    struct sockaddr_in server_addr = {0};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) != 1) {
        perror("inet_pton"); return 1;
    }
    if (connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect"); return 1;
    }

    printf("Connected. Type messages; 'exit' to quit. You will also see broadcasts from others.\n");

    for (;;) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);
        FD_SET(sock, &rfds);
        int maxfd = (sock > STDIN_FILENO ? sock : STDIN_FILENO) + 1;

        if (select(maxfd, &rfds, NULL, NULL, NULL) < 0) {
            perror("select"); break;
        }

        // Incoming from server?
        if (FD_ISSET(sock, &rfds)) {
            char buf[2048];
            ssize_t n = read(sock, buf, sizeof(buf)-1);
            if (n <= 0) { printf("\nDisconnected.\n"); break; }
            buf[n] = '\0';
            fputs(buf, stdout);
        }

        // User typed something?
        if (FD_ISSET(STDIN_FILENO, &rfds)) {
            char line[1024];
            if (!fgets(line, sizeof(line), stdin)) break;
            if (write(sock, line, strlen(line)) < 0) { perror("write"); break; }
            if (strncmp(line, "exit", 4) == 0) break;
        }
    }

    close(sock);
    return 0;
}
