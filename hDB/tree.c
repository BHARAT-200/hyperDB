    // tree.c
    #include "tree.h"


    // root node
    Tree root = {
        .n = {
            .tag = (TagRoot | TagNode),  // it's both root and a node
            .upLink = (Node*)&root,  // since it's a root, it points to itself
            .leftLink = 0,
            .rightLink = 0,
            .path = "/"
        }
    };


    // Utils

    void zero(int8 * str, int16 size){
        for(int16 n=0; n<size; str[n] = 0, n++);
    }

    int8 * indent(int8 n){
        static int8 buf[256];  // with static, the buf stays allocated for the entire program life
        zero(buf, 256);
        int16 i; int8 * p;

        if(n < 1){ return (int8*)""; }
        assert(n < 125);

        for(i=0, p=buf; i<n; i++, p+=2){
            strncpy((char*)p, "  ", 2);
        }

        return buf;
    }


    // tree operations

    Node * createNode(Node * parent, int8 * path){  // create a node
        assert(parent);
        errno = NoError;

        //create node
        int16 size = sizeof(Node);
        Node * n = (Node *)malloc((int)size);
        if(!n) { return nullptr; }
        zero((int8*)n, size);

        parent->leftLink = n;  // parent points to n

        // init n
        n->tag = TagNode;
        n->upLink = parent;
        n->leftLink = 0;
        n->rightLink = 0;
        strncpy((char*)n->path, (char*)path, 255);

        return n;
    }

    Leaf * createLeaf(Node * parent, int8 * key, int8 * value, int16 count){  // create a leaf and attach at last of a node
        assert(parent);
        Leaf * l, * new;
        int16 size = sizeof(Leaf);
        new = (Leaf*)malloc(size);
        assert(new);
        zero((int8*)new, size);

        l = findLast(parent);
        if(!l){  // directly connected
            parent->rightLink = new;
        }
        else{
            l->rightLink = new;
        }

        // init new
        new->tag = TagLeaf;
        new->leftLink = (!l)? (Tree*)parent: (Tree*) l;
        strncpy((char*)new->key, (char*)key, 127);
        new->value = (int8 *)malloc(count + 1);  // +1 for NULL terminator
        assert(new->value);
        zero(new->value, count + 1);
        strncpy((char*)new->value, (char*)value, count);
        new->size = count;

        return new;
    }

    void printTree(int fd, Tree * _root){  // Print the tree in a good looking manner
        int8 indentation;
        int8 buf[256];
        int16 size;
        Node * n; Leaf * l;

        indentation = 0;
        for(n = (Node *)_root; n; n = n->leftLink){
            Print(indent(indentation++));
            Print(n->path);
            Print("\n");
            if(n->rightLink){
                for(l = n->rightLink; l; l = l->rightLink){
                    Print(indent(indentation));
                    Print(n->path);
                    Print("/");
                    Print(l->key);
                    Print(" -> '");
                    write(fd, (char*)l->value, (int)l->size);
                    Print("'\n");
                }
            }
        }

        return;
    }

    Leaf * findLastLinear(Node * parent){
        assert(parent);
        Leaf * l;

        errno = NoError;
        if(!parent->rightLink){  return (Leaf*)0;  }

        for(l = (Leaf*)parent->rightLink; l->rightLink; l = l->rightLink);

        assert(l);
        return l;
    }


    // search/find operations

    Node * findNodeLinear(int8 * path){
        Node * p, * ret;
        ret = (Node*)0;

        for(ret = (Node*)0, p = (Node*)&root; p; p = p->leftLink){
            if(!strcmp((char*)p->path, (char*)path)){
                ret = p;
                break;
            }
        }

        return ret;
    }

    Leaf * findLeafLinear(int8 * path, int8 * key){
        Node * n;
        Leaf * l, * ret;
        ret = (Leaf*)0;

        n = findNode(path);
        if(!n){
            return (Leaf*)0;
        }

        for(ret = (Leaf*)0, l = n->rightLink; l; l = l->rightLink){
            if(!strcmp((char*)l->key, (char*)key)){
                ret = l;
                break;
            }
        }

        return ret;
    }

    int8 * lookupLinear(int8 * path, int8 * key){
        Leaf * p;
        p = findLeafLinear(path, key);

        return (p) ? p->value: (int8*)0;
    }


    // Example tree

    int8 * exampleDuplicate(int8 * str){
        int16 n, x;
        static int8 buf[256];  // moving it from local stack to BSS memory section so entire program can access it
        
        zero(buf, 256);
        strncpy((char*)buf, (char*)str, 255);

        n = (int16)strlen((char*)buf);
        x = n * 2;

        if(x > 254){ return buf; }

        memmove((char*)buf + n, (char*)buf, n + 1);

        return buf;
    }

    Tree * exampleTree(){  // create a chain of nodes from /a to /z
        int8 c;
        int8 path[256];
        Node * n, * p;

        zero(path, 256);
        n = (Node*)&root;

        for(c = 'a'; c <= 'z'; c++){
            zero(path, 256);  // clear path buffer for the next node, begin path with '/', append the character
            path[0] = '/';
            path[1] = c;

            p = n;  // store current node as the parent, create next node and advance
            n = createNode(p, path);
            assert(n);
        }
        return (Tree*)&root;
    }

    int8 * examplePath(int8 path){
        int32 x;
        static int8 buf[256];
        int8 c;
        zero(buf, 256);

        for(c = 'a'; c <= path; c++){
            x = (int32)strlen((char*)buf);
            *(buf + x++) = '/';
            *(buf + x) = c;
        }

        return buf;
    }

    int32 exampleLeaves(){
        FILE * fd;
        int8 * path, * val;
        int8 buf[256];
        int32 y;
        Node * n;

        fd = fopen(ExampleFile, "r");
        assert(fd);

        zero(buf, 256);
        y = 0;

        while(fgets((char*)buf, 256, fd)){  // read one line (one word) from the file
            buf[strcspn((char*)buf, "\r\n")] = 0;  // remove trailing newline or carriage return

            if(!buf[0]){  // skip empty lines
                zero(buf, 256);
                continue;
            }

            path = examplePath(buf[0]);  // generate the node path using the word's first character & find corresponding node
            n = findNode(path);

            if(!n){  // skip the word if its corresponding node doesn't exist
                zero(buf, 256);
                continue;
            }

            val = exampleDuplicate(buf);
            createLeaf(n, buf, val, (int16)strlen((char*)val));
            y++;
            zero(buf, 256);
        }

        fclose(fd);
        return y;
    }

    int main(){
        Tree * example;
        int32 x;
        int8 * p;

        example = exampleTree();
        x = exampleLeaves();
        printf("Done(%d)\n", x);
        (void)x;

        // p = lookup((int8*)"/a", (int8*)"azure");
        // p ? printf("\n\n\n'%s'\n\n\n", p), fflush(stdout): printf("\n\n\nNO\n\n\n");
        printTree(1, example);

        return 0;
    }


    // For testing functions
    // int main(){
    //     Node * n, * n2, * n3, * n4, * n5;
    //     int8 * key, * value;
    //     int16 size;
    //     int8 * test;

    //     key = (int8*) "Bharat";
    //     value = (int8*) "100";
    //     size = (int16)strlen((char*)value);

    //     n = createNode((Node*)&root.n, (int8 *)"/users");     assert(n);
    //     n2 = createNode(n, (int8 *)"/users/login");     assert(n2);

    //     // printf("%p\t%p", (void*)n, (void*)n2);
    //     // printf("%p\t%p", (void*)n, (void*)n2);

    //     Leaf * l1 = createLeaf(n2, key, value, size);     assert(l1);
    //     key = (int8*) "Mehek";
    //     value = (int8*) "101";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l2 = createLeaf(n2, key, value, size);     assert(l2);

    //     printTree(1, &root);

    //     n3 = createNode(n2, (int8 *)"/users/main");      assert(n3);
    //     Leaf * l3 = createLeaf(n3, key, value, size);     assert(l3);
    //     printf("\n\nNEW TREE AFTER CHANGES\n\n");

    //     printTree(1, &root);

    //     // add more leaves to users/main
    //     key = (int8*) "Bharat2";
    //     value = (int8*) "102";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l4 = createLeaf(n3, key, value, size);     assert(l4);
    //     key = (int8*) "Bharat2";
    //     value = (int8*) "103";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l5 = createLeaf(n3, key, value, size);     assert(l5);

    //     // add another node
    //     n4 = createNode(n3, (int8 *)"/users/main/settings");     assert(n4);
    //     key = (int8*) "theme";
    //     value = (int8*) "dark";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l6 = createLeaf(n4, key, value, size);     assert(l6);
    //     key = (int8*) "notifications";
    //     value = (int8*) "enabled";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l7 = createLeaf(n4, key, value, size);     assert(l7);

    //     // add one more node
    //     n5 = createNode(n4, (int8 *)"/users/main/settings/security");     assert(n5);
    //     key = (int8*) "password";
    //     value = (int8*) "protected";
    //     size = (int16)strlen((char*)value);

    //     Leaf * l8 = createLeaf(n5, key, value, size);     assert(l8);

    //     printf("\n\nTREE AFTER MORE INSERTIONS\n\n");
    //     printTree(1, &root);
    //     // printf("%p", findNode((int8*)"/users/main"));  // findNode working
    //     test = lookup((int8*)"/users/login", (int8*)"Bharat");
    //     if(test){
    //         printf("%s\n", test);
    //     }else{
    //         printf("NO\n");
    //     }
    //     return 0;

    // }