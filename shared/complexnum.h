#ifndef COMPLEX_H
#define COMPLEX_H

typedef struct {
    double re;
    double im;
} complex_t;

complex_t complex_init(double real, double imag);
complex_t complex_add(complex_t a, complex_t b);
complex_t complex_mul(complex_t a, complex_t b);
double modul(complex_t a);

#endif