// hyperDB.c
#include"hyperDB.h"

bool scontinuation;
bool ccontinuation;

void zero(int8 * buf, int16 size){
    int8 * p; int16 n;
    for(p = buf, n = 0; n<size; *p=0, p++, n++ );
}


// temp, will change later
void childLoop(Client * cli){
    sleep(1);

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