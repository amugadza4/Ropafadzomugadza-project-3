#include "server.h"
#include "list.h"

#define BUF_SIZE 1024

void *client_receive(void *arg) {
    User *user = (User*)arg;
    char buf[BUF_SIZE];

    while (1) {
        memset(buf, 0, BUF_SIZE);
        int n = read(user->sock_fd, buf, BUF_SIZE-1);
        if (n <= 0) { // disconnected
            remove_user(user);
            close(user->sock_fd);
            pthread_exit(NULL);
        }

        // Remove newline
        buf[strcspn(buf, "\r\n")] = 0;

        if (strncmp(buf, "login ", 6) == 0) {
            char newname[32];
            sscanf(buf+6, "%s", newname);
            strncpy(user->username, newname, sizeof(user->username));
            write(user->sock_fd, "Username updated\nchat> ", 23);
        } else if (strncmp(buf, "create ", 7) == 0) {
            char roomname[32];
            sscanf(buf+7, "%s", roomname);
            Room *r = create_room(roomname);
            write(user->sock_fd, "Room created\nchat> ", 20);
        } else if (strncmp(buf, "join ", 5) == 0) {
            char roomname[32];
            sscanf(buf+5, "%s", roomname);
            Room *r = find_room(roomname);
            if (r) { add_user_to_room(user, r); write(user->sock_fd, "Joined room\nchat> ", 20);}
            else write(user->sock_fd, "Room not found\nchat> ", 23);
        } else if (strncmp(buf, "leave ", 6) == 0) {
            char roomname[32];
            sscanf(buf+6, "%s", roomname);
            Room *r = find_room(roomname);
            if (r) { remove_user_from_room(user, r); write(user->sock_fd, "Left room\nchat> ", 19);}
            else write(user->sock_fd, "Room not found\nchat> ", 23);
        } else if (strcmp(buf, "users") == 0) { list_users(user); write(user->sock_fd, "chat> ", 6);}
        else if (strcmp(buf, "rooms") == 0) { list_rooms(user); write(user->sock_fd, "chat> ", 6);}
        else if (strncmp(buf, "connect ", 8) == 0) {
            char uname[32]; sscanf(buf+8, "%s", uname);
            User *other = find_user(uname);
            if (other) { connect_users(user, other); write(user->sock_fd, "DM connected\nchat> ", 20);}
            else write(user->sock_fd, "User not found\nchat> ", 23);
        } else if (strncmp(buf, "disconnect ", 11) == 0) {
            char uname[32]; sscanf(buf+11, "%s", uname);
            User *other = find_user(uname);
            if (other) { disconnect_users(user, other); write(user->sock_fd, "DM disconnected\nchat> ", 25);}
            else write(user->sock_fd, "User not found\nchat> ", 23);
        } else if (strcmp(buf, "exit") == 0 || strcmp(buf, "logout") == 0) {
            remove_user(user);
            close(user->sock_fd);
            pthread_exit(NULL);
        } else {
            // Broadcast to rooms
            for (int i = 0; i < user->room_count; i++) {
                char msg[BUF_SIZE];
                snprintf(msg, sizeof(msg), "%s@%s: %s\n", user->username, user->rooms[i]->name, buf);
                broadcast_room(user->rooms[i], msg, user);
            }
            // Send to DMs
            for (int i = 0; i < user->dm_count; i++) {
                char msg[BUF_SIZE];
                snprintf(msg, sizeof(msg), "%s@DM: %s\n", user->username, buf);
                send_dm(user, user->dm_users[i], msg);
            }
        }
    }

    return NULL;
}

