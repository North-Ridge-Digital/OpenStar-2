#pragma once
// Minimal host surface for locally compiling original geometry-plugin sources.
// No original SDK implementation is linked into the product.
#include <cmath>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define PLUGINFUNC
#define fcos cosf
#define fsin sinf
template<class... T> void evRegisterPlugin(T...) {}
template<class... T> void evRegisterParameterInt(T...) {}
template<class... T> void evRegisterParameterFloat(T...) {}
template<class... T> void evRegisterParameterBool(T...) {}
template<class... T> void evRegisterParameterColor(T...) {}
