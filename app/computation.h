
#include "messages.h"
#include <stdbool.h>
#include <stddef.h>

void computation_init(void);
void zoom_in(void);
void zoom_out(void);
void decrement_c_re(void);
void increment_c_re(void);
void decrement_c_im(void);
void increment_c_im(void);
 
void computation_cleanup(void);

void get_grid_size(int *w, int *h);
bool is_computing(void);
bool is_done(void);

bool is_abort(void);
void reset_chunk(void);
void abort_comp(void);
void enable_comp(void);

bool set_compute(message *msg);
bool compute(message *msg);
bool compute_burst(message *msg);
void compute_on_pc();
void update_image(int w, int h, unsigned char *img);
void update_data(const msg_compute_data *compute_data);
void update_data_burst(const msg_compute_data_burst *burst_data);