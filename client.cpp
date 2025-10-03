// client.cpp
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

int main() {
    int sock;
    struct sockaddr_in server_addr{};
    char buffer[1024] = "Hello C++ Server";

    sock = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family = AF_INET;
    server_addr.sin_port   = htons(PORT);
    inet_pton(AF_INET, "127.0.0.1", &server_addr.sin_addr);

    connect(sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    send(sock, buffer, std::strlen(buffer), 0);

    std::memset(buffer, 0, sizeof(buffer));
    read(sock, buffer, sizeof(buffer)-1);
    std::cout << "Server response: " << buffer << std::endl;

    close(sock);
    return 0;
}
