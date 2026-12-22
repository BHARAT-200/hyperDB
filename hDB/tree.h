// tree.h

#define _GNU_SOURCE  // allows to use additional GNU specific funstions like casestrstr, which isn't included in standard c
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<assert.h>
#include<errno.h>


#define TagRoot     1  // 0001
#define TagNode     2  // 0010
#define TagLeaf     4  // 0100

#define findLast(x)     findLastLinear(x)

typedef void* Nullptr;  // nullptr is a reserved keyword in C23, please compile with C17
Nullptr nullptr = 0;
#define NoError     0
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
Leaf * findLastLinear(Node *);
Node * createNode(Node *, int8 *);
Leaf * createLeaf(Node *, int8 *, int8 *, int16);
void printTree(int, Tree *);
int main(void);