#include <stddef.h>
#include <stdlib.h>
#include <stdbool.h>
#include "gui.h"
#include "xwin_sdl.h"
#include "utils.h"
#include "computation.h"
#include "SDL.h"
#include "event_queue.h"


#ifndef SDL_EVENT_POLL_WAIT_MS
#define SDL_EVENT_POLL_WAIT_MS 10
#endif
static struct{
    int w;
    int h;

    unsigned char *img;
} gui = { .img = NULL
};


void gui_init(){
    get_grid_size(&gui.w, &gui.h);
    gui.img = my_malloc(gui.w * gui.h * 3); //allocating mem for image (width height, 3 colors per pixel)
    my_assert( xwin_init(gui.w, gui.h) == 0, __func__, __LINE__, __FILE__);

}
void gui_cleanup(){
    if(gui.img){
        free(gui.img);
        gui.img = NULL;
    }
    xwin_close();
}
void gui_refresh(){
    if(gui.img){
        update_image(gui.w, gui.h, gui.img);
        xwin_redraw(gui.w, gui.h, gui.img);
    }
}
void *gui_win_thread(void *d){
    info("Gui win thread start");
    bool quit = false;
    SDL_Event event_sdl;
    event ev;
    while(!quit){
        ev.type = EV_TYPE_NUM;
        if(SDL_PollEvent(&event_sdl)){
            if(event_sdl.type == SDL_KEYDOWN){
                //info("key down");
                switch(event_sdl.key.keysym.sym){
                    case SDLK_q:
                        ev.type = EV_QUIT;
                        info("quit");
                        break;
                    case SDLK_t:
                        ev.type = EV_RESET_CHUNK;
                        break;
                    case SDLK_s:
                        ev.type = EV_SET_COMPUTE;
                        break;
                    case SDLK_a:
                        ev.type = EV_ABORT;
                        break;
                    case SDLK_c:
                        ev.type = EV_COMPUTE;
                        break;
                    case SDLK_b:
                        ev.type = EV_COMPUTE_BURST;
                        break;
                    case SDLK_r:
                        ev.type = EV_REFRESH;
                        break;
                    case SDLK_i:
                        ev.type = EV_INC_C_RE;
                        break;
                    case SDLK_o:
                        ev.type = EV_DEC_C_RE;
                        break;
                    case SDLK_k:
                        ev.type = EV_INC_C_IM;
                        break;
                    case SDLK_l:
                        ev.type = EV_DEC_C_IM;
                        break;
                    case SDLK_z:
                        ev.type = EV_ZOOM_IN;
                        break;
                    case SDLK_x:
                        ev.type = EV_ZOOM_OUT;
                    default:
                    break;
                }
            }else if(event_sdl.type == SDL_KEYUP){
                //info("key up");
            }else if(event_sdl.type == SDL_MOUSEMOTION){
                //info("mouse motion");
            }else{

            }//end SDL_PollEvent
        }
        if(ev.type != EV_TYPE_NUM){
            queue_push(ev);
        }
        SDL_Delay(SDL_EVENT_POLL_WAIT_MS);  
        quit = is_quit();
    }
    return NULL;
}