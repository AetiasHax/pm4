#ifndef _CRI_SOUND_STREAMER_H
#define _CRI_SOUND_STREAMER_H

#define CRISSPLY_STATUS_PREP 1
#define CRISSPLY_STATUS_PLAYING 2

typedef struct {
    void *(*malloc_func)(u32 size);
    void (*free_func)(void *ptr);
} CriSsHeapIf;

typedef u32 CriSsPly;
typedef u32 CriSsPlyStatus;

void criSs_Initialize_DS(CriSsHeapIf *heap, u32, u8 *ch, void *);
void criSs_Execute(void);

CriSsPly criSsPly_Create(CriSsHeapIf *heap, u32, bool32);
void criSsPly_SetFadeTime(CriSsPly ply, u32, u32);
CriSsPlyStatus criSsPly_GetStatus(CriSsPly ply);
void criSsPly_Stop(CriSsPly ply);
void criSsPly_PlayFromMemory(CriSsPly ply, void *ptr, u32 size);
void criSsPly_Play(CriSsPly ply, const char *path);
void criSsPly_Pause(CriSsPly ply, bool32 pause);

#endif
