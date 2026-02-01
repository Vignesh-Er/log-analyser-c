#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <regex.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <time.h>

#define QSIZE 4096
#define MAX_LINE 1024

// -------- Queue --------
char* queue[QSIZE];
int front=0,rear=0,count=0;
int done=0;

pthread_mutex_t qmut=PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t not_empty=PTHREAD_COND_INITIALIZER;
pthread_cond_t not_full=PTHREAD_COND_INITIALIZER;

// -------- Counters --------
long err=0,warn=0,info=0,match=0;
pthread_mutex_t cmut=PTHREAD_MUTEX_INITIALIZER;

// -------- Config --------
char keyword[128]="";
regex_t regex;
int use_regex=0;
int json=0;

// -------- Enqueue --------
void enqueue(char* s){
    pthread_mutex_lock(&qmut);
    while(count==QSIZE)
        pthread_cond_wait(&not_full,&qmut);

    queue[rear]=s;
    rear=(rear+1)%QSIZE;
    count++;

    pthread_cond_signal(&not_empty);
    pthread_mutex_unlock(&qmut);
}

// -------- Dequeue --------
char* dequeue(){
    pthread_mutex_lock(&qmut);

    while(count==0 && !done)
        pthread_cond_wait(&not_empty,&qmut);

    if(count==0 && done){
        pthread_mutex_unlock(&qmut);
        return NULL;
    }

    char* s=queue[front];
    front=(front+1)%QSIZE;
    count--;

    pthread_cond_signal(&not_full);
    pthread_mutex_unlock(&qmut);
    return s;
}

// -------- Worker --------
void* worker(void* arg){
    while(1){
        char* line=dequeue();
        if(!line) break;

        int e=0,w=0,i=0,m=0;

        if(strstr(line,"ERROR")) e++;
        if(strstr(line,"WARNING")) w++;
        if(strstr(line,"INFO")) i++;

        if(strlen(keyword)>0 && strstr(line,keyword))
            m++;

        if(use_regex){
            if(regexec(&regex,line,0,NULL,0)==0)
                m++;
        }

        pthread_mutex_lock(&cmut);
        err+=e; warn+=w; info+=i; match+=m;
        pthread_mutex_unlock(&cmut);

        free(line);
    }
    return NULL;
}

// -------- Arg Parsing --------
void parse_args(int argc,char* argv[],
                char* file,int* threads){

    for(int i=1;i<argc;i++){
        if(strcmp(argv[i],"-f")==0 && i+1<argc)
            strcpy(file,argv[++i]);

        else if(strcmp(argv[i],"-t")==0 && i+1<argc)
            *threads=atoi(argv[++i]);

        else if(strcmp(argv[i],"-k")==0 && i+1<argc)
            strcpy(keyword,argv[++i]);

        else if(strcmp(argv[i],"-r")==0 && i+1<argc){
            if(regcomp(&regex,argv[++i],
                       REG_EXTENDED|REG_NOSUB)==0)
                use_regex=1;
        }

        else if(strcmp(argv[i],"-j")==0)
            json=1;
    }
}

// -------- Main --------
int main(int argc,char* argv[]){

    char file[128]="";
    int threads=sysconf(_SC_NPROCESSORS_ONLN);

    parse_args(argc,argv,file,&threads);

    if(strlen(file)==0){
        printf("Usage: -f file [-t threads] [-k keyword] [-r regex] [-j]\n");
        return 1;
    }

    int fd=open(file,O_RDONLY);
    if(fd<0){ perror("open"); return 1; }

    struct stat st;
    if(fstat(fd,&st)<0){ perror("stat"); return 1; }

    size_t size=st.st_size;
    if(size==0){
        printf("Empty file\n");
        return 0;
    }

    char* data=mmap(NULL,size,PROT_READ,
                    MAP_PRIVATE,fd,0);

    if(data==MAP_FAILED){
        perror("mmap");
        return 1;
    }

    pthread_t tid[threads];

    for(int i=0;i<threads;i++)
        pthread_create(&tid[i],NULL,worker,NULL);

    clock_t start=clock();

    // -------- Producer --------
    char line[MAX_LINE];
    int idx=0;

    for(size_t i=0;i<size;i++){
        char c=data[i];

        if(c=='\n'){
            line[idx]='\0';
            enqueue(strdup(line));
            idx=0;
        }
        else if(idx<MAX_LINE-1){
            line[idx++]=c;
        }
    }

    // Last line (no newline)
    if(idx>0){
        line[idx]='\0';
        enqueue(strdup(line));
    }

    pthread_mutex_lock(&qmut);
    done=1;
    pthread_cond_broadcast(&not_empty);
    pthread_mutex_unlock(&qmut);

    for(int i=0;i<threads;i++)
        pthread_join(tid[i],NULL);

    clock_t end=clock();

    if(json){
        printf("{\n");
        printf(" \"ERROR\": %ld,\n",err);
        printf(" \"WARNING\": %ld,\n",warn);
        printf(" \"INFO\": %ld,\n",info);
        printf(" \"MATCHES\": %ld\n",match);
        printf("}\n");
    } else {
        printf("ERROR:%ld WARNING:%ld INFO:%ld MATCH:%ld\n",
               err,warn,info,match);
    }

    printf("Time: %.4f sec\n",
           (double)(end-start)/CLOCKS_PER_SEC);

    if(use_regex) regfree(&regex);
    munmap(data,size);
    close(fd);

    return 0;
}

