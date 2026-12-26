// hyperDB.c
#include"hyperDB.h"
#include<stdarg.h>

bool scontinuation;

cmdHandler handlers [] = {
    {(int8 *)"hello", handleHello},
    {(int8 *)"create", handleCreate},
    {(int8 *)"insert", handleInsert},
    {(int8 *)"select", handleSelect},
    {(int8 *)"update", handleUpdate},
    {(int8 *)"delete", handleDelete}
};

// Forward declarations
int sendResponse(Client* cli, const char* fmt, ...);
int writeAll(int fd, const char* buf, int len);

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
    // HELLO doesn't require folder or args, just send greeting
    (void)folder;  // Unused
    (void)args;    // Unused
    sendResponse(cli, "OK: hello from hyperDB\n");
    return 0;
}

/*
 * Validate path format.
 * Returns 0 if valid, -1 if invalid.
 * Valid path: starts with /, no trailing /, no empty components, length <= 255
 */
int validatePath(const char* path){
    int len;
    int i;
    
    if(!path || path[0] == 0){
        return -1;  // Empty path
    }
    
    if(path[0] != '/'){
        return -1;  // Must start with /
    }
    
    len = strlen(path);
    
    // Check maximum length (must fit in Node.path[256] with null terminator)
    if(len > 255){
        return -1;  // Path too long
    }
    
    if(len > 1 && path[len-1] == '/'){
        return -1;  // No trailing slash (except root)
    }
    
    // Check for empty components (e.g., /users//bharat or //)
    for(i = 0; i < len - 1; i++){
        if(path[i] == '/' && path[i+1] == '/'){
            return -1;  // Empty component
        }
    }
    
    return 0;
}

/*
 * Extract parent path from a full path.
 * Example: "/users/bharat" -> "/users"
 *          "/users" -> "/"
 * Returns 0 on success, -1 on error.
 */
int getParentPath(const char* path, char* parentPath, int maxLen){
    int len;
    int i;
    
    len = strlen(path);
    
    if(len <= 1){
        return -1;  // Root has no parent
    }
    
    // Find last slash
    for(i = len - 1; i >= 0; i--){
        if(path[i] == '/'){
            break;
        }
    }
    
    if(i == 0){
        // Parent is root
        strncpy(parentPath, "/", maxLen);
        return 0;
    }
    
    // Copy parent path
    if(i >= maxLen){
        return -1;  // Path too long
    }
    
    strncpy(parentPath, path, i);
    parentPath[i] = 0;
    
    return 0;
}

/*
 * Find the last node in a chain starting from a given node.
 * Follows leftLink until finding a node with leftLink == NULL.
 */
Node* findLastInChain(Node* start){
    Node* current;
    
    if(!start){
        return NULL;
    }
    
    current = start;
    while(current->leftLink){
        current = current->leftLink;
    }
    
    return current;
}

/*
 * CREATE command handler.
 * Creates a new Node at the specified path.
 */
int32 handleCreate(Client* cli, int8* folder, int8* args){
    char parentPath[256];
    Node* parent;
    Node* existing;
    Node* lastChild;
    Node* newNode;
    
    // Validate folder parameter is provided
    if(!folder || folder[0] == 0){
        sendResponse(cli, "ERROR: missing path (usage: create /path)\n");
        return 0;
    }
    
    // Validate path format
    if(validatePath((char*)folder) < 0){
        sendResponse(cli, "ERROR: invalid path format\n");
        return 0;
    }
    
    // Args should be empty for CREATE
    if(args && args[0] != 0){
        sendResponse(cli, "ERROR: unexpected arguments (usage: create /path)\n");
        return 0;
    }
    
    // Reject root creation
    if(strcmp((char*)folder, "/") == 0){
        sendResponse(cli, "ERROR: cannot create root node\n");
        return 0;
    }
    
    // Check if node already exists
    existing = findNode(folder);
    if(existing){
        sendResponse(cli, "ERROR: node already exists: %s\n", (char*)folder);
        return 0;
    }
    
    // Extract parent path
    if(getParentPath((char*)folder, parentPath, sizeof(parentPath)) < 0){
        sendResponse(cli, "ERROR: invalid path\n");
        return 0;
    }
    
    // Find parent node
    parent = findNode((int8*)parentPath);
    if(!parent){
        sendResponse(cli, "ERROR: parent does not exist: %s\n", parentPath);
        return 0;
    }
    
    // Create new node
    newNode = (Node*)malloc(sizeof(Node));
    if(!newNode){
        sendResponse(cli, "ERROR: memory allocation failed\n");
        return 0;
    }
    
    // Initialize new node
    zero((int8*)newNode, sizeof(Node));
    newNode->tag = TagNode;
    newNode->upLink = parent;
    newNode->leftLink = NULL;
    newNode->rightLink = NULL;
    strncpy((char*)newNode->path, (char*)folder, 255);
    newNode->path[255] = 0;  // Ensure null termination
    
    // Link new node into tree
    // Find the end of the parent's child chain
    if(!parent->leftLink){
        // Parent has no children, this is the first
        parent->leftLink = newNode;
    } else {
        // Parent has children, add to end of chain
        lastChild = findLastInChain(parent->leftLink);
        lastChild->leftLink = newNode;
    }
    
    sendResponse(cli, "OK: created %s\n", (char*)folder);
    return 0;
}

