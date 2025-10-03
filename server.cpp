
#include <iostream>
#include <cstring>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>


#include <sys/ipc.h>
#include <sys/shm.h>

// POSIX named semaphore for safe updates
#include <semaphore.h>
#include <fcntl.h>   // O_CREAT
#include <sys/stat.h>

#define PORT 8080


static const key_t SHM_KEY = 0x1234;                // any constant key
static const char* SEM_NAME = "/client_count_sem";  // named semaphore

void handle_client(int client_sock, int* active, sem_t* sem) {
    // Increment active count
    sem_wait(sem);
    (*active)++;
    std::cout << "[+] Client connected. Active clients: " << *active << std::endl;
    std::cout.flush();
    sem_post(sem);

    char buffer[1024];
    for (;;) {
        std::memset(buffer, 0, sizeof(buffer));
        ssize_t n = read(client_sock, buffer, sizeof(buffer) - 1);
        if (n <= 0) break; // client closed or error

        // trim trailing newline
        size_t len = std::strlen(buffer);
        if (len && buffer[len - 1] == '\n') buffer[len - 1] = '\0';

        if (std::strcmp(buffer, "exit") == 0) {
            const char* bye = "Echo: goodbye\n";
            write(client_sock, bye, std::strlen(bye));
            break;
        }

        char reply[1200];
        std::snprintf(reply, sizeof(reply), "Echo: %s\n", buffer);
        write(client_sock, reply, std::strlen(reply));
        std::cout << "Handled msg: " << buffer << std::endl;
    }

    close(client_sock);

    // Decrement active count
    sem_wait(sem);
    (*active)--;
    std::cout << "[-] Client disconnected. Active clients: " << *active << std::endl;
    std::cout.flush();
    sem_post(sem);
}

int main() {
   
    int shmid = shmget(SHM_KEY, sizeof(int), IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); return 1; }
    int* active = static_cast<int*>(shmat(shmid, nullptr, 0));
    if (active == (void*)-1) { perror("shmat"); return 1; }
    *active = 0; // initialize on startup

    
    sem_t* sem = sem_open(SEM_NAME, O_CREAT, 0666, 1);
    if (sem == SEM_FAILED) { perror("sem_open"); return 1; }

    // --- Usual socket setup ---
    int server_sock = socket(AF_INET, SOCK_STREAM, 0);
    if (server_sock < 0) { perror("socket"); return 1; }

    // Allow quick reuse if you restart the server
    int opt = 1;
    setsockopt(server_sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

    sockaddr_in server_addr{}, client_addr{};
    server_addr.sin_family      = AF_INET;
    server_addr.sin_addr.s_addr = INADDR_ANY;
    server_addr.sin_port        = htons(PORT);

    if (bind(server_sock, (sockaddr*)&server_addr, sizeof(server_addr)) < 0) {
        perror("bind");
        return 1;
    }
    if (listen(server_sock, 5) < 0) {
        perror("listen");
        return 1;
    }

    std::cout << "C++ server listening on 127.0.0.1:" << PORT << std::endl;

    for (;;) {
        socklen_t addr_size = sizeof(client_addr);
        int client_sock = accept(server_sock, (sockaddr*)&client_addr, &addr_size);
        if (client_sock < 0) { perror("accept"); continue; }

        pid_t pid = fork();
        if (pid == 0) {                    // child
            close(server_sock);            // child doesn't need the listener
            handle_client(client_sock, active, sem);
            _exit(0);
        } else if (pid > 0) {              // parent
            close(client_sock);
            // (child prints the active count after incrementing)
        } else {
            perror("fork");
            close(client_sock);
        }
    }

    
    return 0;
}
