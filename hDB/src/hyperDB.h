// hyperDB.h

#ifndef HYPERDB
#define HYPERDB

#define _GNU_SOURCE
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<stdbool.h>
#include<assert.h>
#include<errno.h>
#include"tree.h"

#include<sys/types.h>
#include<sys/socket.h>  // socket functions and structures
#include<netinet/in.h>  // IPv4/IPv6 address structures and constants
#include<arpa/inet.h>   // IP address conversion functions

#define HOST        "127.0.0.1"
#define PORT        "6767"

// Maximum command line length (including newline)
#define MAX_CMD_LEN     1024
// Receive buffer size (must be > MAX_CMD_LEN to detect overflow)
#define RECV_BUF_SIZE   2048

typedef unsigned int int32;
typedef unsigned short int int16;
typedef unsigned char int8;

struct s_client{
    int s;  // socket fd
    char ip[16];  // ip of client
    int16 port;  // port
    // TCP receive buffer for line-based framing
    char recvbuf[RECV_BUF_SIZE];
    int16 recvlen;  // current bytes in recvbuf
};

typedef struct s_client Client;

typedef int32 (*Callback)(Client*, int8*, int8*);


struct s_cmdhandler{
    int8 * cmd;
    Callback handler;
};
typedef struct s_cmdhandler cmdHandler;

int32 handleHello(Client *, int8 *, int8 *);
int32 handleCreate(Client *, int8 *, int8 *);
int32 handleInsert(Client *, int8 *, int8 *);
int32 handleSelect(Client *, int8 *, int8 *);
int32 handleUpdate(Client *, int8 *, int8 *);
int32 handleDelete(Client *, int8 *, int8 *);
int handleClient(Client *);
void mainLoop(int);
int initServer(int16);
int main(int, char **);

#endif
