#ifndef _NNS_SND_H
#define _NNS_SND_H

#include <nitro/fs.h>
#include <nitro/types.h>

typedef u32 NNSSndHeapHandle;
typedef u32 NNSSndHandle;

typedef struct {
    /* 00 */ u8 unk_00[0x10 - 0x00];
    /* 10 */ u32 unk_10;
    /* 14 */ s32 unk_14;
    /* 18 */ u32 unk_18;
    /* 1c */ s32 unk_1c;
    /* 20 */ u32 unk_20;
    /* 24 */ s32 unk_24;
    /* 28 */ u8 unk_28[0x30 - 0x28];
    /* 30 */ u32 unk_30;
    /* 34 */ FSFile file;
    /* 7c */ u32 unk_7c;
    /* 80 */ u32 unk_80;
    /* 84 */ s32 unk_84;
    /* 88 */ s32 unk_88;
    /* 8c */ s32 unk_8c;
    /* 90 */ u32 unk_90;
    /* 94 */
} NNSSndArc;

void NNS_SndInit(void);
void NNS_SndMain(void);

NNSSndHeapHandle NNS_SndHeapCreate(void *buf, u32 size);
void NNS_SndHeapLoadState(NNSSndHeapHandle heap, u32);
void NNS_SndHeapSaveState(NNSSndHeapHandle heap);

void NNS_SndHandleInit(NNSSndHandle *snd);
void NNS_SndPlayerPause(NNSSndHandle *snd, bool32 pause);
void NNS_SndPlayerStopSeq(NNSSndHandle *snd, u32);
void NNS_SndPlayerSetInitialVolume(NNSSndHandle *snd, u32 volume);

void NNS_SndArcInit(NNSSndArc *arc, const char *path, NNSSndHeapHandle heap, bool32);
void NNS_SndArcPlayerSetup(NNSSndHeapHandle heap);
bool32 NNS_SndArcLoadSeq(u32 id, NNSSndHeapHandle heap);
bool32 NNS_SndArcPlayerStartSeq(NNSSndHandle *snd, u32 id);
void NNS_SndArcLoadSeqArc(u32 id, NNSSndHeapHandle heap);
void NNS_SndArcLoadBank(u32 id, NNSSndHeapHandle heap);
void NNS_SndArcPlayerStartSeqArc(NNSSndHandle *snd, u32 id, u32);

#endif
