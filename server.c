
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>

#define PORT 8080

static void handle_client(int client_sock) {
    char buffer[1024];
    for (;;) {
        memset(buffer, 0, sizeof(buffer));
        ssize_t n = read(client_sock, buffer, sizeof(buffer) - 1);
        if (n <= 0) break; // client closed or error

        // trim trailing newline
        size_t len = strlen(buffer);
        if (len && buffer[len - 1] == '\n') buffer[len - 1] = '\0';

        if (strcmp(buffer, "exit") == 0) {
            const char *bye = "Echo: goodbye\n";
            write(client_sock, bye, strlen(bye));
            break;
        }

        char reply[1200];
        snprintf(reply, sizeof(reply), "Echo: %s\n", buffer);
        write(client_sock, reply, strlen(reply));
        printf("Handled msg: %s\n", buffer);
        fflush(stdout);
    }
    close(client_sock);
}

int main(void) {
    int server_sock, client_sock;
    struct sockaddr_in server_addr, client_addr;
    socklen_t addr_size;

    server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("socket"); exit(1); }

    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    if (bind(server_sock, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        exit(1);
    }
    if (listen(server_sock, 5) < 0) {
        perror("listen");
        exit(1);
    }

    printf("Server listening on 127.0.0.1:%d\n", PORT);
    for (;;) {
        addr_size  = sizeof(client_addr);
        client_sock = accept(server_sock, (struct sockaddr *)&client_addr, &addr_size);
        if (client_sock < 0) { perror("accept"); continue; }

        pid_t pid = fork();
        if (pid == 0) {                  // child
            close(server_sock);
            handle_client(client_sock);
            _exit(0);
        } else if (pid > 0) {            // parent
            close(client_sock);
        } else {
            perror("fork");
            close(client_sock);
        }
    }
    // not reached
    return 0;
}