/*
 * Parse key and value from arguments string.
 * Format: "key value" or "key value with spaces"
 * Returns 0 on success, -1 on error.
 */
int parseKeyValue(const char* args, char* key, int keyMaxLen, 
                  char* value, int valueMaxLen){
    const char* p = args;
    char* dst;
    int len;
    
    // Clear outputs
    key[0] = 0;
    value[0] = 0;
    
    if(!args || args[0] == 0){
        return -1;  // Empty arguments
    }
    
    // Skip leading whitespace
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract key (until whitespace)
    dst = key;
    len = 0;
    while(*p && *p != ' ' && *p != '\t'){
        if(len >= keyMaxLen - 1){
            return -1;  // Key too long
        }
        *dst++ = *p++;
        len++;
    }
    *dst = 0;
    
    if(key[0] == 0){
        return -1;  // Empty key
    }
    
    // Skip whitespace before value
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract value (rest of string, may contain spaces)
    if(*p == 0){
        return -1;  // Missing value
    }
    
    len = strlen(p);
    if(len >= valueMaxLen - 1){
        return -1;  // Value too long
    }
    
    strncpy(value, p, valueMaxLen - 1);
    value[valueMaxLen - 1] = 0;
    
    return 0;
}

/*
 * INSERT command handler.
 * Inserts a key-value pair (Leaf) into an existing Node.
 */
int32 handleInsert(Client* cli, int8* folder, int8* args){
    Node* node;
    Leaf* existing;
    Leaf* lastLeaf;
    Leaf* newLeaf;
    char key[256];
    char value[1024];
    int valueLen;
    
    // Validate folder parameter is provided
    if(!folder || folder[0] == 0){
        sendResponse(cli, "ERROR: missing path (usage: insert /path key value)\n");
        return 0;
    }
    
    // Validate path format
    if(validatePath((char*)folder) < 0){
        sendResponse(cli, "ERROR: invalid path format\n");
        return 0;
    }
    
    // Parse key and value from arguments
    if(parseKeyValue((char*)args, key, sizeof(key), value, sizeof(value)) < 0){
        sendResponse(cli, "ERROR: invalid arguments (usage: insert /path key value)\n");
        return 0;
    }
    
    // Validate key length (must fit in Leaf.key[256])
    if(strlen(key) > 255){
        sendResponse(cli, "ERROR: key too long (max 255 bytes)\n");
        return 0;
    }
    
    // Find the target node
    node = findNode(folder);
    if(!node){
        sendResponse(cli, "ERROR: node does not exist: %s\n", (char*)folder);
        return 0;
    }
    
    // Check for duplicate key in this node
    existing = findLeaf(folder, (int8*)key);
    if(existing){
        sendResponse(cli, "ERROR: key already exists: %s\n", key);
        return 0;
    }
    
    // Calculate value length
    valueLen = strlen(value);
    
    // Allocate new leaf
    newLeaf = (Leaf*)malloc(sizeof(Leaf));
    if(!newLeaf){
        sendResponse(cli, "ERROR: memory allocation failed\n");
        return 0;
    }
    
    // Initialize leaf structure
    zero((int8*)newLeaf, sizeof(Leaf));
    newLeaf->tag = TagLeaf;
    
    // Copy key (use full 255 bytes capacity)
    strncpy((char*)newLeaf->key, key, 255);
    newLeaf->key[255] = 0;
    
    // Allocate and copy value
    newLeaf->value = (int8*)malloc(valueLen + 1);
    if(!newLeaf->value){
        free(newLeaf);
        sendResponse(cli, "ERROR: memory allocation failed\n");
        return 0;
    }
    
    strncpy((char*)newLeaf->value, value, valueLen);
    newLeaf->value[valueLen] = 0;
    newLeaf->size = valueLen;
    
    // Link into the node's leaf list
    if(!node->rightLink){
        // This is the first leaf for this node
        node->rightLink = newLeaf;
        newLeaf->leftLink = (Tree*)node;
    } else {
        // Find last leaf and append
        lastLeaf = findLast(node);
        lastLeaf->rightLink = newLeaf;
        newLeaf->leftLink = (Tree*)lastLeaf;
    }
    
    newLeaf->rightLink = NULL;
    
    sendResponse(cli, "OK: inserted %s = %s\n", key, value);
    return 0;
}

