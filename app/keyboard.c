#include "keyboard.h"
#include "event_queue.h"
#include "utils.h"
#include <stdio.h>
#include <stdlib.h>

void *keyboard_thread(void* d){
    call_termios(0); //terminal in raw mode
    int c;
    event ev;
    while((c = getchar()) != 'q'){
        ev.type = EV_TYPE_NUM;
        switch(c){
            case 'g':  //get
                ev.type = EV_GET_VERSION;
                break;
            case 'a':  //abort
                ev.type = EV_ABORT;
                break;
            case 's': //set compute
                ev.type = EV_SET_COMPUTE;
                break; 
            case 'c': //compute
                ev.type = EV_COMPUTE;
                break;
            case 'v':
                ev.type =EV_COMPUTE_PC;
                break;
            case 'b':
                ev.type = EV_COMPUTE_BURST;
                break;
            case 'r':
                ev.type = EV_REFRESH;
                break;
            case 't':
                ev.type = EV_RESET_CHUNK;
                break;
            case 'i':
                ev.type = EV_INC_C_RE;
                break;
            case 'I':
                ev.type = EV_DEC_C_RE;
                break;
            case 'k':
                ev.type = EV_INC_C_IM;
                break;
            case 'K':
                ev.type = EV_DEC_C_IM;
                break;
            case 'z':
                ev.type = EV_ZOOM_IN;
                break;
            case 'x':
                ev.type = EV_ZOOM_OUT;
            default:
                break;
        }
        if(ev.type != EV_TYPE_NUM){
            queue_push(ev);
        }
    }
    set_quit();
    ev.type = EV_QUIT;
    queue_push(ev);
    call_termios(1); //restore terminal settings
    return NULL;
}