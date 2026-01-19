#ifndef _NITRO_FS_H
#define _NITRO_FS_H

#define FS_SEEK_SET 0

typedef struct {
    /* 00 */ u32 unk_00;
    /* 04 */ u32 unk_04;
    /* 08 */ u32 unk_08;
    /* 0c */ u32 type;
    /* 10 */ u32 unk_10;
    /* 14 */ u32 unk_14;
    /* 18 */ u32 unk_18;
    /* 1c */ u32 unk_1c;
    /* 20 */ u8 unk_20[0x30 - 0x20];
    /* 30 */ s32 unk_30;
    /* 34 */ u32 unk_34;
    /* 38 */ u8 unk_38[0x48 - 0x38];
    /* 48 */
} FSFile;

void FS_Init(u32);
void FS_InitFile(FSFile *file);
bool32 FS_OpenFile(FSFile *file, const char *path);
void FS_SeekFile(FSFile *file, s32 pos, u32 mode);
u32 FS_ReadFile(FSFile *file, void *buf, u32 size);
inline bool32 FS_IsFile(FSFile *file) {
    return !!(file->type & 0x10);
}
void FS_CloseFile(FSFile *file);

#endif
