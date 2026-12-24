// tree.h

#define _GNU_SOURCE  // allows to use additional GNU specific funstions like casestrstr, which isn't included in standard c
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<assert.h>
#include<errno.h>
#include<fcntl.h>
#include<sys/time.h>
#include<sys/wait.h>
#include<sys/resource.h>


#define TagRoot     1  // 0001
#define TagNode     2  // 0010
#define TagLeaf     4  // 0100

#define findLast(x)     findLastLinear(x)
#define findLeaf(x,y)   findLeafLinear(x,y)
#define findNode(x)     findNodeLinear(x)
#define lookup(x,y)     lookupLinear(x,y)

typedef void* Nullptr;  // nullptr is a reserved keyword in C23, please compile with C17
Nullptr nullptr = 0;

#define NoError     0
#define ExampleFile "./wl.txt"
#define ExampleFile2 "./wl_30k.txt"

#define reterr(x) \
    errno = (x);  \
    return nullptr;
#define Print(x)                                 \
        zero(buf, 256);                          \
        strncpy((char *)buf, (char *)(x), 255);  \
        size = (int16)strlen((char*) buf);       \
        if(size){                                \
            write(fd, (char*)buf, size);         \
        }

typedef unsigned int int32;
typedef unsigned short int int16;
typedef unsigned char int8;
typedef unsigned char Tag;

struct s_node{
    struct s_node * upLink;
    struct s_node * leftLink;
    struct s_leaf * rightLink;
    int8 path[256];
    Tag tag;  // to figure out what this exactly is

};
typedef struct s_node Node;

struct s_leaf{
    union u_tree * leftLink;  // it's left can either be a Node or another Leaf
    struct s_leaf * rightLink;
    int8 key[256];
    int8 * value;
    int16 size; // size of value
    Tag tag;
};
typedef struct s_leaf Leaf;

union u_tree{
    Node n;
    Leaf l;
};
typedef union u_tree Tree;

void zero(int8 *, int16);
int8 * indent(int8);
Node * createNode(Node *, int8 *);
Leaf * createLeaf(Node *, int8 *, int8 *, int16);
void printTree(int, Tree *);
Leaf * findLastLinear(Node *);
Node * findNodeLinear(int8 *);
Leaf * findLeafLinear(int8 *, int8 *);
int8 * lookupLinear(int8 *, int8 *);
int8 * exampleDuplicate(int8 *);
Tree * exampleTree(void);
int8 * examplePath(int8);
int32 exampleLeaves(void);
int32 exampleSearches(int8 *);
int main(int, char **);


/*
    CPU time (user mode) consumed by the process
    30k Random Searches: AVG(1.03 sec, 1.00 sec, 1.02 sec, 1.05 sec, 1.02 sec, 1.03 sec, 1.03 sec, 1.00 sec, 1.00 sec, 1.03 sec) = 1.02 sec
    1k Random Searches: AVG(0.04 sec, 0.0345 sec, 0.0353 sec, 0.0338 sec, 0.0320 sec, 0.0424 sec, 0.0313 sec, 0.0413 sec, 0.0310 sec, 0.0315 sec) = 35.31 ms
    Each average is calculated over 10 runs.
*/