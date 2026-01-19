#ifndef _NITRO_MO_H
#define _NITRO_MO_H

#define MO_QUALITY_ENHANCEMENT_NONE 0
#define MO_NB_BUFFERED_FRAME_MIN 6
#define MO_INVALID_HANDLE 0

typedef u32 MOHandle;

// Implemented manually by the game
void *MO_Malloc(u32 size);
void MO_Free(void *ptr);

MOHandle MO_OpenMovie(FSFile *file, u32 bufferedFrames);
MO_CloseMovie(MOHandle handle);

u32 MO_GetNbSamplePerAudioPacket(MOHandle mo);
void MO_BlitFrameImage(MOHandle handle, u16 *backBuffer, u32, u32 qualityEnhancement);
u32 MO_GetNbFrame(MOHandle handle);
u32 MO_GetAudioFrequency(MOHandle handle);
u32 MO_GetVideoFps(MOHandle handle);
u32 MO_ReadFrame(MOHandle handle);
void MO_UnpackFrameImage(MOHandle handle);
u32 MO_GetFrameNbAudioPacket(MOHandle handle);
void MO_BlitFrameSoundOnePacket(MOHandle handle, void *);
void MO_SkipFrameImage(MOHandle handle);

u32 MO_GetOptimalITCMSize(void);
u32 MO_GetOptimalDTCMSize(void);
void MO_InitITCMArea(u32 arenaLo, u32 size);
void MO_InitDTCMArea(u32 arenaLo, u32 size);

#endif
