// client.cpp — Interactive echo client (C++)
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

int main() {
    int sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0) { perror("socket"); return 1; }

    sockaddr_in server_addr{};
    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    if (inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr) != 1) {
        perror("inet_pton");
        return 1;
    }

    if (connect(sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("connect");
        return 1;
    }

    std::cout << "Connected. Type messages; type 'exit' to quit.\n";
    char sendbuf[1024];
    char recvbuf[1024];

    for (;;) {
        std::cout << "> " << std::flush;
        if (!std::fgets(sendbuf, sizeof(sendbuf), stdin)) break;

        if (send(sock, sendbuf, std::strlen(sendbuf), 0) < 0) { perror("send"); break; }

        ssize_t n = read(sock, recvbuf, sizeof(recvbuf)-1);
        if (n <= 0) { perror("read"); break; }
        recvbuf[n] = '\0';
        std::cout << recvbuf;

        if (std::strncmp(sendbuf, "exit", 4) == 0) break;
    }

    close(sock);
    return 0;
}
