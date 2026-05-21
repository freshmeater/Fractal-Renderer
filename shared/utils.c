#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>
#include <termios.h>
#include <unistd.h>
#include "utils.h"

void my_assert(bool r, const char *funcname, int line, const char *fname){
    if(!r){
        fprintf(stderr, "ERROR: Assert failed %s () line %d in %s\n", funcname, line, fname);
    }
}
void *my_malloc(size_t size){
    void *res = (void*)malloc(size*sizeof(void));
    if(!res){
        fprintf(stderr, "ERROR: Cannot allocate memory");
        exit(101);
    }
    return res;
}
void call_termios(int reset){
    static struct termios tio, tioOld;
    tcgetattr(STDIN_FILENO, &tio);
    if(reset){
        tcsetattr(STDIN_FILENO, TCSANOW, &tioOld);
    }else{
        tioOld = tio;
        cfmakeraw(&tio);
        tio.c_oflag |= OPOST;
        tcsetattr(STDIN_FILENO, TCSANOW, &tio);
    }
}
void info(const char *str){
    fprintf(stderr, "INFO: %s\n", str);
}
void debug(const char *str){
    fprintf(stderr, "DEBUG: %s\n", str);

}
void error(const char *str){
    fprintf(stderr, "ERROR: %s\n", str);

}
void warn(const char *str){
    fprintf(stderr, "WARNING: %s\n", str);
}

