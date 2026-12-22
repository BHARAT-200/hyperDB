// hyperDB.c
#include"hyperDB.h"

bool scontinuation;
bool ccontinuation;

cmdHandler handlers [] = {
    {(int8 *)"hello", handleHello}
};

Callback getcmd(int8 * cmd){
    Callback cb;
    int16 n, arrLen;

    if(sizeof(handlers) < 16){ return 0; }
    arrLen = sizeof(handlers) / 16;
    cb = 0;

    for(n = 0; n<arrLen; n++){
        if(!strcmp((char *)cmd, (char*)handlers[n].cmd)){  // both are equal
            cb = handlers[n].handler;
            break;
        }
    }
    return cb;
}

int32 handleHello(Client * cli, int8 * folder, int8 * args){
    dprintf(cli->s, "hello %s, \n", folder);
    return 0;
}

void zero(int8 * buf, int16 size){
    int8 * p; int16 n;
    for(p = buf, n = 0; n<size; *p=0, p++, n++ );
}

/*
some commands user can perform:-
    select /users/bharat
    create /users/login
    insert /users/bharat hey!
*/
void childLoop(Client * cli){
    int8 buf[256];
    int16 n;
    int r;
    int8 * p, * f;
    int8 cmd[256], folder[256], args[256];
    zero(cmd, 256); zero(folder, 256); zero(args, 256); zero(buf, 256);

    r = (int)read(cli->s, (char*)buf, 255);
    if(r <= 0){  ccontinuation = false; return;  }  // client disconnected or read error
    buf[r] = 0;  // null terminate the received data
    n = (int16)r;
    if(n > 254){ n = 254; }

    // Writing a small parser, getting the command
    for(p = buf; (*p != 0)  && (n > 0)  &&  (*p != ' ')  &&  (*p != '\n')  &&  (*p != '\r'); p++, n--);

    if((*p) == 0){  // command is filling out the entire buffer
        strncpy((char*)cmd, (char*)buf, 255);
        goto end;
    }
    else{  // replace ' ' with \0 and store the command till 0 in buffer
        *p = 0;
        strncpy((char*)cmd, (char*)buf, 255);
    }

    // getting the path/folder
    for(p++, f = p; (*p == ' ') || (*p == '\n') || (*p == '\r'); p++);

    f = p;  // starting position of the folder

    for(; (*p != 0) && (*p != ' ') && (*p != '\n') && (*p != '\r'); p++); // move to the end of the folder or until a ' ' is found

    if(*p){  // folder ends at a ' '
        *p = 0;
        strncpy((char*)folder, (char*)f, 255);
        p++;
    }
    else{  // folder is filling out the remaining buffer
        strncpy((char*)folder, (char*)f, 255);
        goto end;
    }

    // getting the arguments
    while((*p == ' ') || (*p == '\n') || (*p == '\r')){ p++; }

    if(*p){  // arguments are present
        strncpy((char*)args, (char*)p, 255);
        for(p = args; (*p != 0) && (*p != '\n') && (*p != '\r'); p++);
        *p = 0;
    }

    end:
        dprintf(cli->s, "\ncmd:\t%s\n", cmd);
        dprintf(cli->s, "folder:\t%s\n", folder);
        dprintf(cli->s, "args:\t%s\n", args);
    return;
}

void mainLoop(int s){
    struct sockaddr_in client = {0};
    socklen_t len = sizeof(client);
    int s2;
    char * ip;
    int16 port;
    Client * clientInfo;
    pid_t pid;

    s2 = accept(s, (struct sockaddr *)&client, (unsigned int*)&len);
    if(s2 < 0){
        return;
    };

    port = (int16)ntohs((int)client.sin_port);
    ip = inet_ntoa(client.sin_addr);

    printf("connection from %s:%d", ip, (int)port);

    clientInfo = (Client*)malloc(sizeof(Client));
    assert(clientInfo);
    zero((int8 *)clientInfo, (int16)sizeof(Client));

    clientInfo->s = s2;
    clientInfo->port = port;
    strncpy(clientInfo->ip, ip, 15);

    pid = fork();

    if(pid){
        free(clientInfo);
        return; 
    }
    else{
        dprintf(s2, "100, connected to hDB server \n");
        ccontinuation = true;
        while(ccontinuation){
            childLoop(clientInfo);
        }
        close(s2);
        free(clientInfo);

        return;
    }

    return;
}
 
int initServer(int16 port){
    struct sockaddr_in sock = {0};  // ip type, port, ip
    int s;
    sock.sin_family = AF_INET;  // ipv4
    sock.sin_port = htons((int)port);  // htons converts a 16-bit integer from computer's byte order into network byte order (big-endian).
    sock.sin_addr.s_addr = inet_addr(HOST);  // inet_addr converts string to actual usable ip representation

    s = socket(AF_INET, SOCK_STREAM, 0);  // create an ipv4 socket with TCP
    assert(s >= 0);

    errno = 0;
    if(bind(s, (struct sockaddr*)&sock, sizeof(sock)) == -1){  // assign ip and port to the socket, returns 0 on success, -1 on failure
        perror("bind");
        exit(EXIT_FAILURE);
    }

    errno = 0;
    if(listen(s, 20) == -1){  // accept 20 connections to this port at a time
        perror("listen");
        exit(EXIT_FAILURE);
    }

    printf("server listening on %s: %s\n", HOST, PORT);
    return s;
}

int main(int argc, char * argv[]){
    char * sport;
    int16 port;
    int s;
    Callback x;

    x = getcmd((int8*)"hello");
    printf("%p\n", x);
    x = getcmd((int8*)"asdfbj");
    printf("%p\n", x);

    if(argc < 2){  // no port specified
        sport = PORT;
    }
    else{
        sport = argv[1];
    }
    port = (int16)atoi(sport);
    s = initServer(port);
    scontinuation = true;

    while(scontinuation){ 
        mainLoop(s);
    }

    printf("Shutting down the server\n");
    close(s);


    
}