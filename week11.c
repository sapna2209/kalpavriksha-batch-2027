#include<stdio.h>
#include<stdlib.h>
#include<pthread.h>

#define MAX_ELEMENTS 100000
#define MAX_THREADS 10
#define MAX_CAPACITY 1000
#define MAX_VALUE 2147483647

typedef struct Buffer Buffer;
typedef struct ProducerTask ProducerTask;
typedef struct ConsumerTask ConsumerTask;

struct Buffer{
    int *data;
    int capacity;
    int front;
    int rear;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t notFull;
    pthread_cond_t notEmpty;
};

struct ProducerTask{
    int *values;
    int size;
};

struct ConsumerTask{
    int size;
    int consumed;
    long long sum;
};
Buffer buffer;

int validateInput(int n,int p,int c,int s);
int parseNumber(char *text,int *value);
int readNumber(int *value);
int initializeBuffer(int capacity);
void insert(int value);
int removeElement(void);
void *produce(void *arg);
void *consume(void *arg);
void destroyBuffer(void);
int getShare(int total,int parts,int index);
void runThreads(int *values,int n,int p,int c);

int validateInput(int n,int p,int c,int s){
    return n>0&&n<=MAX_ELEMENTS&&p>0&&p<=MAX_THREADS&&c>0&&c<=MAX_THREADS&&s>0&&s<=MAX_CAPACITY;
}

int parseNumber(char *text,int *value){
    int i=0,number=0,digit;

    if(text[0]=='\0'){
        return 0;
    }

    while(text[i]!='\0'){
        if(text[i]<'0'||text[i]>'9'){
            return 0;
        }

        digit=text[i]-'0';

        if(number>(MAX_VALUE-digit)/10){
            return 0;
        }

        number=number*10+digit;
        i++;
    }

    if(number==0){
        return 0;
    }

    *value=number;
    return 1;
}

int readNumber(int *value){
    char word[32];

    if(scanf("%31s",word)!=1){
        return 0;
    }

    return parseNumber(word,value);
}

int main(void){
    int n,p,c,s,i;
    int *values;

    if(!readNumber(&n)||!readNumber(&p)||!readNumber(&c)||!readNumber(&s)){
        printf("Error: Invalid input.\n");
        return 1;
    }

    if(!validateInput(n,p,c,s)){
        printf("Error: Invalid input.\n");
        return 1;
    }

    values=malloc(n*sizeof(int));

    if(values==NULL){
        printf("Error: Memory allocation failed.\n");
        return 1;
    }

    for(i=0;i<n;i++){
        if(!readNumber(&values[i])){
            printf("Error: Invalid input.\n");
            free(values);
            return 1;
        }
    }
    if(!initializeBuffer(s)){
        printf("Error: Buffer initialization failed.\n");
        free(values);
        return 1;
    }
    runThreads(values,n,p,c);
    destroyBuffer();
    free(values);

    return 0;
}
int initializeBuffer(int capacity){
    buffer.data=malloc(capacity*sizeof(int));

    if(buffer.data==NULL)
        return 0;

    buffer.capacity=capacity;
    buffer.front=0;
    buffer.rear=0;
    buffer.count=0;

    if(pthread_mutex_init(&buffer.mutex,NULL)!=0){
        free(buffer.data);
        return 0;
    }

    if(pthread_cond_init(&buffer.notFull,NULL)!=0){
        pthread_mutex_destroy(&buffer.mutex);
        free(buffer.data);
        return 0;
    }

    if(pthread_cond_init(&buffer.notEmpty,NULL)!=0){
        pthread_cond_destroy(&buffer.notFull);
        pthread_mutex_destroy(&buffer.mutex);
        free(buffer.data);
        return 0;
    }

    return 1;
}

void insert(int value){
    pthread_mutex_lock(&buffer.mutex);

    while(buffer.count==buffer.capacity){
        pthread_cond_wait(&buffer.notFull,&buffer.mutex);
    }

    buffer.data[buffer.rear]=value;
    buffer.rear=(buffer.rear+1)%buffer.capacity;
    buffer.count++;

    pthread_cond_signal(&buffer.notEmpty);

    pthread_mutex_unlock(&buffer.mutex);
}

int removeElement(void){
    int value;

    pthread_mutex_lock(&buffer.mutex);

    while(buffer.count==0){
        pthread_cond_wait(&buffer.notEmpty,&buffer.mutex);
    }

    value=buffer.data[buffer.front];
    buffer.front=(buffer.front+1)%buffer.capacity;
    buffer.count--;

    pthread_cond_signal(&buffer.notFull);

    pthread_mutex_unlock(&buffer.mutex);

    return value;
}

void *produce(void *arg){
    ProducerTask *task=(ProducerTask *)arg;
    int i;

    for(i=0;i<task->size;i++){
        insert(task->values[i]);
    }

    return NULL;
}

void *consume(void *arg){
    ConsumerTask *task=(ConsumerTask *)arg;
    int i;

    for(i=0;i<task->size;i++){
        task->sum+=removeElement();
        task->consumed++;
    }

    return NULL;
}

void destroyBuffer(void){
    pthread_cond_destroy(&buffer.notEmpty);
    pthread_cond_destroy(&buffer.notFull);
    pthread_mutex_destroy(&buffer.mutex);

    free(buffer.data);
}

int getShare(int total,int parts,int index){
    int share=total/parts;

    if(index<total%parts){
        share++;
    }

    return share;
}

void runThreads(int *values,int n,int p,int c){
    pthread_t producers[MAX_THREADS];
    pthread_t consumers[MAX_THREADS];

    ProducerTask producerTasks[MAX_THREADS];
    ConsumerTask consumerTasks[MAX_THREADS];

    int i,start=0,consumed=0;
    long long sum=0;

    for(i=0;i<p;i++){
        producerTasks[i].values=values+start;
        producerTasks[i].size=getShare(n,p,i);

        start+=producerTasks[i].size;

        if(pthread_create(&producers[i],NULL,produce,&producerTasks[i])!=0){
            printf("Error: Thread creation failed.\n");
            exit(1);
        }
    }
    for(i=0;i<c;i++){
        consumerTasks[i].size=getShare(n,c,i);
        consumerTasks[i].consumed=0;
        consumerTasks[i].sum=0;

        if(pthread_create(&consumers[i],NULL,consume,&consumerTasks[i])!=0){
            printf("Error: Thread creation failed.\n");
            exit(1);
        }
    }
    
    for(i=0;i<p;i++){
        pthread_join(producers[i],NULL);
    }

    for(i=0;i<c;i++){
        pthread_join(consumers[i],NULL);

        consumed+=consumerTasks[i].consumed;
        sum+=consumerTasks[i].sum;
    }

    printf("Total elements consumed: %d\n",consumed);
    printf("Sum of elements: %lld\n",sum);
}