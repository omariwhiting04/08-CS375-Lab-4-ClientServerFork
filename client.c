
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

int main(void) {
    int sock;
    struct sockaddr_in server_addr;
    char sendbuf[1024];
    char recvbuf[1024];

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) != 1) {
        perror("inet_pton");
        return 1;
    }

    if (connect(sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        return 1;
    }

    printf("Connected. Type messages; type 'exit' to quit.\n");
    for (;;) {
        printf("> ");
        fflush(stdout);

        if (!fgets(sendbuf, sizeof(sendbuf), stdin)) break; // EOF

        // send line (server trims newline)
        if (send(sock, sendbuf, strlen(sendbuf), 0) < 0) { perror("send"); break; }

        // if user typed exit, read final reply and stop
        if (strncmp(sendbuf, "exit", 4) == 0) {
            ssize_t n = read(sock, recvbuf, sizeof(recvbuf) - 1);
            if (n > 0) { recvbuf[n] = '\0'; printf("%s", recvbuf); }
            break;
        }

        ssize_t n = read(sock, recvbuf, sizeof(recvbuf) - 1);
        if (n <= 0) { perror("read"); break; }
        recvbuf[n] = '\0';
        printf("%s", recvbuf);
    }

    close(sock);
    return 0;
}