/*
 * SELECT command handler.
 * Retrieves and returns the value for a key in a specified node.
 */
int32 handleSelect(Client* cli, int8* folder, int8* args){
    Node* node;
    Leaf* leaf;
    char key[256];
    const char* p;
    char* dst;
    int len;
    
    // Validate folder parameter is provided
    if(!folder || folder[0] == 0){
        sendResponse(cli, "ERROR: missing path (usage: select /path key)\n");
        return 0;
    }
    
    // Validate path format
    if(validatePath((char*)folder) < 0){
        sendResponse(cli, "ERROR: invalid path format\n");
        return 0;
    }
    
    // Parse key from arguments (key is the entire args string, trimmed)
    p = (char*)args;
    
    // Skip leading whitespace
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract key
    dst = key;
    len = 0;
    while(*p && *p != '\n' && *p != '\r'){
        if(len >= 255){
            sendResponse(cli, "ERROR: key too long (max 255 bytes)\n");
            return 0;
        }
        *dst++ = *p++;
        len++;
    }
    *dst = 0;
    
    // Trim trailing whitespace
    while(len > 0 && (key[len-1] == ' ' || key[len-1] == '\t')){
        key[--len] = 0;
    }
    
    // Check for empty key
    if(key[0] == 0){
        sendResponse(cli, "ERROR: missing key (usage: select /path key)\n");
        return 0;
    }
    
    // Find the target node
    node = findNode(folder);
    if(!node){
        sendResponse(cli, "ERROR: node does not exist: %s\n", (char*)folder);
        return 0;
    }
    
    // Find the leaf with the specified key
    leaf = findLeaf(folder, (int8*)key);
    if(!leaf){
        sendResponse(cli, "ERROR: key not found: %s\n", key);
        return 0;
    }
    
    // Return the value
    // We need to send the value directly, respecting Leaf.size
    // Use writeAll to handle the value data, then send a newline
    if(leaf->size > 0 && leaf->value){
        if(writeAll(cli->s, (char*)leaf->value, leaf->size) < 0){
            return 0;
        }
    }
    
    // Send newline after value
    if(writeAll(cli->s, "\n", 1) < 0){
        return 0;
    }
    
    return 0;
}

/*
 * UPDATE command handler.
 * Updates the value of an existing key-value pair (Leaf).
 */
