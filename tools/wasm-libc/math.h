#pragma once
// KEHMRA uses finite geometry and angles in [0,2*pi]. These portable
// implementations are scoped to this freestanding target, not a general libm.
#define isfinite(x) __builtin_isfinite(x)
#define fabs(x) __builtin_fabs(x)
#define fabsf(x) __builtin_fabsf(x)
#define sqrt(x) __builtin_sqrt(x)
#define ceil(x) __builtin_ceil(x)
static inline double fmax(double a,double b) { return a>b?a:b; }
static inline double fmin(double a,double b) { return a<b?a:b; }
static inline double atum_sin(double x) {
    constexpr double pi=3.14159265358979323846;
    while(x>pi) x-=2*pi;
    while(x< -pi) x+=2*pi;
    if(x>pi/2) x=pi-x;
    if(x< -pi/2) x=-pi-x;
    double term=x,sum=x;
    for(int i=1;i<=10;++i) { term*= -x*x/((2*i)*(2*i+1)); sum+=term; }
    return sum;
}
static inline double atum_cos(double x) { return atum_sin(x+1.57079632679489661923); }
static inline double atum_acos(double x) {
    constexpr double pi=3.14159265358979323846;
    if(x>=1) return 0;
    if(x<=-1) return pi;
    const bool neg=x<0;
    double z=__builtin_sqrt((1-__builtin_fabs(x))*0.5), term=z, sum=z;
    for(int n=1;n<=40;++n) { term*=z*z*(2*n-1)*(2*n-1)/(2*n*(2*n+1)); sum+=term; }
    return neg?pi-2*sum:2*sum;
}
#define sin(x) atum_sin(x)
#define cos(x) atum_cos(x)
#define acos(x) atum_acos(x)
