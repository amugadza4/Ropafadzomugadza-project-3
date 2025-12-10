#include "server.h"
#include "list.h"

int chat_serv_sock_fd;
int numReaders = 0;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
pthread_mutex_t rw_lock = PTHREAD_MUTEX_INITIALIZER;

const char *server_MOTD = "Welcome to BisonChat!\nchat> ";

void sigintHandler(int sig_num) {
    printf("\nShutting down server...\n");
    cleanup_all();
    close(chat_serv_sock_fd);
    exit(0);
}

int get_server_socket() {
    int opt = TRUE;
    int sock_fd;
    struct sockaddr_in address;

    if ((sock_fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) { perror("socket"); exit(1);}
    if (setsockopt(sock_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) { perror("setsockopt"); exit(1);}
    
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    if (bind(sock_fd, (struct sockaddr*)&address, sizeof(address)) < 0) { perror("bind"); exit(1);}
    return sock_fd;
}

int start_server(int sock_fd, int backlog) {
    if (listen(sock_fd, backlog) < 0) { perror("listen"); return -1;}
    return 0;
}

int accept_client(int serv_sock) {
    int new_fd;
    struct sockaddr_storage addr;
    socklen_t addr_size = sizeof(addr);
    if ((new_fd = accept(serv_sock, (struct sockaddr*)&addr, &addr_size)) < 0) {
        perror("accept");
        return -1;
    }
    return new_fd;
}

int main(int argc, char **argv) {
    signal(SIGINT, sigintHandler);

    // Create Lobby
    create_room("Lobby");

    chat_serv_sock_fd = get_server_socket();
    start_server(chat_serv_sock_fd, BACKLOG);

    printf("Server running on port %d\n", PORT);

    while(1) {
        int client_fd = accept_client(chat_serv_sock_fd);
        if (client_fd != -1) {
            pthread_t thread;
            User *user = add_user(client_fd);
            add_user_to_room(user, find_room("Lobby"));
            write(client_fd, server_MOTD, strlen(server_MOTD));
            pthread_create(&thread, NULL, client_receive, (void*)user);
            pthread_detach(thread);
        }
    }

    close(chat_serv_sock_fd);
    return 0;
}
