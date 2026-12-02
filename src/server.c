#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <signal.h>
#include <pthread.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <sys/time.h>
#define WORKERS 4
#define QUEUE 64
static int queue[QUEUE], head, count;
static pthread_mutex_t lock=PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t ready=PTHREAD_COND_INITIALIZER;
static void send_all(int fd,const char *p,size_t n){while(n){ssize_t k=send(fd,p,n,0);if(k<0&&errno==EINTR)continue;if(k<=0)return;p+=k;n-=(size_t)k;}}
static void reply(int fd,const char *status,const char *type,const char *body,size_t n,int head_only){char h[512];int k=snprintf(h,sizeof h,"HTTP/1.1 %s\r\nContent-Type: %s\r\nContent-Length: %zu\r\nConnection: close\r\nX-Content-Type-Options: nosniff\r\n\r\n",status,type,n);send_all(fd,h,(size_t)k);if(!head_only)send_all(fd,body,n);}
static void serve(int fd){char b[8193],method[16],path[1024],version[16],extra;size_t n=0;struct timeval tv={3,0};setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&tv,sizeof tv);setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&tv,sizeof tv);b[0]=0;while(!strstr(b,"\r\n\r\n")&&n<sizeof b-1){ssize_t k=recv(fd,b+n,sizeof b-1-n,0);if(k<=0)return;n+=(size_t)k;b[n]=0;}if(!strstr(b,"\r\n\r\n")){reply(fd,"431 Request Header Fields Too Large","text/plain","Too large",9,0);return;}char *end=strstr(b,"\r\n");*end=0;if(sscanf(b,"%15s %1023s %15s %c",method,path,version,&extra)!=3||(strcmp(version,"HTTP/1.1")&&strcmp(version,"HTTP/1.0"))){reply(fd,"400 Bad Request","text/plain","Bad request",11,0);return;}int h=!strcmp(method,"HEAD");if(strcmp(method,"GET")&&!h){reply(fd,"405 Method Not Allowed","text/plain","Method not allowed",18,0);return;}if(!strcmp(path,"/health")){reply(fd,"200 OK","application/json","{\"status\":\"ok\"}",15,h);return;}if(strcmp(path,"/")&&strcmp(path,"/index.html")){reply(fd,"404 Not Found","text/plain","Not found",9,h);return;}FILE *f=fopen("public/index.html","rb");if(!f){reply(fd,"500 Internal Server Error","text/plain","Missing file",12,h);return;}char page[16384];size_t len=fread(page,1,sizeof page,f);int bad=ferror(f)||!feof(f);fclose(f);if(bad){reply(fd,"500 Internal Server Error","text/plain","File error",10,h);return;}reply(fd,"200 OK","text/html; charset=utf-8",page,len,h);}
static void *worker(void *unused){(void)unused;for(;;){pthread_mutex_lock(&lock);while(!count)pthread_cond_wait(&ready,&lock);int fd=queue[head];head=(head+1)%QUEUE;count--;pthread_mutex_unlock(&lock);serve(fd);close(fd);}return NULL;}
int main(int argc,char **argv){char *end;long port=argc>1?strtol(argv[1],&end,10):8080;if((argc>1&&*end)||port<1||port>65535)return 1;signal(SIGPIPE,SIG_IGN);int s=socket(AF_INET,SOCK_STREAM,0),yes=1;if(s<0)return 1;setsockopt(s,SOL_SOCKET,SO_REUSEADDR,&yes,sizeof yes);struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons((unsigned short)port);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);if(bind(s,(struct sockaddr*)&a,sizeof a)||listen(s,64)){perror("listen");return 1;}pthread_t t;for(int i=0;i<WORKERS;i++)if(pthread_create(&t,NULL,worker,NULL))return 1;printf("Listening on 127.0.0.1:%ld\n",port);fflush(stdout);for(;;){int fd=accept(s,NULL,NULL);if(fd<0){if(errno==EINTR)continue;perror("accept");return 1;}pthread_mutex_lock(&lock);if(count==QUEUE){pthread_mutex_unlock(&lock);close(fd);continue;}queue[(head+count)%QUEUE]=fd;count++;pthread_cond_signal(&ready);pthread_mutex_unlock(&lock);}}
