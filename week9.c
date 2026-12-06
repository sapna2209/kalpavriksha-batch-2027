#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#define MAX_NAME 50
#define MAX_LINE 100
#define MAX_COUNT 100
#define MAX_NUMBER 1000000
#define HASH_SIZE 31
#define TICK_SECONDS 1

typedef enum{NEW=0,READY=1,RUNNING=2,WAITING=3,TERMINATED=4}State;

typedef struct PCB PCB;
struct PCB{
    char name[MAX_NAME];
    int pid,burstTime,ioStart,ioDuration;
    int cpuDone,ioRemaining,completionTime,killed;
    State state;
    PCB *next;
    PCB *hashNext;
};

typedef struct Queue{
    PCB *head,*tail;
}Queue;

typedef struct KillEvent{
    int pid,time;
}KillEvent;

typedef struct Scheduler{
    PCB *hashMap[HASH_SIZE];
    Queue ready,waiting,terminated;
    PCB *running;
    int clock,totalProcesses,terminatedCount;
}Scheduler;

int readInteger(int min,int max);
int readLine(char *line);
int isNameChar(char ch);
int isLineEnd(char *position);
int parseName(char **position,char *name);
int parseNumber(char **position,int *value);
int parseProcessLine(char *line,char *name,int *pid,int *burst,int *ioStart,int *ioDuration);
int parseKillLine(char *line,int *pid,int *time);
void initScheduler(Scheduler *s);
int hashFunction(int pid);
void insertIntoHashMap(Scheduler *s,PCB *p);
PCB *findProcess(Scheduler *s,int pid);
void removeFromHashMap(Scheduler *s,int pid);
void enqueue(Queue *q,PCB *p);
PCB *dequeue(Queue *q);
int removeFromQueue(Queue *q,PCB *target);
PCB *removeSmallestPid(Queue *q);
PCB *createProcess(char *name,int pid,int burst,int ioStart,int ioDuration);
void loadProcesses(Scheduler *s,int count);
void loadKillEvents(Scheduler *s,KillEvent *kills,int count);
void terminateProcess(Scheduler *s,PCB *p,int time);
void applyKills(Scheduler *s,KillEvent *kills,int killCount);
void startProcess(Scheduler *s);
void updateWaiting(Scheduler *s);
void checkRunning(Scheduler *s,PCB *p);
void runTick(Scheduler *s);
void runScheduler(Scheduler *s,KillEvent *kills,int killCount);
void displayResults(Scheduler *s);

int main(void){
    Scheduler scheduler;
    KillEvent kills[MAX_COUNT];
    int processCount,killCount;
    initScheduler(&scheduler);
    printf("Enter number of processes (1-%d): ",MAX_COUNT);
    processCount=readInteger(1,MAX_COUNT);
    loadProcesses(&scheduler,processCount);
    printf("Enter number of kill events (0-%d): ",MAX_COUNT);
    killCount=readInteger(0,MAX_COUNT);
    loadKillEvents(&scheduler,kills,killCount);
    runScheduler(&scheduler,kills,killCount);
    displayResults(&scheduler);
    return 0;
}

int readInteger(int min,int max){
    int i,number,valid,ch;
    while(1){
        i=0;number=0;valid=1;
        ch=getchar();
        while(ch!='\n'&&ch!=EOF){
            if(ch>='0'&&ch<='9'&&number<=max){
                number=number*10+(ch-'0');
                i++;
            }
            else{
                valid=0;
            }
            ch=getchar();
        }
        if(valid&&i>0&&number>=min&&number<=max){
            return number;
        }
        if(ch==EOF){
            printf("\nInput ended.\n");
            exit(1);
        }
        printf("Invalid input. Enter a number between %d and %d: ",min,max);
    }
}

int readLine(char *line){
    int ch;
    if(fgets(line,MAX_LINE,stdin)==NULL){
        return 0;
    }
    if(strchr(line,'\n')==NULL){
        ch=getchar();
        if(ch!=EOF){
            while(ch!='\n'&&ch!=EOF){
                ch=getchar();
            }
            line[0]='\0';
        }
    }
    return 1;
}

int isNameChar(char ch){
    return (ch>='a'&&ch<='z')||(ch>='A'&&ch<='Z')||(ch>='0'&&ch<='9')||ch=='_';
}

int isLineEnd(char *position){
    while(*position==' '||*position=='\t'){
        position++;
    }
    return *position=='\n'||*position=='\0';
}

int parseName(char **position,char *name){
    char *p=*position;
    int i=0;
    while(*p==' '||*p=='\t'){
        p++;
    }
    while(*p!=' '&&*p!='\t'&&*p!='\n'&&*p!='\0'){
        if(!isNameChar(*p)||i>=MAX_NAME-1){
            return 0;
        }
        name[i]=*p;
        i++;
        p++;
    }
    name[i]='\0';
    if(i==0){
        return 0;
    }
    *position=p;
    return 1;
}

