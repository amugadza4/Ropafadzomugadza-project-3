#ifndef LIST_H
#define LIST_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>

typedef struct User User;
typedef struct Room Room;

struct User {
    char username[32];
    int sock_fd;
    Room **rooms;       // array of pointers to rooms
    int room_count;
    User **dm_users;    // array of pointers to connected DMs
    int dm_count;
    pthread_t thread;
};

struct Room {
    char name[32];
    User **users;
    int user_count;
};

// Global heads
extern User **user_list;
extern int user_count;

extern Room **room_list;
extern int room_count;

// User management
User* add_user(int sock_fd);
void remove_user(User *user);
User* find_user(const char *username);

// Room management
Room* create_room(const char *name);
Room* find_room(const char *name);
int add_user_to_room(User *user, Room *room);
int remove_user_from_room(User *user, Room *room);

// DM management
int connect_users(User *u1, User *u2);
int disconnect_users(User *u1, User *u2);

// List queries
void list_users(User *requester);
void list_rooms(User *requester);

// Messaging
void broadcast_room(Room *room, const char *message, User *sender);
void send_dm(User *sender, User *receiver, const char *message);

// Cleanup
void cleanup_all();

#endif
