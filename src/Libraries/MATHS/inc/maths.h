// maths.h -- float functions

#ifndef MATHS_H
#define MATHS_H

/*
================
Math_Fabs

The value without its sign
================
*/
static inline f32 Math_Fabs(f32 param)
{
    return fabsf(param);
}

/*
================
Math_Sqrt

The square root, or 0 for a number less than 0
================
*/
static inline f32 Math_Sqrt(f32 f)
{
    if (f <= 0.0f) {
        return 0.0f;
    }
    return sqrtf(f);
}

/*
================
Math_Inv

1 divided by the number
================
*/
static inline f32 Math_Inv(f32 f)
{
    return 1.0f / f;
}

/*
================
Math_ATan2

The angle of the direction (x, y) in radians, or 0 where y is 0 and x is not negative
================
*/
static inline f32 Math_ATan2(f32 fn, f32 fd)    // our name
{
    if (fn >= 0.0f && fd == 0.0f) {
        return 0.0f;
    }
    return atan2f(fn, fd);
}

/*
================
Math_AlmostEq

Whether two numbers are nearly the same
================
*/
static inline bool Math_AlmostEq(f32 f1, f32 f2)    // our name
{
    return Math_Fabs(f1 - f2) < 0.000797f;
}

/*
================
Math_IsZero

Whether a number is about 0
================
*/
static inline bool Math_IsZero(f32 f)    // our name
{
    return Math_Fabs(f) < 0.000797f;
}

#endif