int32 handleUpdate(Client* cli, int8* folder, int8* args){
    Node* node;
    Leaf* leaf;
    char key[256];
    char value[1024];
    int newValueLen;
    int8* newValuePtr;
    int8* oldValuePtr;
    
    // Validate folder parameter is provided
    if(!folder || folder[0] == 0){
        sendResponse(cli, "ERROR: missing path (usage: update /path key value)\n");
        return 0;
    }
    
    // Validate path format
    if(validatePath((char*)folder) < 0){
        sendResponse(cli, "ERROR: invalid path format\n");
        return 0;
    }
    
    // Parse key and value from arguments
    if(parseKeyValue((char*)args, key, sizeof(key), value, sizeof(value)) < 0){
        sendResponse(cli, "ERROR: invalid arguments (usage: update /path key value)\n");
        return 0;
    }
    
    // Validate key length
    if(strlen(key) > 255){
        sendResponse(cli, "ERROR: key too long (max 255 bytes)\n");
        return 0;
    }
    
    // Find the target node
    node = findNode(folder);
    if(!node){
        sendResponse(cli, "ERROR: node does not exist: %s\n", (char*)folder);
        return 0;
    }
    
    // Find the leaf with the specified key
    leaf = findLeaf(folder, (int8*)key);
    if(!leaf){
        sendResponse(cli, "ERROR: key not found: %s\n", key);
        return 0;
    }
    
    // Calculate new value length
    newValueLen = strlen(value);
    
    // Allocate new value buffer
    newValuePtr = (int8*)malloc(newValueLen + 1);
    if(!newValuePtr){
        sendResponse(cli, "ERROR: memory allocation failed\n");
        return 0;
    }
    
    // Copy new value and null-terminate
    strncpy((char*)newValuePtr, value, newValueLen);
    newValuePtr[newValueLen] = 0;
    
    // Save old pointer to free after successful update
    oldValuePtr = leaf->value;
    
    // Update leaf with new value
    leaf->value = newValuePtr;
    leaf->size = newValueLen;
    
    // Free old value
    free(oldValuePtr);
    
    sendResponse(cli, "OK: updated %s = %s\n", key, value);
    return 0;
}

/*
 * DELETE command handler.
 * Deletes a key-value pair (Leaf) from an existing Node.
 */
int32 handleDelete(Client* cli, int8* folder, int8* args){
    Node* node;
    Leaf* leaf;
    Leaf* prevLeaf;
    Leaf* nextLeaf;
    char key[256];
    const char* p;
    char* dst;
    int len;
    
    // Validate folder parameter is provided
    if(!folder || folder[0] == 0){
        sendResponse(cli, "ERROR: missing path (usage: delete /path key)\n");
        return 0;
    }
    
    // Validate path format
    if(validatePath((char*)folder) < 0){
        sendResponse(cli, "ERROR: invalid path format\n");
        return 0;
    }
    
    // Parse key from arguments (key is the entire args string, trimmed)
    p = (char*)args;
    
    // Skip leading whitespace
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract key
    dst = key;
    len = 0;
    while(*p && *p != '\n' && *p != '\r'){
        if(len >= 255){
            sendResponse(cli, "ERROR: key too long (max 255 bytes)\n");
            return 0;
        }
        *dst++ = *p++;
        len++;
    }
    *dst = 0;
    
    // Trim trailing whitespace
    while(len > 0 && (key[len-1] == ' ' || key[len-1] == '\t')){
        key[--len] = 0;
    }
    
    // Check for empty key
    if(key[0] == 0){
        sendResponse(cli, "ERROR: missing key (usage: delete /path key)\n");
        return 0;
    }
    
    // Find the target node
    node = findNode(folder);
    if(!node){
        sendResponse(cli, "ERROR: node does not exist: %s\n", (char*)folder);
        return 0;
    }
    
    // Find the leaf with the specified key
    leaf = findLeaf(folder, (int8*)key);
    if(!leaf){
        sendResponse(cli, "ERROR: key not found: %s\n", key);
        return 0;
    }
    
    // Determine leaf position in the chain and unlink accordingly
    nextLeaf = leaf->rightLink;
    
    // Safe position detection: compare with node->rightLink
    // If node->rightLink points to this leaf, it's the first leaf
    if(node->rightLink == leaf){
        // This is the first leaf
        // Case 1 or Case 2
        if(!nextLeaf){
            // Case 1: Only leaf
            node->rightLink = NULL;
        } else {
            // Case 2: First leaf (but not only)
            node->rightLink = nextLeaf;
            nextLeaf->leftLink = (Tree*)node;
        }
    } else {
        // This is not the first leaf
        // leftLink points to previous Leaf
        prevLeaf = &(leaf->leftLink->l);
        
        if(!nextLeaf){
            // Case 4: Last leaf
            prevLeaf->rightLink = NULL;
        } else {
            // Case 3: Middle leaf
            prevLeaf->rightLink = nextLeaf;
            nextLeaf->leftLink = leaf->leftLink;
        }
    }
    
    // Free the leaf's value
    free(leaf->value);
    
    // Free the leaf itself
    free(leaf);
    
    sendResponse(cli, "OK: deleted %s\n", key);
    return 0;
}

