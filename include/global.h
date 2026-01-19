#ifndef _PM4_GLOBAL_H
#define _PM4_GLOBAL_H

typedef s8 unk8;
typedef s16 unk16;
typedef s32 unk32;

#define ARRAY_LEN(arr) (s32)(sizeof(arr) / sizeof(*arr))

#define MIN(a, b) ((a) < (b) ? (a) : (b))

// Prevent the IDE from reporting errors that the compiler/linker won't report
#ifdef __INTELLISENSE__
#endif

#define ARM _Pragma("thumb off")
#define THUMB _Pragma("thumb on")

#endif