int parseNumber(char **position,int *value){
    char *p=*position;
    int number=0,digits=0;
    while(*p==' '||*p=='\t'){
        p++;
    }
    while(*p>='0'&&*p<='9'){
        number=number*10+(*p-'0');
        if(number>MAX_NUMBER){
            return 0;
        }
        digits++;
        p++;
    }
    if(digits==0||(*p!=' '&&*p!='\t'&&*p!='\n'&&*p!='\0')){
        return 0;
    }
    *value=number;
    *position=p;
    return 1;
}

int parseProcessLine(char *line,char *name,int *pid,int *burst,int *ioStart,int *ioDuration){
    char *position=line;
    if(!parseName(&position,name)){
        return 0;
    }
    if(!parseNumber(&position,pid)||!parseNumber(&position,burst)||!parseNumber(&position,ioStart)||!parseNumber(&position,ioDuration)){
        return 0;
    }
    if(!isLineEnd(position)||*pid<1||*burst<1){
        return 0;
    }
    if(*ioStart==0&&*ioDuration==0){
        return 1;
    }
    if(*ioStart<1||*ioStart>=*burst||*ioDuration<1){
        return 0;
    }
    return 1;
}

int parseKillLine(char *line,int *pid,int *time){
    char *position=line,keyword[MAX_NAME];
    if(!parseName(&position,keyword)||strcmp(keyword,"KILL")!=0){
        return 0;
    }
    if(!parseNumber(&position,pid)||!parseNumber(&position,time)||!isLineEnd(position)){
        return 0;
    }
    return *pid>0;
}

void initScheduler(Scheduler *s){
    int i;
    for(i=0;i<HASH_SIZE;i++){
        s->hashMap[i]=NULL;
    }
    s->ready.head=s->ready.tail=NULL;
    s->waiting.head=s->waiting.tail=NULL;
    s->terminated.head=s->terminated.tail=NULL;
    s->running=NULL;
    s->clock=0;
    s->totalProcesses=0;
    s->terminatedCount=0;
}

int hashFunction(int pid){
    return pid%HASH_SIZE;
}

void insertIntoHashMap(Scheduler *s,PCB *p){
    int index=hashFunction(p->pid);
    p->hashNext=s->hashMap[index];
    s->hashMap[index]=p;
}

PCB *findProcess(Scheduler *s,int pid){
    PCB *current=s->hashMap[hashFunction(pid)];
    while(current!=NULL){
        if(current->pid==pid){
            return current;
        }
        current=current->hashNext;
    }
    return NULL;
}

void removeFromHashMap(Scheduler *s,int pid){
    int index=hashFunction(pid);
    PCB *current=s->hashMap[index],*previous=NULL;
    while(current!=NULL){
        if(current->pid==pid){
            if(previous==NULL){
                s->hashMap[index]=current->hashNext;
            }
            else{
                previous->hashNext=current->hashNext;
            }
            return;
        }
        previous=current;
        current=current->hashNext;
    }
}

void enqueue(Queue *q,PCB *p){
    p->next=NULL;
    if(q->tail==NULL){
        q->head=q->tail=p;
    }
    else{
        q->tail->next=p;
        q->tail=p;
    }
}

PCB *dequeue(Queue *q){
    PCB *p=q->head;
    if(p==NULL){
        return NULL;
    }
    q->head=p->next;
    if(q->head==NULL){
        q->tail=NULL;
    }
    p->next=NULL;
    return p;
}

int removeFromQueue(Queue *q,PCB *target){
    PCB *current=q->head,*previous=NULL;
    while(current!=NULL){
        if(current==target){
            if(previous==NULL){
                q->head=current->next;
            }
            else{
                previous->next=current->next;
            }
            if(q->tail==current){
                q->tail=previous;
            }
            current->next=NULL;
            return 1;
        }
        previous=current;
        current=current->next;
    }
    return 0;
}

PCB *removeSmallestPid(Queue *q){
    PCB *current=q->head,*smallest=q->head;
    while(current!=NULL){
        if(current->pid<smallest->pid){
            smallest=current;
        }
        current=current->next;
    }
    removeFromQueue(q,smallest);
    return smallest;
}

PCB *createProcess(char *name,int pid,int burst,int ioStart,int ioDuration){
    PCB *p=(PCB *)malloc(sizeof(PCB));
    if(p==NULL){
        printf("Memory allocation failed.\n");
        exit(1);
    }
    strcpy(p->name,name);
    p->pid=pid;
    p->burstTime=burst;
    p->ioStart=ioStart;
    p->ioDuration=ioDuration;
    p->cpuDone=0;
    p->ioRemaining=0;
    p->completionTime=0;
    p->killed=0;
    p->state=NEW;
    p->next=NULL;
    p->hashNext=NULL;
    return p;
}

void loadProcesses(Scheduler *s,int count){
    char line[MAX_LINE],name[MAX_NAME];
    int loaded=0,pid,burst,ioStart,ioDuration;
    PCB *p;
    printf("Enter <name> <pid> <burst_time> <io_start> <io_duration> (use 0 0 for no I/O):\n");
    while(loaded<count){
        if(!readLine(line)){
            printf("Input ended early.\n");
            exit(1);
        }
        if(!parseProcessLine(line,name,&pid,&burst,&ioStart,&ioDuration)){
            printf("Invalid process details. Enter again:\n");
        }
        else if(findProcess(s,pid)!=NULL){
            printf("PID %d already exists. Enter again:\n",pid);
        }
        else{
            p=createProcess(name,pid,burst,ioStart,ioDuration);
            p->state=READY;
            insertIntoHashMap(s,p);
            enqueue(&s->ready,p);
            loaded++;
        }
    }
    s->totalProcesses=count;
}

