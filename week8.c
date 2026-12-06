#include <stdio.h>
#include <stdlib.h>

#define MIN_CAPACITY 1
#define MAX_CAPACITY 1000
#define HASH_SIZE 1009
#define MAX_DATA 101
#define MAX_COMMAND 20
#define MAX_NUMBER_DIGITS 9

typedef struct Node Node;
typedef struct HashEntry HashEntry;
typedef struct LRUCache LRUCache;

struct Node{
    int key;
    char data[MAX_DATA];
    Node *prev;
    Node *next;
};

struct HashEntry{
    int key;
    Node *node;
    HashEntry *next;
};

struct LRUCache{
    int capacity;
    int size;
    Node *head;
    Node *tail;
    HashEntry *table[HASH_SIZE];
};

int isWhitespace(int ch);
int skipBlanks(void);
int readInteger(int *number);
int readWord(char *word,int limit,int sameLine);
int isSameString(char *first,char *second);
void copyString(char *destination,char *source);
int hashFunction(int key);
LRUCache *createCache(int capacity);
Node *createNode(int key,char *data);
Node *findNode(LRUCache *cache,int key);
int insertHash(LRUCache *cache,Node *node);
void removeHash(LRUCache *cache,int key);
void removeFromList(LRUCache *cache,Node *node);
void addToFront(LRUCache *cache,Node *node);
void evictLeastRecentlyUsed(LRUCache *cache);
char *get(LRUCache *cache,int key);
void put(LRUCache *cache,int key,char *data);
void freeCache(LRUCache *cache);
void processCommands(LRUCache **cache);

int main(void){
    LRUCache *cache=NULL;
    processCommands(&cache);
    freeCache(cache);
    return 0;
}

int isWhitespace(int ch){
    return ch==' '||ch=='\n'||ch=='\t'||ch=='\r';
}

int skipBlanks(void){
    int ch=getchar();
    while(ch==' '||ch=='\t'||ch=='\r'){
        ch=getchar();
    }
    return ch;
}

int readInteger(int *number){
    int ch,sign=1,digits=0,valid=1;
    *number=0;
    ch=skipBlanks();
    if(ch=='\n'||ch==EOF){
        if(ch=='\n'){
            ungetc(ch,stdin);
        }
        return 0;
    }
    if(ch=='-'){
        sign=-1;
        ch=getchar();
    }
    while(ch>='0'&&ch<='9'){
        if(digits<MAX_NUMBER_DIGITS){
            *number=*number*10+(ch-'0');
        }
        else{
            valid=0;
        }
        digits++;
        ch=getchar();
    }
    if(ch!=EOF&&!isWhitespace(ch)){
        valid=0;
        while(ch!=EOF&&!isWhitespace(ch)){
            ch=getchar();
        }
    }
    if(ch!=EOF){
        ungetc(ch,stdin);
    }
    *number=*number*sign;
    return valid&&digits>0;
}

int readWord(char *word,int limit,int sameLine){
    int i=0,ch,tooLong=0;
    if(sameLine){
        ch=skipBlanks();
    }
    else{
        ch=getchar();
        while(isWhitespace(ch)){
            ch=getchar();
        }
    }
    if(ch==EOF){
        return 0;
    }
    if(ch=='\n'){
        ungetc(ch,stdin);
        word[0]='\0';
        return 0;
    }
    while(ch!=EOF&&!isWhitespace(ch)){
        if(i<limit-1){
            word[i++]=ch;
        }
        else{
            tooLong=1;
        }
        ch=getchar();
    }
    if(ch!=EOF){
        ungetc(ch,stdin);
    }
    word[i]='\0';
    if(tooLong){
        return -1;
    }
    return 1;
}

int isSameString(char *first,char *second){
    int i=0;
    while(first[i]!='\0'&&second[i]!='\0'){
        if(first[i]!=second[i]){
            return 0;
        }
        i++;
    }
    return first[i]==second[i];
}

void copyString(char *destination,char *source){
    int i=0;
    while(source[i]!='\0'&&i<MAX_DATA-1){
        destination[i]=source[i];
        i++;
    }
    destination[i]='\0';
}

int hashFunction(int key){
    return ((key%HASH_SIZE)+HASH_SIZE)%HASH_SIZE;
}

LRUCache *createCache(int capacity){
    int i;
    LRUCache *cache=(LRUCache *)malloc(sizeof(LRUCache));
    if(cache==NULL){
        return NULL;
    }
    cache->capacity=capacity;
    cache->size=0;
    cache->head=NULL;
    cache->tail=NULL;
    for(i=0;i<HASH_SIZE;i++){
        cache->table[i]=NULL;
    }
    return cache;
}

Node *createNode(int key,char *data){
    Node *node=(Node *)malloc(sizeof(Node));
    if(node==NULL){
        return NULL;
    }
    node->key=key;
    copyString(node->data,data);
    node->prev=NULL;
    node->next=NULL;
    return node;
}

