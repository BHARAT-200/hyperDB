// htable.h
#define _GNU_SOURCE  // allows to use additional GNU specific funstions like casestrstr, which isn't included in standard c
#include<stdio.h>
#include<unistd.h>
#include<stdlib.h>
#include<string.h>
#include<assert.h>
#include<errno.h>
#include<stdbool.h>
#include<fcntl.h>


typedef unsigned int int32;
typedef unsigned short int int16;
typedef unsigned char int8;

#define hash(x,y) hashNaive(x,y)

struct sHash{
    unsigned int hash: 21;  // 2^21 = 2097152 -> 2097152/1024 = 2048(Only 2 mb of overhead)
};
typedef struct sHash Hash;

void zero(int8 *, int16);
int16 ExampleGenhashes(int8 *, int8*);
Hash hashNaive(int8 *, int16);
int main(int, char **);
