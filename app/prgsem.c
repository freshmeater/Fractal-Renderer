#include <stdlib.h>
#include <stdio.h>
#include <pthread.h>

#include "event_queue.h"
#include "main.h"
#include "keyboard.h"
#include "utils.h"
#include "prg_io_nonblock.h"
#include "gui.h"

#ifndef IO_READ_TIMEOUT_MS
#define IO_READ_TIMEOUT_MS 100
#endif

void *read_pipe_thread(void*);


int main(int argc, char *argv[]){
    const char *fname_pipe_in = argc > 1 ? argv[1] : "/tmp/computational_module.out";
    const char *fname_pipe_out = argc > 2 ? argv[2] : "/tmp/computational_module.in";
    int pipe_in = io_open_read(fname_pipe_in); //create pipes
    int pipe_out = io_open_write(fname_pipe_out);
    my_assert(pipe_in != -1 && pipe_out != -1, __func__, __LINE__,__FILE__); //print where i couldnt make the pipe

    enum { KEYBOARD_THRD, READ_PIPE_THRD, MAIN_THRD, WIN_THRD, NUM_THREADS};
    void *(*thrd_functions[])(void*) = { keyboard_thread, read_pipe_thread, main_thread, gui_win_thread};
    const char *thrd_names[] = { "Keyboard", "ReadPipe", "Main", "GuiWin"};
    pthread_t threads[NUM_THREADS];
    void *thread_data[NUM_THREADS] = {};
    thread_data[READ_PIPE_THRD] =  &pipe_in;
    thread_data[MAIN_THRD] =  &pipe_out;
    for(int i =0; i < NUM_THREADS; ++i){
        int r = pthread_create(&threads[i], NULL, thrd_functions[i], thread_data[i]);
        printf("Create thread '%s' %s\r\n", thrd_names[i], r == 0 ? "OK" : "FAIL");
    }
    for(int i =0; i < NUM_THREADS; ++i){
        int *ex;
        printf("Call join to the thread %s\r\n", thrd_names[i]);
        int r = pthread_join(threads[i], (void*)&ex);
        printf("Joining the thread %s has been %s\r\n",thrd_names[i], ( r == 0 ? "OK" : "FAIL"));
    }

    io_close(pipe_in);
    io_close(pipe_out);

    return EXIT_SUCCESS;
}


void *read_pipe_thread(void* d){
    my_assert(d != NULL, __func__, __LINE__, __FILE__);
    int pipe_in = *(int*)d; //remake the void* to int* and dereference it
    fprintf(stderr, "Read pipe thread start!\n");
    bool end = false;
    
    uint8_t msg_buf[sizeof(message)]; //make buffer for incoming message
    int i = 0;  //index of the buf
    int len = 0;  //length of the message
    
    unsigned char c;
    while(io_getc_timeout(pipe_in, IO_READ_TIMEOUT_MS, &c) > 0){}  //clean the pipe from trash
    while(!end){
        int r = io_getc_timeout(pipe_in, IO_READ_TIMEOUT_MS, &c);
        if(r > 0){  //I read something
            if(i == 0){ //the first index
                len = 0;
                if(get_message_size(c, &len)) { //try to guess the length of the message
                    msg_buf[i++] = c;
                }else{          // if it doesnt work
                    printf("charakter %c, delka %d\n", c, get_message_size(c, &len));
                    fprintf(stderr, "ERROR: Unknown message type 0x%x\n", c);
                }
            }else{ //read remaining bytes of the message
                msg_buf[i++] = c;
            }
            //one byte has been successfully read
            if(len > 0 && i == len){
                message *msg = my_malloc(sizeof(message));//creating message from buffer
                if (parse_message_buf(msg_buf, len, msg)){
                    event ev = { .type = EV_PIPE_IN_MESSAGE};
                    ev.data.msg = msg;
                    queue_push(ev);
                }else{
                    fprintf(stderr, "ERROR: Cannot parse message type %d!\n", msg_buf[0]);
                    free(msg);
                }
                i = len = 0;
            }

        }else if(r == 0){ //timeout
            //error("hit timeout");

        }else{          //error
            fprintf(stderr, "ERROR: reading from pipe\n");
            set_quit();
            event ev = { .type = EV_QUIT};
            queue_push(ev);
        }
        end = is_quit(); //gets set by keyboard thread
    }

    fprintf(stderr, "Read pipe thread finish!\n");

    return NULL;
}