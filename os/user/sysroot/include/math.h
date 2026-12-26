/* ReUnix project code; not part of original Research Unix V7. */
#ifndef _TRUEUNIX_MATH_H
#define _TRUEUNIX_MATH_H

double floor(double x);
double fmod(double x, double y);
double atan2(double y, double x);
#define G_PI 3.14159265358979323846
double ceil(double x);
double fabs(double x);
double sqrt(double x);
double pow(double x, double y);
double sin(double x);
double cos(double x);
#define M_PI 3.14159265358979323846


int isnan(double value);
int isinf(double value);
int isfinite(double value);
double trunc(double value);
double round(double value);
double frexp(double value, int *exponent);
double ldexp(double value, int exponent);
long double frexpl(long double value, int *exponent);
long double ldexpl(long double value, int exponent);
long double fabsl(long double value);
long double floorl(long double value);
long double ceill(long double value);
long double sqrtl(long double value);
double exp(double value);
double log(double value);
double log10(double value);
double log2(double value);
double tan(double value);
double asin(double value);
double acos(double value);
double atan(double value);
double sinh(double value);
double cosh(double value);
double tanh(double value);
double modf(double value, double *integral);
float fabsf(float value);
float sqrtf(float value);
float floorf(float value);
float ceilf(float value);
float sinf(float value);
float cosf(float value);
float powf(float base, float exponent);
float frexpf(float value, int *exponent);
float ldexpf(float value, int exponent);
#define HUGE_VAL 1.7976931348623157e308
#define INFINITY 1.7976931348623157e308
#define NAN 0.0

#endif