void loadKillEvents(Scheduler *s,KillEvent *kills,int count){
    char line[MAX_LINE];
    int loaded=0,pid,time;
    if(count>0){
        printf("Enter kill events as KILL <pid> <kill_time>:\n");
    }
    while(loaded<count){
        if(!readLine(line)){
            printf("Input ended early.\n");
            exit(1);
        }
        if(!parseKillLine(line,&pid,&time)){
            printf("Invalid kill event. Enter again:\n");
        }
        else if(findProcess(s,pid)==NULL){
            printf("PID %d does not exist. Enter again:\n",pid);
        }
        else{
            kills[loaded].pid=pid;
            kills[loaded].time=time;
            loaded++;
        }
    }
}

void terminateProcess(Scheduler *s,PCB *p,int time){
    p->state=TERMINATED;
    p->completionTime=time;
    enqueue(&s->terminated,p);
    s->terminatedCount++;
}

void applyKills(Scheduler *s,KillEvent *kills,int killCount){
    int i;
    PCB *p;
    for(i=0;i<killCount;i++){
        if(kills[i].time!=s->clock){
            continue;
        }
        p=findProcess(s,kills[i].pid);
        if(p==NULL||p->state==TERMINATED){
            continue;
        }
        if(p->state==RUNNING){
            s->running=NULL;
        }
        else if(p->state==READY){
            removeFromQueue(&s->ready,p);
        }
        else{
            removeFromQueue(&s->waiting,p);
        }
        p->killed=1;
        terminateProcess(s,p,s->clock);
        printf("Time %d : %s (PID %d) killed\n",s->clock,p->name,p->pid);
    }
}

void startProcess(Scheduler *s){
    if(s->running==NULL&&s->ready.head!=NULL){
        s->running=dequeue(&s->ready);
        s->running->state=RUNNING;
    }
}

void updateWaiting(Scheduler *s){
    PCB *current=s->waiting.head,*following;
    while(current!=NULL){
        following=current->next;
        current->ioRemaining--;
        if(current->ioRemaining==0){
            removeFromQueue(&s->waiting,current);
            current->state=READY;
            enqueue(&s->ready,current);
            printf("Time %d : %s (PID %d) I/O completed, moved to Ready\n",s->clock+1,current->name,current->pid);
        }
        current=following;
    }
}

void checkRunning(Scheduler *s,PCB *p){
    if(p->cpuDone==p->burstTime){
        s->running=NULL;
        terminateProcess(s,p,s->clock+1);
        printf("Time %d : %s (PID %d) terminated\n",s->clock+1,p->name,p->pid);
    }
    else if(p->ioDuration>0&&p->cpuDone==p->ioStart){
        s->running=NULL;
        p->state=WAITING;
        p->ioRemaining=p->ioDuration;
        enqueue(&s->waiting,p);
        printf("Time %d : %s (PID %d) started I/O, moved to Waiting\n",s->clock+1,p->name,p->pid);
    }
}

void runTick(Scheduler *s){
    PCB *p;
    startProcess(s);
    p=s->running;
    if(p==NULL){
        printf("Time %d-%d : CPU idle\n",s->clock,s->clock+1);
    }
    else{
        p->cpuDone++;
        printf("Time %d-%d : %s (PID %d) running\n",s->clock,s->clock+1,p->name,p->pid);
    }
    updateWaiting(s);
    if(p!=NULL){
        checkRunning(s,p);
    }
    sleep(TICK_SECONDS);
    s->clock++;
}

void runScheduler(Scheduler *s,KillEvent *kills,int killCount){
    printf("\n----- Execution Timeline -----\n");
    while(s->terminatedCount<s->totalProcesses){
        applyKills(s,kills,killCount);
        if(s->terminatedCount==s->totalProcesses){
            break;
        }
        runTick(s);
    }
}

void displayResults(Scheduler *s){
    PCB *p;
    printf("\n%-6s %-12s %-5s %-5s %-14s %-11s %-8s\n","PID","Name","CPU","IO","Status","Turnaround","Waiting");
    while(s->terminated.head!=NULL){
        p=removeSmallestPid(&s->terminated);
        if(p->killed){
            printf("%-6d %-12s %-5d %-5d KILLED at %-4d %-11s %-8s\n",p->pid,p->name,p->burstTime,p->ioDuration,p->completionTime,"-","-");
        }
        else{
            printf("%-6d %-12s %-5d %-5d %-14s %-11d %-8d\n",p->pid,p->name,p->burstTime,p->ioDuration,"OK",p->completionTime,p->completionTime-p->burstTime);
        }
        removeFromHashMap(s,p->pid);
        free(p);
    }
}