Node *findNode(LRUCache *cache,int key){
    HashEntry *entry=cache->table[hashFunction(key)];
    while(entry!=NULL){
        if(entry->key==key){
            return entry->node;
        }
        entry=entry->next;
    }
    return NULL;
}

int insertHash(LRUCache *cache,Node *node){
    int index=hashFunction(node->key);
    HashEntry *entry=(HashEntry *)malloc(sizeof(HashEntry));
    if(entry==NULL){
        return 0;
    }
    entry->key=node->key;
    entry->node=node;
    entry->next=cache->table[index];
    cache->table[index]=entry;
    return 1;
}

void removeHash(LRUCache *cache,int key){
    int index=hashFunction(key);
    HashEntry *current=cache->table[index],*previous=NULL;
    while(current!=NULL){
        if(current->key==key){
            if(previous==NULL){
                cache->table[index]=current->next;
            }
            else{
                previous->next=current->next;
            }
            free(current);
            return;
        }
        previous=current;
        current=current->next;
    }
}

void removeFromList(LRUCache *cache,Node *node){
    if(node->prev!=NULL){
        node->prev->next=node->next;
    }
    else{
        cache->head=node->next;
    }
    if(node->next!=NULL){
        node->next->prev=node->prev;
    }
    else{
        cache->tail=node->prev;
    }
    node->prev=NULL;
    node->next=NULL;
}

void addToFront(LRUCache *cache,Node *node){
    node->prev=NULL;
    node->next=cache->head;
    if(cache->head!=NULL){
        cache->head->prev=node;
    }
    else{
        cache->tail=node;
    }
    cache->head=node;
}

void evictLeastRecentlyUsed(LRUCache *cache){
    Node *last=cache->tail;
    if(last==NULL){
        return;
    }
    removeHash(cache,last->key);
    removeFromList(cache,last);
    free(last);
    cache->size--;
}

char *get(LRUCache *cache,int key){
    Node *node=findNode(cache,key);
    if(node==NULL){
        return NULL;
    }
    removeFromList(cache,node);
    addToFront(cache,node);
    return node->data;
}

void put(LRUCache *cache,int key,char *data){
    Node *node=findNode(cache,key);
    if(node!=NULL){
        copyString(node->data,data);
        removeFromList(cache,node);
        addToFront(cache,node);
        return;
    }
    node=createNode(key,data);
    if(node==NULL){
        printf("Memory allocation failed\n");
        return;
    }
    if(!insertHash(cache,node)){
        free(node);
        printf("Memory allocation failed\n");
        return;
    }
    if(cache->size==cache->capacity){
        evictLeastRecentlyUsed(cache);
    }
    addToFront(cache,node);
    cache->size++;
}

void freeCache(LRUCache *cache){
    int i;
    Node *current,*next;
    HashEntry *entry,*nextEntry;
    if(cache==NULL){
        return;
    }
    current=cache->head;
    while(current!=NULL){
        next=current->next;
        free(current);
        current=next;
    }
    for(i=0;i<HASH_SIZE;i++){
        entry=cache->table[i];
        while(entry!=NULL){
            nextEntry=entry->next;
            free(entry);
            entry=nextEntry;
        }
    }
    free(cache);
}

void processCommands(LRUCache **cache){
    char command[MAX_COMMAND],data[MAX_DATA],*value;
    int key,capacity,status,keyStatus,dataStatus,ch;
    LRUCache *newCache;
    status=readWord(command,MAX_COMMAND,0);
    while(status!=0){
        if(status==-1){
            printf("Invalid command\n");
        }
        else if(isSameString(command,"exit")){
            break;
        }
        else if(isSameString(command,"createCache")){
            if(!readInteger(&capacity)||capacity<MIN_CAPACITY||capacity>MAX_CAPACITY){
                printf("Invalid capacity\n");
            }
            else{
                newCache=createCache(capacity);
                if(newCache==NULL){
                    printf("Memory allocation failed\n");
                }
                else{
                    freeCache(*cache);
                    *cache=newCache;
                }
            }
        }
        else if(isSameString(command,"put")){
            keyStatus=readInteger(&key);
            dataStatus=readWord(data,MAX_DATA,1);
            if(!keyStatus||dataStatus!=1){
                printf("Invalid input\n");
            }
            else if(*cache==NULL){
                printf("Create cache first\n");
            }
            else{
                put(*cache,key,data);
            }
        }
        else if(isSameString(command,"get")){
            if(!readInteger(&key)){
                printf("Invalid input\n");
            }
            else if(*cache==NULL){
                printf("Create cache first\n");
            }
            else{
                value=get(*cache,key);
                if(value==NULL){
                    printf("NULL\n");
                }
                else{
                    printf("%s\n",value);
                }
            }
        }
        else{
            printf("Invalid command\n");
        }
        ch=getchar();
        while(ch!='\n'&&ch!=EOF){
            ch=getchar();
        }
        status=readWord(command,MAX_COMMAND,0);
    }
}
