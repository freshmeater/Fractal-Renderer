/*
 * Filename: event_queue.h
 * Date:     2017/04/15 12:41
 * Author:   Jan Faigl
 */

#ifndef __EVENT_QUEUE_H__
#define __EVENT_QUEUE_H__

#include "messages.h"
#include <pthread.h>
#include <stdlib.h>
typedef enum {
   EV_NUCLEO,
   EV_KEYBOARD,
   EV_NUM
} event_source;

typedef enum {
   EV_COMPUTE, // request compute on nucleo with particular 
   EV_COMPUTE_BURST,
   EV_COMPUTE_PC,
   EV_RESET_CHUNK, //reset the chunk id
   EV_ABORT,
   EV_GET_VERSION,
   EV_THREAD_EXIT,
   EV_QUIT,
   EV_SERIAL,
   EV_SET_COMPUTE,
   EV_COMPUTE_CPU,
   EV_CLEAR_BUFFER,
   EV_REFRESH,
   EV_TYPE_NUM,
   EV_TYPE_SET_C,
   EV_PIPE_IN_MESSAGE,
   EV_INC_C_RE,
   EV_DEC_C_RE,
   EV_INC_C_IM,
   EV_DEC_C_IM,
   EV_ZOOM_IN,
   EV_ZOOM_OUT
} event_type;

typedef struct {
   int param;
} event_keyboard;

typedef struct {
   message *msg;
} event_serial;

typedef struct {
   event_source source;
   event_type type;
   union {
      int param;
      message *msg;
   } data;
} event;

void queue_init(void);
void queue_cleanup(void);

event queue_pop(void);

void queue_push(event ev);

void set_quit();
bool is_quit();
#endif

/* end of event_queue.h */