/*
 * Write all bytes to socket, handling partial writes and EINTR.
 * Returns 0 on success, -1 on error.
 */
int writeAll(int fd, const char* buf, int len){
    int written = 0;
    int r;
    
    while(written < len){
        r = (int)write(fd, buf + written, len - written);
        if(r < 0){
            if(errno == EINTR){
                continue;  // Interrupted, retry
            }
            perror("write");
            return -1;
        }
        if(r == 0){
            // Socket closed
            return -1;
        }
        written += r;
    }
    return 0;
}

/*
 * Send formatted response to client.
 * Returns 0 on success, -1 on error.
 */
int sendResponse(Client* cli, const char* fmt, ...){
    char buf[512];
    va_list args;
    int len;
    
    va_start(args, fmt);
    len = vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    
    if(len < 0){
        return -1;
    }
    if(len >= (int)sizeof(buf)){
        len = sizeof(buf) - 1;  // Truncate
    }
    
    return writeAll(cli->s, buf, len);
}

/*
 * Parse a single command line.
 * Command format: COMMAND FOLDER [ARGUMENTS]
 * 
 * cmd, folder, args must be pre-allocated buffers of at least 256 bytes.
 * Returns 0 on success, -1 on parse error.
 */
int parseCommand(const char* line, int8* cmd, int8* folder, int8* args){
    const char* p = line;
    int8* dst;
    int len;
    
    // Clear output buffers
    cmd[0] = 0;
    folder[0] = 0;
    args[0] = 0;
    
    // Skip leading whitespace
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract command
    dst = cmd;
    len = 0;
    while(*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r'){
        if(len >= 255){
            return -1;  // Command name too long
        }
        *dst++ = *p++;
        len++;
    }
    *dst = 0;
    
    if(cmd[0] == 0){
        return -1;  // Empty command
    }
    
    // Skip whitespace before folder
    while(*p == ' ' || *p == '\t') p++;
    
    // Extract folder/path
    dst = folder;
    len = 0;
    while(*p && *p != ' ' && *p != '\t' && *p != '\n' && *p != '\r'){
        if(len >= 255){
            return -1;  // Folder path too long
        }
        *dst++ = *p++;
        len++;
    }
    *dst = 0;
    
    // Folder is optional for some commands
    // If present, extract remaining arguments
    if(folder[0] != 0){
        // Skip whitespace before args
        while(*p == ' ' || *p == '\t') p++;
        
        // Extract arguments (rest of line, trimmed)
        dst = args;
        len = 0;
        while(*p && *p != '\n' && *p != '\r'){
            if(len >= 255){
                return -1;  // Arguments too long
            }
            *dst++ = *p++;
            len++;
        }
        *dst = 0;
        
        // Trim trailing whitespace from args
        while(len > 0 && (args[len-1] == ' ' || args[len-1] == '\t')){
            args[--len] = 0;
        }
    }
    
    return 0;
}

