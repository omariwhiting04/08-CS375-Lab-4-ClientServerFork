// server.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

void handle_client(int client_sock) {
    char buffer[1024] = {0};
    ssize_t n = read(client_sock, buffer, sizeof(buffer)-1);
    if (n > 0) {
        printf("Received: %s\n", buffer);
        write(client_sock, "Hello from server", 17);
    }
    close(client_sock);
}

int main(void) {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr));
    listen(server_sock, 5);

    while (1) {
        addr_size  = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr*)&client_addr, &addr_size);

        if (fork() == 0) {        // child
            close(server_sock);   // child doesn't need the listening socket
            handle_client(client_sock);
            _exit(0);
        }
        close(client_sock);       // parent closes connected socket and keeps listening
    }
    return 0;
}
