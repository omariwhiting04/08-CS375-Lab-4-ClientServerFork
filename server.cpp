// server.cpp
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

void handle_client(int client_sock) {
    char buffer[1024] = {0};
    ssize_t n = read(client_sock, buffer, sizeof(buffer)-1);
    if (n > 0) {
        std::cout << "Received: " << buffer << std::endl;
        const char* msg = "Hello from C++ server";
        write(client_sock, msg, std::strlen(msg));
    }
    close(client_sock);
}

int main() {
    int server_sock, client_sock;
    struct sockaddr_in server_addr{}, client_addr{};
    socklen_t addr_size;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 5);

    while (true) {
        addr_size   = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);

        if (fork() == 0) {        // child
            close(server_sock);
            handle_client(client_sock);
            _exit(0);
        }
        close(client_sock);       // parent
    }
    return 0;
}
