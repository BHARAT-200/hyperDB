// htable.c
#include"htable.h"

void zero(int8 * str, int16 size){
    for(int16 n=0; n<size; str[n] = 0, n++);
}

int16 ExampleGenhashes(int8 * infile, int8* outfile){
    int16 n = 0, size;
    FILE *in;
    int out;
    Hash h;
    int8 buf[128];
    zero(buf, 128);

    in = fopen((char *)infile ,"r");
    out = open((char *)outfile, O_WRONLY|O_CREAT|O_TRUNC, 0644);

    assert(in && out != -1);
    while(fgets((char *)buf, 127, in)){
        size = (int16)strlen((char *)buf);
        if(size < 1){
            zero(buf, 128);
            continue;
        }
        if(size && buf[size-1] == '\n') buf[--size] = 0;
        if(size && buf[size-1] == '\r') buf[--size] = 0;
        h = hash(buf, size);
        dprintf(out, "0x%.05x %s\n", (unsigned int)h.hash, buf);
        n++;
        zero(buf, 128);
    }

    close(out);
    fclose(in);
    return n;
}


// "hash" -> 21 bit int
Hash hashNaive(int8 *input, int16 size){  // string -> [char] -> [int] -> Hex num
    Hash hash;
    int16 x;
    int8 *p;

    hash.hash = 0;
    for(p=input, x=0; x<size; p++, x++){
        hash.hash += *p;    
    } 

    return hash;
}

int main(int argc, char *argv[]) {
    int8 *infile, *outfile;
    int16 x;

    if(argc < 3){
        fprintf(stderr, "Usage: %s INFILE OUTFILE\n", *argv);
        return -1;
    }

    infile = (int8 *)argv[1];
    outfile = (int8 *)argv[2];
    printf("Generating hashes ... ");
    fflush(stdout);

    x = ExampleGenhashes(infile, outfile);
    printf("%d\n", x);

    return 0;
}