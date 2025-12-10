#include "list.h"
#include <unistd.h>
#include <string.h>

#define MAX_USERS 100
#define MAX_ROOMS 50

User **user_list = NULL;
int user_count = 0;

Room **room_list = NULL;
int room_count = 0;

extern pthread_mutex_t mutex;
extern pthread_mutex_t rw_lock;
extern int numReaders;

//////////////////////
// Reader-Writer Lock Helpers
//////////////////////

void start_read() {
    pthread_mutex_lock(&mutex);
    numReaders++;
    if (numReaders == 1)
        pthread_mutex_lock(&rw_lock);
    pthread_mutex_unlock(&mutex);
}

void end_read() {
    pthread_mutex_lock(&mutex);
    numReaders--;
    if (numReaders == 0)
        pthread_mutex_unlock(&rw_lock);
    pthread_mutex_unlock(&mutex);
}

void start_write() {
    pthread_mutex_lock(&rw_lock);
}

void end_write() {
    pthread_mutex_unlock(&rw_lock);
}

//////////////////////
// User Management
//////////////////////

User* add_user(int sock_fd) {
    start_write();
    if (user_list == NULL) {
        user_list = malloc(sizeof(User*) * MAX_USERS);
    }

    User *user = malloc(sizeof(User));
    snprintf(user->username, sizeof(user->username), "guest%d", sock_fd);
    user->sock_fd = sock_fd;
    user->rooms = NULL;
    user->room_count = 0;
    user->dm_users = NULL;
    user->dm_count = 0;

    user_list[user_count++] = user;
    end_write();
    return user;
}

void remove_user(User *user) {
    start_write();
    // Remove from rooms
    for (int i = 0; i < user->room_count; i++) {
        Room *r = user->rooms[i];
        remove_user_from_room(user, r);
    }

    // Remove DMs
    for (int i = 0; i < user->dm_count; i++) {
        User *other = user->dm_users[i];
        disconnect_users(user, other);
    }

    // Remove from global list
    int index = -1;
    for (int i = 0; i < user_count; i++) {
        if (user_list[i] == user) { index = i; break; }
    }
    if (index != -1) {
        for (int j = index; j < user_count -1; j++)
            user_list[j] = user_list[j+1];
        user_count--;
    }

    free(user->rooms);
    free(user->dm_users);
    free(user);
    end_write();
}

User* find_user(const char *username) {
    start_read();
    for (int i = 0; i < user_count; i++) {
        if (strcmp(user_list[i]->username, username) == 0) {
            end_read();
            return user_list[i];
        }
    }
    end_read();
    return NULL;
}

//////////////////////
// Room Management
//////////////////////

Room* create_room(const char *name) {
    start_write();
    // Check if exists
    for (int i = 0; i < room_count; i++)
        if (strcmp(room_list[i]->name, name) == 0) {
            end_write();
            return room_list[i];
        }

    if (room_list == NULL) room_list = malloc(sizeof(Room*) * MAX_ROOMS);

    Room *room = malloc(sizeof(Room));
    strncpy(room->name, name, sizeof(room->name));
    room->users = NULL;
    room->user_count = 0;

    room_list[room_count++] = room;
    end_write();
    return room;
}

Room* find_room(const char *name) {
    start_read();
    for (int i = 0; i < room_count; i++)
        if (strcmp(room_list[i]->name, name) == 0) {
            end_read();
            return room_list[i];
        }
    end_read();
    return NULL;
}

int add_user_to_room(User *user, Room *room) {
    start_write();
    // Check if already in room
    for (int i = 0; i < user->room_count; i++)
        if (user->rooms[i] == room) { end_write(); return 0; }

    user->rooms = realloc(user->rooms, sizeof(Room*)*(user->room_count+1));
    user->rooms[user->room_count++] = room;

    room->users = realloc(room->users, sizeof(User*)*(room->user_count+1));
    room->users[room->user_count++] = user;
    end_write();
    return 1;
}

int remove_user_from_room(User *user, Room *room) {
    start_write();
    // Remove from room->users
    int idx = -1;
    for (int i = 0; i < room->user_count; i++)
        if (room->users[i] == user) { idx = i; break; }
    if (idx != -1) {
        for (int i = idx; i < room->user_count -1; i++)
            room->users[i] = room->users[i+1];
        room->user_count--;
    }

    // Remove from user->rooms
    idx = -1;
    for (int i = 0; i < user->room_count; i++)
        if (user->rooms[i] == room) { idx = i; break; }
    if (idx != -1) {
        for (int i = idx; i < user->room_count -1; i++)
            user->rooms[i] = user->rooms[i+1];
        user->room_count--;
    }
    end_write();
    return 1;
}

//////////////////////
// DM Management
//////////////////////

int connect_users(User *u1, User *u2) {
    start_write();
    // Avoid duplicates
    for (int i = 0; i < u1->dm_count; i++)
        if (u1->dm_users[i] == u2) { end_write(); return 0; }

    u1->dm_users = realloc(u1->dm_users, sizeof(User*)*(u1->dm_count+1));
    u1->dm_users[u1->dm_count++] = u2;

    u2->dm_users = realloc(u2->dm_users, sizeof(User*)*(u2->dm_count+1));
    u2->dm_users[u2->dm_count++] = u1;

    end_write();
    return 1;
}

int disconnect_users(User *u1, User *u2) {
    start_write();
    int idx = -1;
    for (int i = 0; i < u1->dm_count; i++)
        if (u1->dm_users[i] == u2) { idx = i; break; }
    if (idx != -1) {
        for (int i = idx; i < u1->dm_count-1; i++) u1->dm_users[i] = u1->dm_users[i+1];
        u1->dm_count--;
    }

    idx = -1;
    for (int i = 0; i < u2->dm_count; i++)
        if (u2->dm_users[i] == u1) { idx = i; break; }
    if (idx != -1) {
        for (int i = idx; i < u2->dm_count-1; i++) u2->dm_users[i] = u2->dm_users[i+1];
        u2->dm_count--;
    }

    end_write();
    return 1;
}

//////////////////////
// Queries
//////////////////////

void list_users(User *requester) {
    start_read();
    char buf[1024] = "Users:\n";
    for (int i = 0; i < user_count; i++) {
        strcat(buf, user_list[i]->username);
        strcat(buf, "\n");
    }
    write(requester->sock_fd, buf, strlen(buf));
    end_read();
}

void list_rooms(User *requester) {
    start_read();
    char buf[1024] = "Rooms:\n";
    for (int i = 0; i < room_count; i++) {
        strcat(buf, room_list[i]->name);
        strcat(buf, "\n");
    }
    write(requester->sock_fd, buf, strlen(buf));
    end_read();
}

//////////////////////
// Messaging
//////////////////////

void broadcast_room(Room *room, const char *message, User *sender) {
    start_read();
    for (int i = 0; i < room->user_count; i++) {
        if (room->users[i] != sender) {
            write(room->users[i]->sock_fd, message, strlen(message));
        }
    }
    end_read();
}

void send_dm(User *sender, User *receiver, const char *message) {
    start_read();
    write(receiver->sock_fd, message, strlen(message));
    end_read();
}

//////////////////////
// Cleanup
//////////////////////

void cleanup_all() {
    start_write();
    for (int i = 0; i < user_count; i++)
        free(user_list[i]);
    free(user_list);
    user_list = NULL;
    user_count = 0;

    for (int i = 0; i < room_count; i++)
        free(room_list[i]);
    free(room_list);
    room_list = NULL;
    room_count = 0;
    end_write();
}
