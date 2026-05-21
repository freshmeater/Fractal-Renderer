#include <math.h>
#include "complexnum.h"

complex_t complex_init(double real, double imag) {
    complex_t c;
    c.re = real;
    c.im = imag;
    return c;
}

complex_t complex_add(complex_t a, complex_t b) {
    return (complex_t){ a.re + b.re, a.im + b.im };
}

complex_t complex_mul(complex_t a, complex_t b) {
    return (complex_t){
        a.re * b.re - a.im * b.im,
        a.re * b.im + a.im * b.re
    };
}

double modul(complex_t a){
    return sqrt(a.re * a.re + a.im * a.im);
}