// C++ subset of the project's types.h. The C header defines its own bool.
#ifndef MATHS_TYPES_H
#define MATHS_TYPES_H

typedef unsigned short u16;
typedef int s32;
typedef unsigned int u32;
typedef float f32;

struct _sVec3 {
    f32 x;
    f32 y;
    f32 z;
};
typedef struct _sVec3 sVec3;

struct sSplineKnot {
    sVec3 pos;
    sVec3 in;
    sVec3 out;
};
typedef struct sSplineKnot sSplineKnot;

struct _sSpline {
    u16 flags;
    u16 numKnots;
    sSplineKnot *pKnot;
};
typedef struct _sSpline sSpline;

#endif
