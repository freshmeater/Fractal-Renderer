#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <stdbool.h>
#include <string.h>

#include "utils.h"
#include "prg_io_nonblock.h"
#include "messages.h"
#include "complexnum.h"

#define STARTUP_MESSAGE_LEN 9
#define STARTUP_MESSAGE {'K','R','Y','V','E','M','Y','K','!'}
#define IO_READ_TIMEOUT_MS 100

double x_step = 0.02;
double y_step = 0.02;
double c_re = -0.4;
double c_im = 0.6;
uint8_t n = 10;

complex_t computate_next(complex_t num, complex_t c){
    return complex_add(complex_mul(num,num),c);
}
uint8_t julius_steps(complex_t num, complex_t c, int n){
    for(int i = 1; i <= n; i++){
        num = computate_next(num,c);
        if(modul(num) >= 2)
            return i;   
    }
    return n;
}
msg_compute_data generate_msg_data(uint8_t chunk,uint8_t x, uint8_t y, uint8_t iterations){
    return (msg_compute_data){
        .cid = chunk,
        .i_re = x,
        .i_im = y,
        .iter = iterations
    };
}

msg_compute_data_burst generate_msg_data_burst(uint8_t chunk,uint8_t n_total, uint8_t *iterations){
    return (msg_compute_data_burst){
    .cid = chunk,
    .length = n_total,
    .iters = iterations,
    };
}

message read_from_pipe(int pipe_in) {
    uint8_t buffer[sizeof(message)];
    int total_read = 0;
    int expected_size = sizeof(message); 
    message msg;

    while (true) {
        unsigned char byte;
        int r = io_getc_timeout(pipe_in, IO_READ_TIMEOUT_MS, &byte);
        if (r <= 0) {
            continue; 
        }

        buffer[total_read++] = byte;

        if (total_read >= 2) {
            
            bool ok = get_message_size(buffer[0], &expected_size);
            my_assert(ok, __func__, __LINE__, __FILE__);
        }

        if (total_read == expected_size) {
            bool ok = parse_message_buf(buffer, total_read, &msg);
            my_assert(ok, __func__, __LINE__, __FILE__);
            return msg;
        }

        my_assert(total_read < (int)sizeof(message), __func__, __LINE__, __FILE__);
    }
}
void write_to_pipe(message msg, int pipe_out){
    uint8_t msg_buf[sizeof(message)];
    int msg_len;
    my_assert(fill_message_buf(&msg, msg_buf, sizeof(message), &msg_len), __func__, __LINE__, __FILE__);
    if(write(pipe_out, msg_buf, msg_len) == msg_len){
        printf("message sent\n");
    }else{
        error("send message failed!\n");
    }
}
void compute_all(msg_compute msg, int fd){
    complex_t c = complex_init(c_re,c_im);
    for (int i_re = 0; i_re < msg.n_re; ++i_re) {
        for (int i_im = 0; i_im < msg.n_im; ++i_im) {
            double x = msg.re + i_re * x_step;
            double y = msg.im + i_im * y_step;

            complex_t z = complex_init(x, y);
            uint8_t steps = julius_steps(z, c, n);

            printf("%f %f %d\n",x,y,steps);

            message msg_out;
            msg_out.type = MSG_COMPUTE_DATA;
            msg_out.data.compute_data = generate_msg_data(msg.cid, i_re, i_im, steps);

            write_to_pipe(msg_out, fd);
        }
    }
}
void compute_all_burst(msg_compute msg, int fd){
    int n_total = msg.n_re * msg.n_im;
    uint8_t *iters = malloc(n_total);
    if (!iters) {
        error("Malloc failed in compute_all_burst");
        return;
    }

    complex_t c = complex_init(c_re, c_im);
    int i = 0;


    for (int i_re = 0; i_re < msg.n_re; ++i_re) {
        for (int i_im = 0; i_im < msg.n_im; ++i_im) {
            double x = msg.re + i_re * x_step;
            double y = msg.im + i_im * y_step;

            complex_t z = complex_init(x, y);
            uint8_t steps = julius_steps(z, c, n);

            iters[i++] = steps;
        }
    }

    message msg_out;
    msg_out.type = MSG_COMPUTE_DATA;
    msg_out.data.compute_data_burst = generate_msg_data_burst(msg.cid, n_total, iters);

    write_to_pipe(msg_out, fd);  

    free(iters);
}


void set_computation(msg_set_compute msg){
    c_re = msg.c_re;
    c_im = msg.c_im;
    x_step = msg.d_re;
    y_step = msg.d_im;
    n = msg.n;
    printf("%f %f %f %f %d\n", c_re, c_im, x_step, y_step,n);
}

void process_message(message *msg,int fd){
    msg_compute to_compute;
    switch(msg->type){
        case MSG_VERSION:
            message version;
            version.type = MSG_VERSION;
            version.data.version.major = 1;
            version.data.version.minor = 0;
            version.data.version.patch = 1;
            write_to_pipe(version, fd);
            break;
        case MSG_STARTUP:
            printf("Received STARTUP\n");
            message startup_msg = { .data.startup.message =  STARTUP_MESSAGE };
            write_to_pipe(startup_msg,fd);
            break;
        case MSG_SET_COMPUTE:
            printf("Received SET_COMPUTE\n");
            msg_set_compute settings = msg->data.set_compute;
            set_computation(settings);
            break;
        case MSG_COMPUTE:
            printf("Received COMPUTE %f %f\n", msg->data.compute.re, msg->data.compute.im);
            to_compute = msg->data.compute;
            compute_all(to_compute,fd);
            write_to_pipe((message){
                .type = MSG_DONE
            },fd);
            break;
        case MSG_COMPUTE_BURST:
            printf("Received COMPUTE BURST %f %f\n", msg->data.compute.re, msg->data.compute.im);
            to_compute = msg->data.compute;
            compute_all_burst(to_compute,fd);
            write_to_pipe((message){
                .type = MSG_DONE_BURST
            },fd);
            break;
        case MSG_OK:
            printf("Received OK\n");
            break;
        case MSG_ERROR:
            printf("Received ERROR\n");
            break;
        case MSG_ABORT:
            printf("Received ABORT\n");
            break;
        default:
            break;
    }
}

int main(int argc, char *argv[]){
    printf("start\n");
    const char *fname_pipe_in = argc > 2 ? argv[2] : "/tmp/computational_module.in";
    const char *fname_pipe_out = argc > 1 ? argv[1] : "/tmp/computational_module.out";
    int pipe_in = io_open_read(fname_pipe_in);
    int pipe_out = io_open_write(fname_pipe_out);
    message startup_msg;
    startup_msg.type = MSG_STARTUP;
    memcpy(startup_msg.data.startup.message, (uint8_t[9])STARTUP_MESSAGE, STARTUP_MSG_LEN);
    fprintf(stderr, "INFO: Sending MSG_STARTUP with id: '%.*s'\n", STARTUP_MSG_LEN, startup_msg.data.startup.message);
    write_to_pipe(startup_msg,pipe_out);


    if(pipe_in == -1 || pipe_out == -1){
        printf("open");
        return 1;
    }

    message msg;

    while(1){
        msg = read_from_pipe(pipe_in);
        process_message(&msg, pipe_out);
    }
    printf("end\n");
    close(pipe_in);
    close(pipe_out);
    return 0;
}
