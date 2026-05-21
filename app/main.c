#include <stdlib.h>
#include <stdbool.h>
#include <stdio.h>
#include <unistd.h>
#include "event_queue.h"
#include "main.h"
#include "gui.h"
#include "utils.h"
#include "messages.h"
#include "stdlib.h"
#include "computation.h"

static void process_pipe_message(event * const ev);

void *main_thread(void *d){
    my_assert(d != NULL, __func__, __LINE__, __FILE__);
    int pipe_out = *(int*)d;
    message msg;
    uint8_t msg_buf[sizeof(message)];
    int msg_len;
    bool quit = false;
    //init computation, visualization
    computation_init();
    gui_init();
    do{
        event ev = queue_pop();
        msg.type = MSG_NBR;
        switch(ev.type){  //get the type of the message
            case EV_QUIT:
                set_quit();
                debug("Quit received!");
                //set_quit();
                break;
            case EV_GET_VERSION:
                msg.type = MSG_GET_VERSION;
                debug("get version received");
                break;
            case EV_SET_COMPUTE:
                info(set_compute(&msg) ? "Set compute" : "Fail set compute");
                break;
            case EV_COMPUTE:
                enable_comp();
                info( compute(&msg) ? "Compute" : "Fail compute");
                break;
            case EV_COMPUTE_BURST:
                enable_comp();
                info( compute_burst(&msg) ? "Compute" : "Fail compute");
                break;
            case EV_ABORT:
                abort_comp();
                info("aborted");
                msg.type = MSG_ABORT;
                break;
            case EV_RESET_CHUNK:
                reset_chunk();
                info("chunk reset");
                break;
            case EV_PIPE_IN_MESSAGE:
                process_pipe_message(&ev);
                break;
            case EV_REFRESH:
                info("GUI refresh");
                gui_refresh();
                break;
            case EV_INC_C_RE:
                info( "C real incremented");
                increment_c_re();
                break;
            case EV_DEC_C_RE:
                info( "C real decremented");
                decrement_c_re();
                break;
            case EV_INC_C_IM:
                info( "C imaginary incremented");
                increment_c_im();
                break;
            case EV_DEC_C_IM:
                info( "C imaginary decremented");
                decrement_c_im();
                break;
            case EV_COMPUTE_PC:
                info("Computing on pc");
                compute_on_pc();
                break;
            case EV_ZOOM_OUT:
                info( "Zoomed out");
                zoom_out();
                break;
            case EV_ZOOM_IN:
                info( "Zoomed in");
                zoom_in();
                break;
            default:
                break;
        }
        if(msg.type != MSG_NBR){ 
            my_assert(fill_message_buf(&msg, msg_buf, sizeof(message), &msg_len), __func__, __LINE__, __FILE__);
            if(write(pipe_out, msg_buf, msg_len) == msg_len){
                debug("send data to pipe_out");
            }else{
                error("send message failed!");
            }
        }
        quit = is_quit();
    }while(!quit);
    computation_cleanup();
    gui_cleanup();
    //cleanup comp, vis
    return NULL;
}
void process_pipe_message(event * const ev){
    my_assert(ev != NULL && ev->type == EV_PIPE_IN_MESSAGE && ev->data.msg, __func__, __LINE__, __FILE__); 
    ev->type = EV_TYPE_NUM;
    const message *msg = ev->data.msg;
    switch(msg->type){
        case MSG_STARTUP:
            info((const char *)msg->data.startup.message);
            break;
        case MSG_OK:
            gui_refresh();
            info("OK");
            break;    
        case MSG_DONE:
            if(is_done()){
                info("computation done");
            }else if(is_abort()){
                printf("jer");
                info("computation aborted");
            }else{
                event ev = { .type = EV_COMPUTE};
                queue_push(ev);
            }   
            info("msg_done");
            break;
        case MSG_DONE_BURST:
            if(is_done()){
                info("burst computation done");
            }else if(is_abort()){
                info("burst computation aborted");
            }else{
                event ev = { .type = EV_COMPUTE_BURST};
                queue_push(ev);
            }   
            info("msg_done");
            break;
        case MSG_COMPUTE_DATA:
            if(!is_abort()){
                update_data(&(msg->data.compute_data));
            }
            break;
        case MSG_VERSION:
            fprintf(stderr, "INFO: module version %d.%d-p%d\n", msg->data.version.major, msg->data.version.minor, msg->data.version.patch);
            break;
        case MSG_ABORT: //this came from the comp module
            info("Computation aborted!");
            abort_comp();
            break;
        default:
            fprintf(stderr, "Unhandled message type %d\n", msg->type);
            break;
    }
    free(ev->data.msg);
    ev->data.msg = NULL;
}