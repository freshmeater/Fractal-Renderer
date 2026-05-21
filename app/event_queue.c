/*
Here is implemented a basic circular buffer

*/
#include "stdbool.h"
#include "event_queue.h"

#ifndef QUEUE_CAPACITY
#define QUEUE_CAPACITY 32
#endif
typedef struct{  //static "global" variable
    event queue[QUEUE_CAPACITY];
    int in;
    int out;

    pthread_mutex_t mtx;
    pthread_cond_t cond;

    bool quit;
     
} queue;
static queue q = { .in = 0, .out = 0 };

void set_quit(){
    pthread_mutex_lock(&(q.mtx)); //locking
    q.quit = true;
    pthread_mutex_unlock(&(q.mtx)); //unlocking
}
bool is_quit(){
    bool quit = false;
    pthread_mutex_lock(&(q.mtx)); //locking
    quit = q.quit;
    pthread_mutex_unlock(&(q.mtx)); //unlocking
    return quit;
}
void queue_init(void){
    pthread_mutex_init(&q.mtx, NULL);
    pthread_cond_init(&q.cond, NULL);
}
void queue_cleanup(void){
    while(q.in != q.out){ //something is in the buffer
        event ev = queue_pop();
        if(ev.data.msg != NULL){ 
            free(ev.data.msg);  //delete it
        }
    }
}
event queue_pop(void){
    event ev = { .type = EV_TYPE_NUM};
    pthread_mutex_lock(&(q.mtx)); //locking
    while(!q.quit && q.in == q.out){ //wait until someone pushes message
        pthread_cond_wait(&(q.cond), &(q.mtx));
    }
    if( q.in != q.out){ //if the data is not quit
        ev = q.queue[q.out]; //read the data
        q.out = (q.out+1) % QUEUE_CAPACITY; //increase the floating index
        pthread_cond_broadcast(&(q.cond));
    }

    pthread_mutex_unlock(&(q.mtx)); //unlocking
    return ev;
}
void queue_push(event ev){
    pthread_mutex_lock(&(q.mtx)); //locking bcs its critical section of code
    while((q.in +1)%QUEUE_CAPACITY == q.out){
        pthread_cond_wait(&(q.cond), &(q.mtx));
    }
    q.queue[q.in] = ev;
    q.in = (q.in +1)%QUEUE_CAPACITY;
    pthread_cond_broadcast(&(q.cond));
    pthread_mutex_unlock(&(q.mtx)); //unlocking
}