/*
some commands user can perform:-
    select /users/bharat
    create /users/login
    insert /users/bharat hey!
*/
int handleClient(Client * cli){
    int r;
    int i, linestart, lineend;
    char* newline;
    int8 cmd[256], folder[256], args[256];
    Callback cb;
    
    // Read more data from socket
    r = (int)read(cli->s, cli->recvbuf + cli->recvlen, 
                  RECV_BUF_SIZE - cli->recvlen - 1);
    
    if(r < 0){
        if(errno == EINTR){
            return 0;  // Interrupted, try again
        }
        perror("read");
        return -1;
    }
    
    if(r == 0){
        // Client disconnected
        // If there's incomplete data, it's lost (policy: discard)
        if(cli->recvlen > 0){
            // Optionally log incomplete command
        }
        return -1;
    }
    
    cli->recvlen += r;
    cli->recvbuf[cli->recvlen] = 0;  // Null terminate for safety
    
    // Process all complete lines in buffer
    linestart = 0;
    while(linestart < cli->recvlen){
        // Look for newline
        newline = NULL;
        for(i = linestart; i < cli->recvlen; i++){
            if(cli->recvbuf[i] == '\n'){
                newline = &cli->recvbuf[i];
                break;
            }
        }
        
        if(!newline){
            // No complete line yet
            break;
        }
        
        lineend = i;
        
        // Check for CRLF and handle it
        if(lineend > linestart && cli->recvbuf[lineend-1] == '\r'){
            cli->recvbuf[lineend-1] = 0;  // Remove CR
            lineend--;
        }
        
        cli->recvbuf[i] = 0;  // Replace LF with null terminator
        
        // Check command length
        int cmdlen = lineend - linestart;
        if(cmdlen > MAX_CMD_LEN - 1){
            sendResponse(cli, "ERROR: command too long (max %d bytes)\n", 
                        MAX_CMD_LEN - 1);
            linestart = i + 1;
            continue;
        }
        
        // Skip empty lines
        if(cmdlen == 0 || cli->recvbuf[linestart] == 0){
            linestart = i + 1;
            continue;
        }
        
        // Parse the command line
        if(parseCommand(&cli->recvbuf[linestart], cmd, folder, args) < 0){
            sendResponse(cli, "ERROR: invalid command format\n");
            linestart = i + 1;
            continue;
        }
        
        // Dispatch to handler
        cb = getcmd(cmd);
        if(!cb){
            sendResponse(cli, "ERROR: unknown command: %s\n", (char*)cmd);
        }
        else{
            cb(cli, folder, args);
        }
        
        // Move to next line
        linestart = i + 1;
    }
    
    // Shift remaining incomplete data to beginning of buffer
    if(linestart > 0 && linestart < cli->recvlen){
        int remaining = cli->recvlen - linestart;
        memmove(cli->recvbuf, cli->recvbuf + linestart, remaining);
        cli->recvlen = remaining;
        cli->recvbuf[cli->recvlen] = 0;
    }
    else if(linestart >= cli->recvlen){
        // All data processed
        cli->recvlen = 0;
        cli->recvbuf[0] = 0;
    }
    
    // Check for buffer overflow (incomplete command too long)
    if(cli->recvlen >= MAX_CMD_LEN){
        sendResponse(cli, "ERROR: command line too long, discarding buffer\n");
        cli->recvlen = 0;
        cli->recvbuf[0] = 0;
    }
    
    return 0;
}

void mainLoop(int s){
    struct sockaddr_in client = {0};
    socklen_t len = sizeof(client);
    int s2;
    char * ip;
    int16 port;
    Client * clientInfo;
    int result;

    s2 = accept(s, (struct sockaddr *)&client, (unsigned int*)&len);
    if(s2 < 0){
        perror("accept");
        return;
    }

    port = (int16)ntohs((int)client.sin_port);
    ip = inet_ntoa(client.sin_addr);

    printf("connection from %s:%d\n", ip, (int)port);
    fflush(stdout);

    clientInfo = (Client*)malloc(sizeof(Client));
    if(!clientInfo){
        perror("malloc");
        close(s2);
        return;
    }
    zero((int8 *)clientInfo, (int16)sizeof(Client));

    clientInfo->s = s2;
    clientInfo->port = port;
    strncpy(clientInfo->ip, ip, 15);
    clientInfo->recvlen = 0;  // Initialize receive buffer
    clientInfo->recvbuf[0] = 0;

    // Send connection greeting
    sendResponse(clientInfo, "100, connected to hDB server \n");

    // Handle client requests until disconnection
    while(1){
        result = handleClient(clientInfo);
        if(result < 0){
            // Client disconnected or read error
            break;
        }
    }

    // Cleanup
    printf("client %s:%d disconnected\n", ip, (int)port);
    fflush(stdout);
    close(s2);
    free(clientInfo);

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