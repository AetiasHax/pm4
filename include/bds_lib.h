#ifndef _PM4_BDS_LIB_H
#define _PM4_BDS_LIB_H

#include <nitro/gx.h>

extern GXVRamBG g_main_bg_vram;
extern GXVRamOBJ g_main_obj_vram;

u32 getRandom(void);
void setBgPos(s32 plane, s32 x, s32 y);

void *mallocBDS(u32 size);
void freeBDS(void *ptr);
void memcpyBDS(void *dst, const void *src, u32 size);
void memsetBDS(void *ptr, u8 value, u32 size);
s32 memcmpBDS(const char *src, const char *dst, u32 size);

void setVisible(s32 plane, bool32 value);
void readPtrToVRAM(void *ptr, u32 size, s32 param3, u32 offset);
u32 readFile(s32 id, void **dst);
void transToVRAM(s32 param1, void *ptr, u32 size, u32 offset);
void readBmpPtrAreaToBmpPtrPos(void *src, s32 src_x, s32 src_y, s32 src_width, s32 src_height,
                               void *dst, s32 dst_x, s32 dst_y);
void readAlphaPtrAreaToBmpPtrPos(void *src, s32 src_x, s32 src_y, s32 src_width, s32 src_height,
                                 void *dst, s32 dst_x, s32 dst_y);

u32 getFontCode(char **text);

void initTouchPenData(void);

u32 decodeLZ(void *src, u32 src_size, void **dst);

void pauseBGM(void);
void resumeBGM(void);
void stopSE(void);
void stopWAV(void);
bool32 isPlayWAV(void);
void stopBGM(void);
void stopAdxM(void);

void stopMovie(void);

#endif
