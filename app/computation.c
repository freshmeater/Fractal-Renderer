#include "computation.h"
#include "utils.h"
#include "complexnum.h"
#include "xwin_sdl.h"
#include <stdlib.h>
#include <stdio.h>
static struct{
    double c_re;
    double c_im;

    int n;

    double range_re_min;
    double range_re_max;
    double range_im_min;
    double range_im_max;

    int grid_w;
    int grid_h;
    
    int cur_x;
    int cur_y;

    double d_re; 
    double d_im;

    int nbr_chunks;
    int cid;
    double chunk_re;
    double chunk_im;

    uint8_t chunk_n_re;
    uint8_t chunk_n_im;

    uint8_t animation_length;
    uint8_t **grids;
    uint8_t *grid;
    bool computing;
    bool abort;
    bool done;
} comp = {
    .c_re = -0.4,
    .c_im = 0.6,

    .n = 60,

    .range_re_min = -1.6,
    .range_re_max = 1.6,
    .range_im_min = -1.1,
    .range_im_max = 1.1,

    .animation_length = 15,
    .grids = NULL,
    .grid = NULL,
    .grid_w = 1600,
    .grid_h = 900,

    .chunk_n_re = 100,
    .chunk_n_im = 60,

    .computing = false,
    .abort = false,
    .done = false


};
void computation_init(void){
    comp.grid = my_malloc(comp.grid_w * comp.grid_h);
    comp.d_re = (comp.range_re_max - comp.range_re_min) / (1. * comp.grid_w);
    comp.d_im = -(comp.range_im_max - comp.range_im_min) / (1. * comp.grid_h);

    comp.nbr_chunks = (comp.grid_w * comp.grid_h) / (comp.chunk_n_re *  comp.chunk_n_im);
}
void zoom_in(void){
    comp.range_im_max/=2;
    comp.range_im_min/=2;
    comp.range_re_max/=2;
    comp.range_re_min/=2;
    comp.d_im/=2;
    comp.d_re/=2;
}
void zoom_out(void){
    comp.range_im_max*=2;
    comp.range_im_min*=2;
    comp.range_re_max*=2;
    comp.range_re_min*=2;
    comp.d_im*=2;
    comp.d_re*=2;
}
void decrement_c_re(void){
    comp.c_re -= 0.1;
}
void increment_c_re(void){
    comp.c_re += 0.1;
}
void decrement_c_im(void){
    comp.c_im -= 0.1;
}
void increment_c_im(void){
    comp.c_im += 0.1;
}
void computation_cleanup(void){
    if(comp.grid){
        free(comp.grid);
    }
    comp.grid = NULL;
}
bool is_computing(void){
    return comp.computing;
}
bool is_done(void){
    return comp.done;
}
bool is_abort(void){
    return comp.abort;
}
void reset_chunk(){
    comp.cid = 0;
}
void abort_comp(void){
    comp.abort = true;
    comp.computing = false;
}
void enable_comp(void){
    comp.abort = false;
}
bool set_compute(message *msg){
    my_assert(msg != NULL, __func__, __LINE__, __FILE__);
    bool ret = !is_computing();
    if(ret){
        msg->type = MSG_SET_COMPUTE;
        msg->data.set_compute.c_re = comp.c_re;
        msg->data.set_compute.c_im = comp.c_im;
        msg->data.set_compute.d_re = comp.d_re;
        msg->data.set_compute.d_im = comp.d_im;
        msg->data.set_compute.n = comp.n;
        comp.done = false;
    }
    return ret;
}
bool compute(message *msg){
    if(is_abort())
        return false;

    if(!is_computing()){ //first chunk
        comp.cid = 0;
        comp.computing = true;
        comp.cur_x = comp.cur_y = 0; //computation of the whole im
        comp.chunk_re = comp.range_re_min; // upper left corner
        comp.chunk_im = comp.range_im_max;  //upper left corn
        msg->type = MSG_COMPUTE;
    }else{ //next chunk
        comp.cid += 1;
        if(comp.cid < comp.nbr_chunks){
            comp.cur_x += comp.chunk_n_re;
            comp.chunk_re += comp.chunk_n_re * comp.d_re;
            if (comp.cur_x >= comp.grid_w){
                comp.chunk_re = comp.range_re_min;
                comp.chunk_im += comp.chunk_n_im * (comp.d_im);
                comp.cur_x = 0;
                comp.cur_y += comp.chunk_n_im;
            }
            msg->type = MSG_COMPUTE;
        }else{ 
            comp.done = true;
            comp.computing = false;
            return false;
        }
    }

    if(comp.computing && msg->type == MSG_COMPUTE){
        msg->data.compute.cid = comp.cid;
        msg->data.compute.re = comp.chunk_re;
        msg->data.compute.im = comp.chunk_im;
        msg->data.compute.n_re = comp.chunk_n_re;
        msg->data.compute.n_im = comp.chunk_n_im;
    }

    return is_computing();
}
bool compute_burst(message *msg) {
    if (is_abort())
        return false;

    if (!is_computing()) { // первый чанк
        comp.cid = 0;
        comp.computing = true;
        comp.cur_x = comp.cur_y = 0;
        comp.chunk_re = comp.range_re_min;
        comp.chunk_im = comp.range_im_max;
        msg->type = MSG_COMPUTE_BURST;
    } else { // следующий чанк
        comp.cid += 1;
        if (comp.cid < comp.nbr_chunks) {
            comp.cur_x += comp.chunk_n_re;
            comp.chunk_re += comp.chunk_n_re * comp.d_re;
            if (comp.cur_x >= comp.grid_w) {
                comp.chunk_re = comp.range_re_min;
                comp.chunk_im += comp.chunk_n_im * (comp.d_im);
                comp.cur_x = 0;
                comp.cur_y += comp.chunk_n_im;
            }
            msg->type = MSG_COMPUTE_BURST;
        } else {
            comp.done = true;
            comp.computing = false;
            return false;
        }
    }

    if (comp.computing && msg->type == MSG_COMPUTE_BURST) {
        msg->data.compute_burst.cid = comp.cid;
        msg->data.compute_burst.re = comp.chunk_re;
        msg->data.compute_burst.im = comp.chunk_im;
        msg->data.compute_burst.n_re = comp.chunk_n_re;
        msg->data.compute_burst.n_im = comp.chunk_n_im;
    }

    return is_computing();
}
void update_image(int w, int h, unsigned char *img){
    my_assert(img && comp.grid && w == comp.grid_w && h == comp.grid_h, __func__, __LINE__, __FILE__);
    for(int i=0; i < w * h; ++i){
        const double t = 1. * comp.grid[i] / (comp.n + 1.0);
        *(img++) = 9 *   (1-t)*t*t*t * 255;
        *(img++) = 15 *  (1-t)*(1-t)*t*t * 255;
        *(img++) = 8.5 * (1-t)*(1-t)*(1-t)*t * 255;
    }
}
void update_data(const msg_compute_data *compute_data){
    my_assert(compute_data != NULL, __func__, __LINE__, __FILE__);
    if(compute_data->cid == comp.cid){
        const int idx = comp.cur_x + compute_data->i_re + (comp.cur_y + compute_data->i_im) * comp.grid_w;
        if( idx >= 0 && idx < (comp.grid_w * comp.grid_h)){
            comp.grid[idx] = compute_data->iter;
        }

        //check if all has been updated
        if ((comp.cid + 1) >= comp.nbr_chunks && (compute_data->i_re + 1) == comp.chunk_n_re && (compute_data->i_im + 1) == comp.chunk_n_im){
            comp.done = true;
            comp.computing = false;
        }
    }else{
        warn("Received chunk with unexpected chunk id (cid)");
    }
}
complex_t computate_next_pc(complex_t num, complex_t c){
    return complex_add(complex_mul(num,num),c);
}
uint8_t julius_steps_pc(complex_t num, complex_t c, int n){
    
    for(int i = 1; i <= n; i++){
        num = computate_next_pc(num,c);
        if(modul(num) >= 2)
            return i;   
    }
    return n;
}
void compute_on_pc(){
    unsigned char *img = malloc(3 * comp.grid_w * comp.grid_h);
    int n;
    if (!img) {
        fprintf(stderr, "ERROR: Allocation failed\n");
        return;
    }
    for(int i = 0;i < comp.grid_w;i++)
        for(int j = 0; j < comp.grid_h;j++){
            double z_re = comp.range_re_min + i * comp.d_re;
            double z_im = comp.range_im_max + j * comp.d_im;
            complex_t c = complex_init(comp.c_re,comp.c_im);
            complex_t z = complex_init(z_re,z_im);
            n = julius_steps_pc(z,c,comp.n);

            float t = (float)n / comp.n;
            int r = 9 * (1 - t) * t * t * t * 255;
            int g = 15 * (1 - t) * (1 - t) * t * t * 255;
            int b = 8.5 * (1 - t) * (1 - t) * (1 - t) * t * 255;

            if (n == comp.n) r = g = b = 0;

            int idx = 3 * (j * comp.grid_w + i);
            img[idx]     = r;
            img[idx + 1] = g;
            img[idx + 2] = b;
        }
    xwin_redraw(comp.grid_w, comp.grid_h, img);
    free(img);
}
void update_data_burst(const msg_compute_data_burst *burst_data) {
    my_assert(burst_data != NULL, __func__, __LINE__, __FILE__);
    if (burst_data->cid == comp.cid) {
        int count = 0;
        for (int j = 0; j < comp.chunk_n_im; ++j) {
            for (int i = 0; i < comp.chunk_n_re; ++i) {
                if (count >= burst_data->length) break;

                const int idx = (comp.cur_x + i) + (comp.cur_y + j) * comp.grid_w;
                if (idx >= 0 && idx < (comp.grid_w * comp.grid_h)) {
                    comp.grid[idx] = burst_data->iters[count];
                }
                count++;
            }
        }

        // Проверяем, всё ли было обновлено
        if ((comp.cid + 1) >= comp.nbr_chunks) {
            comp.done = true;
            comp.computing = false;
        }

    } else {
        warn("Received burst chunk with unexpected chunk id (cid)");
    }
}

void get_grid_size(int *w, int *h){
    *w = comp.grid_w;
    *h = comp.grid_h;
}