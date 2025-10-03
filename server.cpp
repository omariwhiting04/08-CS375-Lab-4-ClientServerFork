// server.cpp — C++ fork-per-connection server with robust error handling
#include <iostream>
#include <fstream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <ctime>

#define PORT 8080
#define LOGFILE "server_errors.log"

// ---- Utility: log error with timestamp ----
void log_error(const std::string &msg) {
    std::ofstream log(LOGFILE, std::ios::app);
    if (!log) return; // fail silently if file can't be opened

    std::time_t now = std::time(nullptr);
    char *ts = std::ctime(&now);
    if (ts) ts[strlen(ts) - 1] = '\0'; // strip newline

    log << "[" << ts << "] " << msg << std::endl;
}

// ---- Handle one client in a loop ----
void handle_client(int client_sock) {
    char buffer[1024];
    for (;;) {
        memset(buffer, 0, sizeof(buffer));
        ssize_t n = read(client_sock, buffer, sizeof(buffer) - 1);
        if (n <= 0) break;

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
        std::cout << "Handled msg: " << buffer << std::endl;
    }
    close(client_sock);
}

int main() {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) {
        log_error("socket() failed: " + std::string(strerror(errno)));
        return 1;
    }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in server_addr{};
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        log_error("bind() failed: " + std::string(strerror(errno)));
        return 1;
    }

    if (listen(server_sock, 5) < 0) {
        log_error("listen() failed: " + std::string(strerror(errno)));
        return 1;
    }

    std::cout << "C++ server listening on 127.0.0.1:" << PORT << std::endl;

    for (;;) {
        sockaddr_in client_addr{};
        socklen_t addr_size = sizeof(client_addr);

        int client_sock = accept(server_sock, (sockaddr*)&client_addr, &addr_size);
        if (client_sock < 0) {
            log_error("accept() failed: " + std::string(strerror(errno)));
            continue;
        }

        pid_t pid = fork();
        if (pid < 0) {
            log_error("fork() failed: " + std::string(strerror(errno)));
            close(client_sock);
            continue;
        }

        if (pid == 0) { // child
            close(server_sock);
            handle_client(client_sock);
            _exit(0);
        } else {        // parent
            close(client_sock);
        }
    }

    return 0;
}
