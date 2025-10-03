// server.c — Fork-per-connection broadcast server (parent fan-out via pipe)
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/wait.h>
#include <errno.h>

#define PORT 8080
#define MAX_CLIENTS 64
#define MAX_MSG 1024

// Message sent from child -> parent through pipe
typedef struct {
    int sender_fd;
    int nbytes;
    char text[MAX_MSG];
} pipe_msg_t;

static int clients[MAX_CLIENTS];
static int nclients = 0;

static void add_client(int fd) {
    if (nclients < MAX_CLIENTS) clients[nclients++] = fd;
}

static void remove_client(int fd) {
    for (int i = 0; i < nclients; ++i) {
        if (clients[i] == fd) {
            // close if still open
            close(clients[i]);
            clients[i] = clients[nclients - 1];
            nclients--;
            break;
        }
    }
}

static void broadcast_except(int sender_fd, const char* buf, int len) {
    for (int i = 0; i < nclients; ++i) {
        int fd = clients[i];
        if (fd == sender_fd) continue;
        if (write(fd, buf, len) < 0) {
            // if write fails, drop client
            perror("broadcast write");
            remove_client(fd);
            i--; // because we swapped last into i
        }
    }
}

int main(void) {
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("socket"); exit(1); }

    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    struct sockaddr_in server_addr = {0}, client_addr = {0};
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    if (bind(server_sock, (struct sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind"); exit(1);
    }
    if (listen(server_sock, 5) < 0) {
        perror("listen"); exit(1);
    }

    // Pipe for child -> parent messages
    int msgpipe[2];
    if (pipe(msgpipe) < 0) { perror("pipe"); exit(1); }
    int pipe_r = msgpipe[0], pipe_w = msgpipe[1];

    printf("Broadcast server listening on 127.0.0.1:%d\n", PORT);

    // Parent event loop: accept new clients + read messages from children
    for (;;) {
        // Use select on listening socket and pipe
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(server_sock, &rfds);
        FD_SET(pipe_r, &rfds);
        int maxfd = (server_sock > pipe_r ? server_sock : pipe_r) + 1;

        int ready = select(maxfd, &rfds, NULL, NULL, NULL);
        if (ready < 0) {
            if (errno == EINTR) continue; // interrupted by signal
            perror("select");
            break;
        }

        // New incoming connection
        if (FD_ISSET(server_sock, &rfds)) {
            socklen_t alen = sizeof(client_addr);
            int client_fd = accept(server_sock, (struct sockaddr*)&client_addr, &alen);
            if (client_fd < 0) { perror("accept"); continue; }

            // add to parent's list (parent keeps it open for broadcast)
            add_client(client_fd);

            pid_t pid = fork();
            if (pid < 0) {
                perror("fork");
                remove_client(client_fd);
                close(client_fd);
                continue;
            }
            if (pid == 0) {
                // ---- Child process ----
                // Child: close listening socket and pipe read end; keep write end
                close(server_sock);
                close(pipe_r);

                // Child handles reads from its client; forwards to parent via pipe
                char buf[MAX_MSG];
                for (;;) {
                    ssize_t n = read(client_fd, buf, sizeof(buf)-1);
                    if (n <= 0) break;
                    buf[n] = '\0';

                    // Trim newline for cleaner relays, but keep \n at end when broadcasting
                    size_t len = strlen(buf);
                    if (len && buf[len-1] == '\n') buf[len-1] = '\0';

                    // Build message "Client <fd>: <text>\n"
                    char out[MAX_MSG + 64];
                    int m = snprintf(out, sizeof(out), "Client %d: %s\n", client_fd, buf);

                    pipe_msg_t pm;
                    pm.sender_fd = client_fd;
                    pm.nbytes = m;
                    if (pm.nbytes > MAX_MSG) pm.nbytes = MAX_MSG;
                    memcpy(pm.text, out, pm.nbytes);

                    if (write(pipe_w, &pm, sizeof(pm)) < 0) {
                        // Parent may be gone
                        break;
                    }

                    // Also echo back to the sender so they see their own message immediately
                    write(client_fd, out, m);

                    // Exit if client typed "exit"
                    if (strcmp(buf, "exit") == 0) break;
                }

                close(client_fd);
                // Child done
                _exit(0);
            } else {
                // ---- Parent process ----
                // Parent does NOT close client_fd here; it needs it for broadcast
                // Close child's side of nothing here; child inherited pipe_w, that's fine.
            }
        }

        // Messages from children
        if (FD_ISSET(pipe_r, &rfds)) {
            pipe_msg_t pm;
            ssize_t n = read(pipe_r, &pm, sizeof(pm));
            if (n == sizeof(pm)) {
                // Fan-out to all except sender
                broadcast_except(pm.sender_fd, pm.text, pm.nbytes);
            }
        }

        // Reap any exited children to avoid zombies
        while (waitpid(-1, NULL, WNOHANG) > 0) {}
    }

    close(pipe_r);
    close(pipe_w);
    close(server_sock);
    return 0;
}
