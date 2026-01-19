#include "bds_lib.h"
#include <nitro.h>
#include <nnsys/snd.h>

#include "global.h"

#include <cri_sound_streamer.h>
#include <nitro/Mobiclip.h>

typedef struct {
    /* 0x00 */ u16 m_req;
    /* 0x02 */ u16 m_line;
    /* 0x04 */ s32 m_param[2];
    /* 0x08 */
} HBlankReq;

typedef struct WaveFormat {
    /* 0x00 */ u16 format;
    /* 0x02 */ u16 channels;
    /* 0x04 */ s32 sampleRate;
    /* 0x08 */ u32 dataRate;
    /* 0x0c */ u16 blockAlign;
    /* 0x0e */ u16 bitPerSample;
    /* 0x10 */
} WaveFormat;

typedef struct StreamInfo {
    /* 0x00 */ FSFile file;
    /* 0x48 */ s32 file_id;
    /* 0x4c */ WaveFormat format;
    /* 0x5c */ u32 beginPos;
    /* 0x60 */ s32 dataSize;
    /* 0x64 */ u32 bufPage;
    /* 0x68 */ bool32 isPlay;
    /* 0x6c */
} StreamInfo;

static bool32 g_tp_touch_before;
static bool32 g_backup_ready;
static bool32 g_backup_used;
static bool32 _2;
static bool32 g_trans_oam[2];
static bool32 g_bg_area_over[8];
static bool32 g_bgm_memory_flag;
static bool32 g_bgm_play_req;
static bool32 g_bgm_play_flag;
static bool32 g_bgm_flag;
static bool32 g_se_flag;
static bool32 g_wav_flag;
static bool32 g_adx_flag;
static bool32 g_font_use;
static bool32 g_mo_flag;
static bool32 g_mo_play_flag;
static bool32 g_mo_pause_flag;
static bool32 g_mo_skip_done;
static bool32 g_mo_sound_started;
static bool32 g_mo_playback_cancelled;
static bool32 g_mo_end_req;
static bool32 g_cri_st_flag;
static bool32 g_cri_mn_flag;
static bool32 g_tp_double_move;
static bool32 g_tp_pause;
static bool32 g_tp_key_trg;
static bool32 g_tp_key_use;
static bool32 g_tp_no_move;

static s8 g_bg_prio_req[8];

static bool g_raster_stop[32];
static u8 g_strm_lbuf[0x10000] ATTRIBUTE_ALIGN(32);
static u8 g_strm_rbuf[0x10000] ATTRIBUTE_ALIGN(32);
static u8 g_strm_tmp[0x10000] ATTRIBUTE_ALIGN(32);
static u8 g_sound_heap[0x84000];
static u8 g_lzss_text[4096 + 32];
static u8 g_cri_mn_name[256];
static u8 g_fade_req[4];
static bool g_vram_use[9];
static u8 g_movie_volume;
static u8 g_file_mode;
static u8 g_font_type;
static u8 g_bg_mode[2];
static u8 g_bg_scr_size[8];
static u8 g_bg_col_mode[8];
static u8 g_bg_cg_block[8];
static u8 g_bg_scr_block[8];
static u8 g_bg_prio[8];
static u8 g_main_plane_req;
static u8 g_sub_plane_req;
static u8 g_tp_key_func[7];
static u8 g_tp_cursor_mode;

static s16 g_tp_select;
static s16 g_tp_decide;
static s16 g_tp_old_select;
static s16 g_tp_cursor_select;
static s16 g_tp_item_num;
static s16 g_tp_key_para[7];
static s16 *g_tp_rect;
static s16 *g_mo_audio_sample_buffer;

static u16 g_key_pad_data;
static u16 g_key_trg_data;
static u16 g_key_rep_data;
static u16 g_key_rep_used;
static u16 g_key_count;
static u16 g_key_time;
static u16 g_key_rep;
static u16 g_key_rep_time1;
static u16 g_key_rep_time2;
static u16 g_tp_x;
static u16 g_tp_y;
static u16 g_tp_mode;
static u16 g_card_id;
static u16 g_fade_use[4];
static u16 g_tp_used_key;
static u16 g_tp_key_up;
static u16 g_tp_key_down;
static u16 g_tp_key_left;
static u16 g_tp_key_right;
static u16 g_tp_key_a;
static u16 g_bmp_font_color[16];

static s32 g_bg_x[8];
static s32 g_bg_y[8];
static s32 g_main_plane;
static s32 g_sub_plane;
static s32 g_fade_count[4];
static s32 g_fade_time[4];
static s32 g_fade_now[4];
static s32 g_fade_start[4];
static s32 g_fade_end[4];
static s32 mti;
static s32 g_backup_device;
static s32 g_bgm_id_req;
static s32 g_bgm_id;
static s32 g_se_id;
static s32 g_se_bank_id;
static s32 g_font_file_pos;
static s32 g_font_file_num;
static s32 g_mo_nb_frame_buffered;
static s32 g_mo_current_frame;
static s32 g_mo_nb_sound_packet_per_frame;
static s32 g_mo_nb_remaining_sound_packets_to_stream;
static s32 g_cri_st_id;
static s32 g_cri_st_id_req;
static s32 g_cri_mn_id;
static s32 g_cri_mn_size;
static s32 *g_pack_data_info_adrs;

static u32 g_mo_audio_sample_buffer_index;
static u32 g_mo_sound_buffer_nb_packets;
static u32 g_mo_displayed_buffer;
static u32 g_mo_nb_frame_buffered_max;
static u32 g_mo_total_nb_frames;
static u32 mag01[2];
static u32 mt[624];

static vbool32 g_mo_blit_image_flag;
static vbool32 g_mo_flip_status;

static u64 g_strmThreadStack[1024 / sizeof(u64)];
static u64 *g_moThreadStack;
static u64 g_mo_nb_sound_packet_pushed;
static u64 g_mo_nb_unpacked_sound_packets;

static vu64 g_mo_nb_sound_packet_streamed;

static void *g_fade_pal[8];
static void *g_cri_st_ptr;
static void *g_cri_mn_ptr;

static FSFile g_fsfile;
static FSFile g_font_fsfile;
static FSFile g_mo_fsfile;

static OSThread g_strmThread;
static OSThread g_moThread;
static OSMessageQueue g_msgQ;
static OSMessage g_msgBuf[1];
static OSAlarm alarm;

static StreamInfo g_strm;

static GXOamAttr g_main_oam[128] ATTRIBUTE_ALIGN(32);
static GXOamAttr g_sub_oam[128] ATTRIBUTE_ALIGN(32);
GXVRamBG g_main_bg_vram;
GXVRamOBJ g_main_obj_vram;

static NNSSndHeapHandle g_sound_heap_handle;
static NNSSndArc g_sound_arc;
static NNSSndHandle g_bgm_handle;
static NNSSndHandle g_se_handle;

static MOHandle g_mo_handle;

static CriSsHeapIf g_cri_heap;
static CriSsPly g_cri_ssply_m;

static OSMutex g_mutex;
static OSMutex g_sound_mutex;
static OSMutex g_file_mutex;

static HBlankReq g_raster_req[32];

// PC bases:
// 020a74a0: g_tp_cursor_mode
// 020a75a0: g_sub_plane
// 020a76a0: g_sound_mutex + 0x14

static u8 _0[385] = {1};
static u8 _1[45];
void ipaFix() {
    _0[0] = 0;
    _1[0] = 0;
    _2    = false;
}

static void initInterrupt(void);
static void interruptVBlank(void);
static void interruptHBlank(void);
static void execSleepCheck(void);
static void initVRAM(void);
static void execVRAM(void);
static void execFadeBlend(void);
static void setBGControl(s32);
static GXBGScrSize256Bmp convSizeTo256Bmp(u8);
static GXBGScrSizeDcBmp convSizeToDcBmp(u8);
static GXBGAreaOver convAreaOver(bool32);
static GXBGBmpScrBase convBmpScr(u8);
static void setBgPosX(s32, s32);
static void setBgPosY(s32, s32);
static void execFadeCalc(void);
static void transToPal(void);
static void initPad(void);
static void execPad(void);
static void execTouchPenKey(void);
static void initFileSystem(void);
static void execFileSystem(void);
static void initMemory(void);
static void initSound(void);
static void execSound(void);
static bool32 readWaveFormat(StreamInfo *);
static void readStrmData(StreamInfo *);
static void soundAlarmHandler(void *);
static void strmThread(void *);
static void playStream(StreamInfo *, s32);
static void stopStream(StreamInfo *);
static void initRandom(void);
static void initCard(void);
static void initMovie(void);
static void execMovie(void);
static void endMovie(void);
static void moSoundCallbackFunction(void *);
static void moStartSoundStream(u32);
static void moStopSound(void);
static u16 *moGetBackBuffer(void);
static void moFlip(void);
static void moBlitAndFlip(MOHandle);
static void moPlayMovieFile(char *);
static void AlarmIntr(void *);
static void moThread(void *);

void initBDS(s32 *pack_data_info) {
    g_pack_data_info_adrs = pack_data_info;
    OS_Init();
    FX_Init();
    GX_SetPower(GX_POWER_ALL);
    GX_Init();
    OS_InitTick();
    OS_InitAlarm();
    GX_DispOff();
    GXS_DispOff();
    FS_Init(MI_DMA_MAX_NUM);
    SND_Init();
    TP_Init();
    initMemory();
    initVRAM();
    initFileSystem();
    initPad();
    initCard();
    initInterrupt();
    initSound();
    initMovie();
    OS_SetIrqFunction(OS_IE_V_BLANK, interruptVBlank);
    OS_SetIrqFunction(OS_IE_H_BLANK, interruptHBlank);
    OS_EnableIrqMask(OS_IE_V_BLANK | OS_IE_H_BLANK);
    OS_EnableIrq();
    GX_VBlankIntr(true);
    GX_HBlankIntr(true);
    RTC_Init();
    initRandom();
    OS_WaitVBlankIntr();
}

void execBefore(void) {
    execSleepCheck();
    execPad();
    execFileSystem();
    execSound();
    execMovie();
    execFadeBlend();
}

void execAfter(void) {
    execVRAM();
    getRandom();
    OS_WaitVBlankIntr();
}

void waitVsync(void) {
    execVRAM();
    OS_WaitVBlankIntr();
    execSleepCheck();
    execFileSystem();
    execSound();
    execMovie();
    execFadeBlend();
}

void execSleepCheck(void) {
    if (!PAD_DetectFold()) {
        return;
    }
    if (g_backup_ready && g_backup_used) {
        return;
    }
    PM_GoSleepMode(0xc, 0, 0);
}

void initInterrupt(void) {
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_raster_req); ++i) {
        g_raster_req[i].m_req = 0;
        g_raster_stop[i]      = false;
    }
}

void interruptVBlank(void) {
    s32 i;

    criSs_Execute();
    if (!MI_IsDmaBusy(3)) {
        transToPal();
    }
    if (g_mo_flag && !g_mo_flip_status) {
        g_mo_flip_status = true;
        moFlip();
    }
    if ((g_main_plane_req & 1) != 0) {
        GX_SetVisiblePlane(g_main_plane);
        g_main_plane_req &= ~0x1;
    }
    if ((g_sub_plane_req & 1) != 0) {
        GXS_SetVisiblePlane(g_sub_plane);
        g_sub_plane_req &= ~0x1;
    }
    if (g_bg_prio_req[0] != -1) {
        G2_SetBG0Priority(g_bg_prio_req[0]);
        g_bg_prio_req[0] = -1;
    }
    if (g_bg_prio_req[1] != -1) {
        G2_SetBG1Priority(g_bg_prio_req[1]);
        g_bg_prio_req[1] = -1;
    }
    if (g_bg_prio_req[2] != -1) {
        G2_SetBG2Priority(g_bg_prio_req[2]);
        g_bg_prio_req[2] = -1;
    }
    if (g_bg_prio_req[3] != -1) {
        G2_SetBG3Priority(g_bg_prio_req[3]);
        g_bg_prio_req[3] = -1;
    }
    if (g_bg_prio_req[4] != -1) {
        G2S_SetBG0Priority(g_bg_prio_req[4]);
        g_bg_prio_req[4] = -1;
    }
    if (g_bg_prio_req[5] != -1) {
        G2S_SetBG1Priority(g_bg_prio_req[5]);
        g_bg_prio_req[5] = -1;
    }
    if (g_bg_prio_req[6] != -1) {
        G2S_SetBG2Priority(g_bg_prio_req[6]);
        g_bg_prio_req[6] = -1;
    }
    if (g_bg_prio_req[7] != -1) {
        G2S_SetBG3Priority(g_bg_prio_req[7]);
        g_bg_prio_req[7] = -1;
    }
    for (i = 0; i < ARRAY_LEN(g_raster_req); ++i) {
        if (g_raster_stop[i] != true) {
            continue;
        }
        g_raster_req[i].m_req = 0;
        g_raster_stop[i]      = false;
    }
    OS_SetIrqCheckFlag();
}

void interruptHBlank(void) {
    s32 i;
    u16 vcount = GX_GetVCount();
    for (i = 0; i < ARRAY_LEN(g_raster_req); ++i) {
        if ((g_raster_req[i].m_req == 0) || (vcount != g_raster_req[i].m_line)) {
            continue;
        }
        if (g_raster_req[i].m_req == 1) {
            setVisible(g_raster_req[i].m_param[0], g_raster_req[i].m_param[1]);
        } else if (g_raster_req[i].m_req == 2) {
            setBgPosX(g_raster_req[i].m_param[0], g_raster_req[i].m_param[1]);
        } else if (g_raster_req[i].m_req == 3) {
            setBgPosY(g_raster_req[i].m_param[0], g_raster_req[i].m_param[1]);
        } else if (g_raster_req[i].m_req == 4) {
            s32 alpha = MIN(16, g_raster_req[i].m_param[1]);
            if ((g_raster_req[i].m_param[0] & 0x10f) != 0) {
                G2_ChangeBlendAlpha(alpha, 0x10 - alpha);
            }
            if ((g_raster_req[i].m_param[0] & 0x2f0) != 0) {
                G2S_ChangeBlendAlpha(alpha, 0x10 - alpha);
            }
        }
    }
}

s32 setRaster(u16 req, u16 line, s32 param0, s32 param1) {
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_raster_req); ++i) {
        if (g_raster_req[i].m_req != 0) {
            continue;
        }
        g_raster_req[i].m_req      = req;
        g_raster_req[i].m_line     = line;
        g_raster_req[i].m_param[0] = param0;
        g_raster_req[i].m_param[1] = param1;
        g_raster_stop[i]           = false;
        return i;
    }
    return -1;
}

void resetRaster(s32 index) {
    if (g_raster_req[index].m_req != 0) {
        g_raster_stop[index] = true;
    }
}

void clearRaster(void) {
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_raster_req); ++i) {
        resetRaster(i);
    }
}

void initVRAM(void) {
    s32 i;
    OS_InitMutex(&g_mutex);
    GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    GX_SetBankForLCDC(GX_VRAM_LCDC_ALL);
    MI_CpuClearFast(HW_LCDC_VRAM, HW_LCDC_VRAM_SIZE);
    GX_DisableBankForLCDC();
    MI_CpuFillFast(HW_OAM, 0xc0, HW_OAM_SIZE);
    MI_CpuClearFast(HW_PLTT, HW_PLTT_SIZE);
    MI_CpuFillFast(HW_DB_OAM, 0xc0, HW_DB_OAM_SIZE);
    MI_CpuClearFast(HW_DB_PLTT, HW_DB_PLTT_SIZE);
    for (i = 0; i < ARRAY_LEN(g_vram_use); ++i) {
        g_vram_use[i] = false;
    }
    g_main_plane = GX_PLANEMASK_NONE;
    g_sub_plane  = GX_PLANEMASK_NONE;
    GX_SetVisiblePlane(g_main_plane);
    GXS_SetVisiblePlane(g_sub_plane);
    GX_SetBGCharOffset(GX_BGCHAROFFSET_0x00000);
    GX_SetBGScrOffset(GX_BGSCROFFSET_0x00000);
    g_main_bg_vram  = 0;
    g_main_obj_vram = 0;
    GX_SetBankForBG(GX_VRAM_BG_NONE);
    GX_SetBankForOBJ(GX_VRAM_OBJ_NONE);
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_NONE);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_NONE);
    g_bg_mode[1] = 0;
    g_bg_mode[0] = 0;
    GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
    GXS_SetGraphicsMode(GX_BGMODE_0);
    for (i = 0; i < ARRAY_LEN(g_bg_scr_size); ++i) {
        g_bg_scr_size[i]  = GX_BG_SCRSIZE_TEXT_256x256;
        g_bg_col_mode[i]  = GX_BG_COLORMODE_16;
        g_bg_cg_block[i]  = GX_BG_CHARBASE_0x00000;
        g_bg_scr_block[i] = GX_BG_SCRBASE_0x0000;
        g_bg_area_over[i] = false;
        g_bg_x[i]         = 0;
        g_bg_y[i]         = 0;
        g_bg_prio[i]      = i % 4;
        g_bg_prio_req[i]  = 0xff;
    }
    setBGControl(0xff);
    setBgPos(0xff, 0, 0);
    G2_SetBG0Priority(0);
    G2_SetBG1Priority(1);
    G2_SetBG2Priority(2);
    G2_SetBG3Priority(3);
    G2S_SetBG0Priority(0);
    G2S_SetBG1Priority(1);
    G2S_SetBG2Priority(2);
    G2S_SetBG3Priority(3);
    g_main_plane_req = 0;
    g_sub_plane_req  = 0;
    MI_DmaFill32(3, g_main_oam, 0xc0, sizeof(g_main_oam));
    MI_DmaFill32(3, g_sub_oam, 0xc0, sizeof(g_sub_oam));
    g_trans_oam[1] = false;
    g_trans_oam[0] = false;
    GX_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    GXS_SetOBJVRamModeChar(GX_OBJVRAMMODE_CHAR_1D_32K);
    for (i = 0; i < ARRAY_LEN(g_fade_use); ++i) {
        g_fade_use[i]   = -1;
        g_fade_req[i]   = 0;
        g_fade_count[i] = -1;
        g_fade_now[i]   = 0x20;
    }
    for (i = 0; i < ARRAY_LEN(g_fade_pal); ++i) {
        g_fade_pal[i] = mallocBDS(0x200);
    }
    g_bmp_font_color[0] = 0;
    g_bmp_font_color[1] = 0xffff;
    g_bmp_font_color[2] = 0x8000;
}

void execVRAM(void) {
    DC_FlushAll();
    OS_LockMutex(&g_mutex);
    if (g_trans_oam[0]) {
        GX_LoadOAM(g_main_oam, 0, sizeof(g_main_oam));
    }
    if (g_trans_oam[1]) {
        GXS_LoadOAM(g_sub_oam, 0, sizeof(g_sub_oam));
    }
    OS_UnlockMutex(&g_mutex);
}

void setMainLCDC(bool32 lcdc) {
    if (lcdc == false) {
        GX_SetDispSelect(GX_DISP_SELECT_MAIN_SUB);
    } else {
        GX_SetDispSelect(GX_DISP_SELECT_SUB_MAIN);
    }
}

void setVRAMBank(s32 main_bg, s32 main_obj, s32 sub_bg, s32 sub_obj) {
    s32 i;
    s32 local_48[11] = {0, 0x10, 0x20, 0x30, 0x40, 0x50, 0x60, 0x80, 0x100, 0x180, 0x200};

    if (0x290 < local_48[main_bg] + local_48[main_obj] + local_48[sub_bg] + local_48[sub_obj]) {
        return;
    }
    for (i = 0; i < ARRAY_LEN(g_vram_use); ++i) {
        g_vram_use[i] = false;
    }
    GX_SetBankForBG(GX_VRAM_BG_NONE);
    GX_SetBankForOBJ(GX_VRAM_OBJ_NONE);
    g_main_bg_vram  = 0;
    g_main_obj_vram = 0;
    GX_SetBankForSubBG(GX_VRAM_SUB_BG_NONE);
    GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_NONE);
    if (sub_bg == 7) {
        GX_SetBankForSubBG(GX_VRAM_SUB_BG_128_C);
        g_vram_use[2] = true;
    } else if (sub_bg == 3) {
        GX_SetBankForSubBG(GX_VRAM_SUB_BG_48_HI);
        g_vram_use[7] = true;
        g_vram_use[8] = true;
    } else if (sub_bg == 2) {
        GX_SetBankForSubBG(GX_VRAM_SUB_BG_32_H);
        g_vram_use[7] = true;
    } else {
        GX_SetBankForSubBG(GX_VRAM_SUB_BG_NONE);
    }
    if (sub_obj == 7) {
        GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_128_D);
        g_vram_use[3]  = true;
        g_trans_oam[1] = true;
    } else {
        if (sub_obj == 1 && !g_vram_use[8]) {
            GX_SetBankForSubOBJ(GX_VRAM_SUB_OBJ_16_I);
            g_vram_use[8]  = true;
            g_trans_oam[1] = true;
        } else {
            GX_SetBankForSubOBJ(0);
            g_trans_oam[1] = false;
        }
    }
    if (main_bg == 10 && !g_vram_use[2] && !g_vram_use[3]) {
        g_main_bg_vram = GX_VRAM_BG_512_ABCD;
        GX_SetBankForBG(g_main_bg_vram);
    } else if (main_bg == 9) {
        if (g_vram_use[2] == true) {
            GX_SetBankForBG(GX_VRAM_BG_384_ABD);
            g_main_bg_vram = GX_VRAM_BG_384_ABD;
            g_vram_use[0]  = true;
            g_vram_use[1]  = true;
            g_vram_use[3]  = true;
        } else if (g_vram_use[3] == true) {
            GX_SetBankForBG(GX_VRAM_BG_384_ABC);
            g_main_bg_vram = GX_VRAM_BG_384_ABC;
            g_vram_use[0]  = true;
            g_vram_use[1]  = true;
            g_vram_use[2]  = true;
        }
    } else if (main_bg == 8) {
        GX_SetBankForBG(GX_VRAM_BG_256_AB);
        g_main_bg_vram = GX_VRAM_BG_256_AB;
        g_vram_use[0]  = true;
        g_vram_use[1]  = true;
    } else if (main_bg == 7) {
        if (g_vram_use[0] == false) {
            GX_SetBankForBG(GX_VRAM_BG_128_A);
            g_main_bg_vram = GX_VRAM_BG_128_A;
            g_vram_use[0]  = true;
        } else if (g_vram_use[2] == false) {
            GX_SetBankForBG(GX_VRAM_BG_128_C);
            g_main_bg_vram = GX_VRAM_BG_128_C;
            g_vram_use[2]  = true;
        } else if (g_vram_use[3] == false) {
            GX_SetBankForBG(GX_VRAM_BG_128_D);
            g_main_bg_vram = GX_VRAM_BG_128_D;
            g_vram_use[3]  = true;
        } else if (g_vram_use[1] == false) {
            GX_SetBankForBG(GX_VRAM_BG_128_B);
            g_main_bg_vram = GX_VRAM_BG_128_B;
            g_vram_use[1]  = true;
        }
    }
    if (main_obj == 7) {
        if (g_vram_use[1] == false) {
            GX_SetBankForOBJ(GX_VRAM_OBJ_128_B);
            g_main_obj_vram = GX_VRAM_OBJ_128_B;
            g_vram_use[1]   = true;
            g_trans_oam[0]  = true;
        } else if (g_vram_use[0] == false) {
            GX_SetBankForOBJ(GX_VRAM_OBJ_128_A);
            g_main_obj_vram = GX_VRAM_OBJ_128_A;
            g_vram_use[0]   = true;
            g_trans_oam[0]  = true;
        } else {
            GX_SetBankForOBJ(GX_VRAM_OBJ_NONE);
            g_main_obj_vram = GX_VRAM_OBJ_NONE;
            g_trans_oam[0]  = false;
        }
    } else if (main_obj == 4 && g_vram_use[4] == false) {
        GX_SetBankForOBJ(GX_VRAM_OBJ_64_E);
        g_main_obj_vram = GX_VRAM_OBJ_64_E;
        g_vram_use[4]   = true;
        g_trans_oam[0]  = true;
    } else if (main_obj == 1) {
        if (g_vram_use[5] == false) {
            GX_SetBankForOBJ(GX_VRAM_OBJ_16_F);
            g_main_obj_vram = GX_VRAM_OBJ_16_F;
            g_vram_use[5]   = true;
            g_trans_oam[0]  = true;
        } else if (g_vram_use[6] == false) {
            GX_SetBankForOBJ(GX_VRAM_OBJ_16_G);
            g_main_obj_vram = GX_VRAM_OBJ_16_G;
            g_vram_use[6]   = true;
            g_trans_oam[0]  = true;
        } else {
            GX_SetBankForOBJ(GX_VRAM_OBJ_NONE);
            g_main_obj_vram = GX_VRAM_OBJ_NONE;
            g_trans_oam[0]  = false;
        }
    } else {
        GX_SetBankForOBJ(GX_VRAM_OBJ_NONE);
        g_main_obj_vram = GX_VRAM_OBJ_NONE;
        g_trans_oam[0]  = false;
    }
}

void setScrBlock(s32 plane, u8 block) {
    if ((plane & 1) != 0) {
        g_bg_scr_block[0] = block;
    }
    if ((plane & 2) != 0) {
        g_bg_scr_block[1] = block;
    }
    if ((plane & 4) != 0) {
        g_bg_scr_block[2] = block;
    }
    if ((plane & 8) != 0) {
        g_bg_scr_block[3] = block;
    }
    if ((plane & 0x10) != 0) {
        g_bg_scr_block[4] = block;
    }
    if ((plane & 0x20) != 0) {
        g_bg_scr_block[5] = block;
    }
    if ((plane & 0x40) != 0) {
        g_bg_scr_block[6] = block;
    }
    if ((plane & 0x80) != 0) {
        g_bg_scr_block[7] = block;
    }
    setBGControl(plane);
}

void setBgMode(s32 plane, u8 cg_block, u8 scr_block, u8 scr_size, u8 col_mode) {
    if ((plane & 1) != 0) {
        g_bg_cg_block[0]  = cg_block;
        g_bg_scr_block[0] = scr_block;
        g_bg_scr_size[0]  = scr_size;
        g_bg_col_mode[0]  = col_mode;
    }
    if ((plane & 2) != 0) {
        g_bg_cg_block[1]  = cg_block;
        g_bg_scr_block[1] = scr_block;
        g_bg_scr_size[1]  = scr_size;
        g_bg_col_mode[1]  = col_mode;
    }
    if ((plane & 4) != 0) {
        g_bg_cg_block[2]  = cg_block;
        g_bg_scr_block[2] = scr_block;
        g_bg_scr_size[2]  = scr_size;
        g_bg_col_mode[2]  = col_mode;
    }
    if ((plane & 8) != 0) {
        g_bg_cg_block[3]  = cg_block;
        g_bg_scr_block[3] = scr_block;
        g_bg_scr_size[3]  = scr_size;
        g_bg_col_mode[3]  = col_mode;
    }
    if ((plane & 0x10) != 0) {
        g_bg_cg_block[4]  = cg_block;
        g_bg_scr_block[4] = scr_block;
        g_bg_scr_size[4]  = scr_size;
        g_bg_col_mode[4]  = col_mode;
    }
    if ((plane & 0x20) != 0) {
        g_bg_cg_block[5]  = cg_block;
        g_bg_scr_block[5] = scr_block;
        g_bg_scr_size[5]  = scr_size;
        g_bg_col_mode[5]  = col_mode;
    }
    if ((plane & 0x40) != 0) {
        g_bg_cg_block[6]  = cg_block;
        g_bg_scr_block[6] = scr_block;
        g_bg_scr_size[6]  = scr_size;
        g_bg_col_mode[6]  = col_mode;
    }
    if ((plane & 0x80) != 0) {
        g_bg_cg_block[7]  = cg_block;
        g_bg_scr_block[7] = scr_block;
        g_bg_scr_size[7]  = scr_size;
        g_bg_col_mode[7]  = col_mode;
    }
    setBGControl(plane);
}

void setBgPos(s32 plane, s32 x, s32 y) {
    if ((plane & 1) != 0) {
        g_bg_x[0] = x;
        g_bg_y[0] = y;
        G2_SetBG0Offset(x, y);
    }
    if ((plane & 2) != 0) {
        g_bg_x[1] = x;
        g_bg_y[1] = y;
        G2_SetBG1Offset(x, y);
    }
    if ((plane & 4) != 0) {
        g_bg_x[2] = x;
        g_bg_y[2] = y;
        if (g_bg_col_mode[2] <= 1) {
            G2_SetBG2Offset(x, y);
        } else {
            MtxFx22 mtx;
            mtx._00 = FX32_ONE;
            mtx._11 = FX32_ONE;
            mtx._01 = 0;
            mtx._10 = 0;
            G2_SetBG2Affine(&mtx, 0, 0, x, y);
        }
    }
    if ((plane & 8) != 0) {
        g_bg_x[3] = x;
        g_bg_y[3] = y;
        if (g_bg_col_mode[3] <= 1) {
            G2_SetBG3Offset(x, y);
        } else {
            MtxFx22 mtx;
            mtx._00 = FX32_ONE;
            mtx._11 = FX32_ONE;
            mtx._01 = 0;
            mtx._10 = 0;
            G2_SetBG3Affine(&mtx, 0, 0, x, y);
        }
    }
    if ((plane & 0x10) != 0) {
        g_bg_x[4] = x;
        g_bg_y[4] = y;
        G2S_SetBG0Offset(x, y);
    }
    if ((plane & 0x20) != 0) {
        g_bg_x[5] = x;
        g_bg_y[5] = y;
        G2S_SetBG1Offset(x, y);
    }
    if ((plane & 0x40) != 0) {
        g_bg_x[6] = x;
        g_bg_y[6] = y;
        if (g_bg_col_mode[6] <= 1) {
            G2S_SetBG2Offset(x, y);
        }
    }
    if ((plane & 0x80) != 0) {
        g_bg_x[7] = x;
        g_bg_y[7] = y;
        if (g_bg_col_mode[7] <= 1) {
            G2S_SetBG3Offset(x, y);
        }
    }
}

void setBgPosX(s32 plane, s32 x) {
    if ((plane & 1) != 0) {
        g_bg_x[0] = x;
        G2_SetBG0Offset(x, g_bg_y[0]);
    }
    if ((plane & 2) != 0) {
        g_bg_x[1] = x;
        G2_SetBG1Offset(x, g_bg_y[1]);
    }
    if ((plane & 4) != 0) {
        g_bg_x[2] = x;
        G2_SetBG2Offset(x, g_bg_y[2]);
    }
    if ((plane & 8) != 0) {
        g_bg_x[3] = x;
        G2_SetBG3Offset(x, g_bg_y[3]);
    }
    if ((plane & 0x10) != 0) {
        g_bg_x[4] = x;
        G2S_SetBG0Offset(x, g_bg_y[4]);
    }
    if ((plane & 0x20) != 0) {
        g_bg_x[5] = x;
        G2S_SetBG1Offset(x, g_bg_y[5]);
    }
    if ((plane & 0x40) != 0) {
        g_bg_x[6] = x;
        G2S_SetBG2Offset(x, g_bg_y[6]);
    }
    if ((plane & 0x80) != 0) {
        g_bg_x[7] = x;
        G2S_SetBG3Offset(x, g_bg_y[7]);
    }
}

void setBgPosY(s32 plane, s32 y) {
    if ((plane & 1) != 0) {
        g_bg_y[0] = y;
        G2_SetBG0Offset(g_bg_x[0], y);
    }
    if ((plane & 2) != 0) {
        g_bg_y[1] = y;
        G2_SetBG1Offset(g_bg_x[1], y);
    }
    if ((plane & 4) != 0) {
        g_bg_y[2] = y;
        G2_SetBG2Offset(g_bg_x[2], y);
    }
    if ((plane & 8) != 0) {
        g_bg_y[3] = y;
        G2_SetBG3Offset(g_bg_x[3], y);
    }
    if ((plane & 0x10) != 0) {
        g_bg_y[4] = y;
        G2S_SetBG0Offset(g_bg_x[4], y);
    }
    if ((plane & 0x20) != 0) {
        g_bg_y[5] = y;
        G2S_SetBG1Offset(g_bg_x[5], y);
    }
    if ((plane & 0x40) != 0) {
        g_bg_y[6] = y;
        G2S_SetBG2Offset(g_bg_x[6], y);
    }
    if ((plane & 0x80) != 0) {
        g_bg_y[7] = y;
        G2S_SetBG3Offset(g_bg_x[7], y);
    }
}

void setBgMosaic(s32 plane, bool32 value) {
    if ((plane & 1) != 0) {
        G2_BG0Mosaic(value);
    }
    if ((plane & 2) != 0) {
        G2_BG1Mosaic(value);
    }
    if ((plane & 4) != 0) {
        G2_BG2Mosaic(value);
    }
    if ((plane & 8) != 0) {
        G2_BG3Mosaic(value);
    }
    if ((plane & 0x10) != 0) {
        G2S_BG0Mosaic(value);
    }
    if ((plane & 0x20) != 0) {
        G2S_BG1Mosaic(value);
    }
    if ((plane & 0x40) != 0) {
        G2S_BG2Mosaic(value);
    }
    if ((plane & 0x80) != 0) {
        G2S_BG3Mosaic(value);
    }
}

void setBgMosaicSize(s32 width, s32 height) {
    G2_SetBGMosaicSize(width, height);
    G2S_SetBGMosaicSize(width, height);
}

void setBgPrio(s32 plane, s32 prio) {
    if ((plane & 0x1) != 0) {
        g_bg_prio[0] = prio;
        G2_SetBG0Priority(prio);
    }
    if ((plane & 0x2) != 0) {
        g_bg_prio[1] = prio;
        G2_SetBG1Priority(prio);
    }
    if ((plane & 0x4) != 0) {
        g_bg_prio[2] = prio;
        G2_SetBG2Priority(prio);
    }
    if ((plane & 0x8) != 0) {
        g_bg_prio[3] = prio;
        G2_SetBG3Priority(prio);
    }
    if ((plane & 0x10) != 0) {
        g_bg_prio[4] = prio;
        G2S_SetBG0Priority(prio);
    }
    if ((plane & 0x20) != 0) {
        g_bg_prio[5] = prio;
        G2S_SetBG1Priority(prio);
    }
    if ((plane & 0x40) != 0) {
        g_bg_prio[6] = prio;
        G2S_SetBG2Priority(prio);
    }
    if ((plane & 0x80) != 0) {
        g_bg_prio[7] = prio;
        G2S_SetBG3Priority(prio);
    }
}

void setBgPrioReq(s32 plane, s32 prio) {
    if ((plane & 0x1) != 0) {
        g_bg_prio_req[0] = prio;
    }
    if ((plane & 0x2) != 0) {
        g_bg_prio_req[1] = prio;
    }
    if ((plane & 0x4) != 0) {
        g_bg_prio_req[2] = prio;
    }
    if ((plane & 0x8) != 0) {
        g_bg_prio_req[3] = prio;
    }
    if ((plane & 0x10) != 0) {
        g_bg_prio_req[4] = prio;
    }
    if ((plane & 0x20) != 0) {
        g_bg_prio_req[5] = prio;
    }
    if ((plane & 0x40) != 0) {
        g_bg_prio_req[6] = prio;
    }
    if ((plane & 0x80) != 0) {
        g_bg_prio_req[7] = prio;
    }
}

void setVisible(s32 plane, bool32 value) {
    if (value == false) {
        if ((plane & 0x1) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG0;
        }
        if ((plane & 0x2) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG1;
        }
        if ((plane & 0x4) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG2;
        }
        if ((plane & 0x8) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG3;
        }
        if ((plane & 0x100) != 0) {
            g_main_plane &= ~GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG0;
        }
        if ((plane & 0x20) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG1;
        }
        if ((plane & 0x40) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG2;
        }
        if ((plane & 0x80) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG3;
        }
        if ((plane & 0x200) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10f) != 0) {
            GX_SetVisiblePlane(g_main_plane);
        }
        if ((plane & 0x2f0) != 0) {
            GXS_SetVisiblePlane(g_sub_plane);
        }
    } else {
        if ((plane & 0x1) != 0) {
            g_main_plane |= GX_PLANEMASK_BG0;
        }
        if ((plane & 0x2) != 0) {
            g_main_plane |= GX_PLANEMASK_BG1;
        }
        if ((plane & 0x4) != 0) {
            g_main_plane |= GX_PLANEMASK_BG2;
        }
        if ((plane & 0x8) != 0) {
            g_main_plane |= GX_PLANEMASK_BG3;
        }
        if ((plane & 0x100) != 0) {
            g_main_plane |= GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG0;
        }
        if ((plane & 0x20) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG1;
        }
        if ((plane & 0x40) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG2;
        }
        if ((plane & 0x80) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG3;
        }
        if ((plane & 0x200) != 0) {
            g_sub_plane |= GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10f) != 0) {
            GX_SetVisiblePlane(g_main_plane);
        }
        if ((plane & 0x2f0) != 0) {
            GXS_SetVisiblePlane(g_sub_plane);
        }
    }
}

void setVisibleReq(s32 plane, bool32 value) {
    if (value == 0) {
        if ((plane & 0x1) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG0;
        }
        if ((plane & 0x2) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG1;
        }
        if ((plane & 0x4) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG2;
        }
        if ((plane & 0x8) != 0) {
            g_main_plane &= ~GX_PLANEMASK_BG3;
        }
        if ((plane & 0x100) != 0) {
            g_main_plane &= ~GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG0;
        }
        if ((plane & 0x20) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG1;
        }
        if ((plane & 0x40) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG2;
        }
        if ((plane & 0x80) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_BG3;
        }
        if ((plane & 0x200) != 0) {
            g_sub_plane &= ~GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10f) != 0) {
            g_main_plane_req = 1;
        }
        if ((plane & 0x2f0) != 0) {
            g_sub_plane_req = 1;
        }
    } else {
        if ((plane & 0x1) != 0) {
            g_main_plane |= GX_PLANEMASK_BG0;
        }
        if ((plane & 0x2) != 0) {
            g_main_plane |= GX_PLANEMASK_BG1;
        }
        if ((plane & 0x4) != 0) {
            g_main_plane |= GX_PLANEMASK_BG2;
        }
        if ((plane & 0x8) != 0) {
            g_main_plane |= GX_PLANEMASK_BG3;
        }
        if ((plane & 0x100) != 0) {
            g_main_plane |= GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG0;
        }
        if ((plane & 0x20) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG1;
        }
        if ((plane & 0x40) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG2;
        }
        if ((plane & 0x80) != 0) {
            g_sub_plane |= GX_PLANEMASK_BG3;
        }
        if ((plane & 0x200) != 0) {
            g_sub_plane |= GX_PLANEMASK_OBJ;
        }
        if ((plane & 0x10f) != 0) {
            g_main_plane_req = 1;
        }
        if ((plane & 0x2f0) != 0) {
            g_sub_plane_req = 1;
        }
    }
}

void putLCDC(bool32 main, bool32 sub) {
    waitVsync();
    if (main == false) {
        GX_DispOff();
    } else if (main == true) {
        GX_DispOn();
    }
    if (sub == false) {
        GXS_DispOff();
    } else if (sub == true) {
        GXS_DispOn();
    }
}

void setBGControl(s32 plane) {
    if ((plane & 0xf) != 0) {
        u8 mode = 0;
        if (g_bg_col_mode[3] == 2 || g_bg_col_mode[3] == 3) {
            if (g_bg_col_mode[2] == 2 || g_bg_col_mode[2] == 3) {
                mode = 5;
            } else {
                mode = 3;
            }
        } else if (g_bg_col_mode[2] == 2 || g_bg_col_mode[2] == 3) {
            mode = 5;
        }
        if (g_bg_mode[0] != mode) {
            g_bg_mode[0] = mode;
            if (mode == 0) {
                GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_0, GX_BG0_AS_2D);
            } else if (mode == 3) {
                GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_3, GX_BG0_AS_2D);
            } else if (mode == 5) {
                GX_SetGraphicsMode(GX_DISPMODE_GRAPHICS, GX_BGMODE_5, GX_BG0_AS_2D);
            }
        }
    }
    if ((plane & 0xf0) != 0) {
        u8 mode = 0;
        if (g_bg_col_mode[7] == 2 || g_bg_col_mode[7] == 3) {
            if (g_bg_col_mode[6] == 2 || g_bg_col_mode[6] == 3) {
                mode = 5;
            } else {
                mode = 3;
            }
        } else if (g_bg_col_mode[6] == 2 || g_bg_col_mode[6] == 3) {
            mode = 5;
        }
        if (g_bg_mode[1] != mode) {
            g_bg_mode[1] = mode;
            if (mode == 0) {
                GXS_SetGraphicsMode(GX_BGMODE_0);
            } else if (mode == 3) {
                GXS_SetGraphicsMode(GX_BGMODE_3);
            } else if (mode == 5) {
                GXS_SetGraphicsMode(GX_BGMODE_5);
            }
        }
    }
    if ((plane & 0x1) != 0) {
        G2_SetBG0Control(g_bg_scr_size[0], g_bg_col_mode[0], g_bg_scr_block[0], g_bg_cg_block[0],
                         GX_BG_EXTPLTT_01);
    }
    if ((plane & 0x2) != 0) {
        G2_SetBG1Control(g_bg_scr_size[1], g_bg_col_mode[1], g_bg_scr_block[1], g_bg_cg_block[1],
                         GX_BG_EXTPLTT_01);
    }
    if ((plane & 0x4) != 0) {
        if (g_bg_col_mode[2] == 2) {
            GXBGScrSize256Bmp scr_size = convSizeTo256Bmp(g_bg_scr_size[2]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[2]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[2]);
            G2_SetBG2Control256Bmp(scr_size, area_over, scr_base);
        } else if (g_bg_col_mode[2] == 3) {
            GXBGScrSize256Bmp scr_size = convSizeToDcBmp(g_bg_scr_size[2]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[2]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[2]);
            G2_SetBG2ControlDCBmp(scr_size, area_over, scr_base);
        } else {
            G2_SetBG2ControlText(g_bg_scr_size[2], g_bg_col_mode[2], g_bg_scr_block[2],
                                 g_bg_cg_block[2]);
        }
    }
    if ((plane & 0x8) != 0) {
        if (g_bg_col_mode[3] == 2) {
            GXBGScrSize256Bmp scr_size = convSizeTo256Bmp(g_bg_scr_size[3]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[3]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[3]);
            G2_SetBG3Control256Bmp(scr_size, area_over, scr_base);
        } else if (g_bg_col_mode[3] == 3) {
            GXBGScrSize256Bmp scr_size = convSizeToDcBmp(g_bg_scr_size[3]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[3]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[3]);
            G2_SetBG3ControlDCBmp(scr_size, area_over, scr_base);
        } else {
            G2_SetBG3ControlText(g_bg_scr_size[3], g_bg_col_mode[3], g_bg_scr_block[3],
                                 g_bg_cg_block[3]);
        }
    }
    if ((plane & 0x10) != 0) {
        G2S_SetBG0Control(g_bg_scr_size[4], g_bg_col_mode[4], g_bg_scr_block[4], g_bg_cg_block[4],
                          GX_BG_EXTPLTT_01);
    }
    if ((plane & 0x20) != 0) {
        G2S_SetBG1Control(g_bg_scr_size[5], g_bg_col_mode[5], g_bg_scr_block[5], g_bg_cg_block[5],
                          GX_BG_EXTPLTT_01);
    }
    if ((plane & 0x40) != 0) {
        if (g_bg_col_mode[6] == 2) {
            GXBGScrSize256Bmp scr_size = convSizeTo256Bmp(g_bg_scr_size[6]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[6]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[6]);
            G2S_SetBG2Control256Bmp(scr_size, area_over, scr_base);
        } else if (g_bg_col_mode[6] == 3) {
            GXBGScrSize256Bmp scr_size = convSizeToDcBmp(g_bg_scr_size[6]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[6]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[6]);
            G2_SetBG3ControlDCBmp(scr_size, area_over, scr_base);
        } else {
            G2S_SetBG2ControlText(g_bg_scr_size[6], g_bg_col_mode[6], g_bg_scr_block[6],
                                  g_bg_cg_block[6]);
        }
    }
    if ((plane & 0x80) != 0) {
        if (g_bg_col_mode[7] == 2) {
            GXBGScrSize256Bmp scr_size = convSizeTo256Bmp(g_bg_scr_size[7]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[7]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[7]);
            G2S_SetBG3Control256Bmp(scr_size, area_over, scr_base);
        } else if (g_bg_col_mode[7] == 3) {
            GXBGScrSize256Bmp scr_size = convSizeToDcBmp(g_bg_scr_size[7]);
            GXBGAreaOver area_over     = convAreaOver(g_bg_area_over[7]);
            GXBGBmpScrBase scr_base    = convBmpScr(g_bg_scr_block[7]);
            G2S_SetBG3ControlDCBmp(scr_size, area_over, scr_base);
        } else {
            G2S_SetBG3ControlText(g_bg_scr_size[7], g_bg_col_mode[7], g_bg_scr_block[7],
                                  g_bg_cg_block[7]);
        }
    }
}

GXBGScrSize256Bmp convSizeTo256Bmp(u8 size) {
    if (size == 0) {
        return GX_BG_SCRSIZE_256BMP_256x256;
    } else if (size == 1) {
        return GX_BG_SCRSIZE_256BMP_512x256;
    } else if (size == 3) {
        return GX_BG_SCRSIZE_256BMP_512x512;
    }
    return GX_BG_SCRSIZE_256BMP_128x128;
}

GXBGScrSizeDcBmp convSizeToDcBmp(u8 size) {
    if (size == 0) {
        return GX_BG_SCRSIZE_DCBMP_256x256;
    } else if (size == 1) {
        return GX_BG_SCRSIZE_DCBMP_512x256;
    } else if (size == 3) {
        return GX_BG_SCRSIZE_DCBMP_512x512;
    }
    return GX_BG_SCRSIZE_DCBMP_128x128;
}

GXBGAreaOver convAreaOver(bool32 param1) {
    if (param1) {
        return GX_BG_AREAOVER_REPEAT;
    }
    return GX_BG_AREAOVER_XLU;
}

GXBGBmpScrBase convBmpScr(u8 scr) {
    switch (scr) {
        default:
        case 0:
            return GX_BG_BMPSCRBASE_0x00000;
        case 8:
            return GX_BG_BMPSCRBASE_0x04000;
        case 16:
            return GX_BG_BMPSCRBASE_0x08000;
        case 24:
            return GX_BG_BMPSCRBASE_0x0c000;
        case 32:
            return GX_BG_BMPSCRBASE_0x10000;
        case 33:
            return GX_BG_BMPSCRBASE_0x14000;
        case 34:
            return GX_BG_BMPSCRBASE_0x18000;
        case 35:
            return GX_BG_BMPSCRBASE_0x1c000;
        case 36:
            return GX_BG_BMPSCRBASE_0x20000;
        case 37:
            return GX_BG_BMPSCRBASE_0x24000;
        case 38:
            return GX_BG_BMPSCRBASE_0x28000;
        case 39:
            return GX_BG_BMPSCRBASE_0x2c000;
        case 40:
            return GX_BG_BMPSCRBASE_0x30000;
        case 41:
            return GX_BG_BMPSCRBASE_0x34000;
        case 42:
            return GX_BG_BMPSCRBASE_0x38000;
        case 43:
            return GX_BG_BMPSCRBASE_0x3c000;
        case 44:
            return GX_BG_BMPSCRBASE_0x40000;
        case 45:
            return GX_BG_BMPSCRBASE_0x44000;
        case 46:
            return GX_BG_BMPSCRBASE_0x48000;
        case 47:
            return GX_BG_BMPSCRBASE_0x4c000;
        case 48:
            return GX_BG_BMPSCRBASE_0x50000;
        case 49:
            return GX_BG_BMPSCRBASE_0x54000;
        case 50:
            return GX_BG_BMPSCRBASE_0x58000;
        case 51:
            return GX_BG_BMPSCRBASE_0x5c000;
        case 52:
            return GX_BG_BMPSCRBASE_0x60000;
        case 53:
            return GX_BG_BMPSCRBASE_0x64000;
        case 54:
            return GX_BG_BMPSCRBASE_0x68000;
        case 55:
            return GX_BG_BMPSCRBASE_0x6c000;
        case 56:
            return GX_BG_BMPSCRBASE_0x70000;
        case 57:
            return GX_BG_BMPSCRBASE_0x74000;
        case 58:
            return GX_BG_BMPSCRBASE_0x78000;
        case 59:
            return GX_BG_BMPSCRBASE_0x7c000;
    }
    return GX_BG_BMPSCRBASE_0x00000;
}

void readFileToVRAM(s32 id, s32 param2, u32 offset) {
    void *ptr;
    u32 size = readFile(id, &ptr);
    readPtrToVRAM(ptr, size, param2, offset);
}

void readPtrToVRAM(void *ptr, u32 size, s32 param3, u32 offset) {
    if (param3 == 0x8) {
        MI_CpuCopy8(ptr, g_fade_pal[0] + offset, size);
        g_fade_req[0] = 1;
        execFadeCalc();
        transToPal();
    } else if (param3 == 0x11) {
        MI_CpuCopy8(ptr, g_fade_pal[2] + offset, size);
        g_fade_req[2] = 1;
        execFadeCalc();
        transToPal();
    } else if (param3 == 0x13) {
        MI_CpuCopy8(ptr, g_fade_pal[1] + offset, size);
        g_fade_req[1] = 1;
        execFadeCalc();
        transToPal();
    } else if (param3 == 0x15) {
        MI_CpuCopy8(ptr, g_fade_pal[3] + offset, size);
        g_fade_req[3] = 1;
        execFadeCalc();
        transToPal();
    } else {
        transToVRAM(param3, ptr, size, offset);
    }
    freeBDS(ptr);
}

void transToVRAM(s32 param1, void *ptr, u32 size, u32 offset) {
    switch (param1) {
        case 0:
            GX_LoadBG0Char(ptr, offset, size);
            break;
        case 1:
            GX_LoadBG0Scr(ptr, offset, size);
            break;
        case 2:
            GX_LoadBG1Char(ptr, offset, size);
            break;
        case 3:
            GX_LoadBG1Scr(ptr, offset, size);
            break;
        case 4:
            if (g_bg_col_mode[2] == 2 || g_bg_col_mode[2] == 3) {
                GX_LoadBG2Bmp(ptr, offset, size);
            } else {
                GX_LoadBG2Char(ptr, offset, size);
            }
            break;
        case 5:
            GX_LoadBG2Bmp(ptr, offset, size);
            break;
        case 6:
            if (g_bg_col_mode[3] == 2 || g_bg_col_mode[3] == 3) {
                GX_LoadBG3Bmp(ptr, offset, size);
            } else {
                GX_LoadBG3Char(ptr, offset, size);
            }
            break;
        case 7:
            GX_LoadBG3Bmp(ptr, offset, size);
            break;
        case 9:
            GXS_LoadBG0Char(ptr, offset, size);
            break;
        case 10:
            GXS_LoadBG0Scr(ptr, offset, size);
            break;
        case 11:
            GXS_LoadBG1Char(ptr, offset, size);
            break;
        case 12:
            GXS_LoadBG1Scr(ptr, offset, size);
            break;
        case 13:
            if (g_bg_col_mode[6] == 2 || g_bg_col_mode[6] == 3) {
                GXS_LoadBG2Bmp(ptr, offset, size);
            } else {
                GXS_LoadBG2Char(ptr, offset, size);
            }
            break;
        case 14:
            GXS_LoadBG2Bmp(ptr, offset, size);
            break;
        case 15:
            if (g_bg_col_mode[7] == 2 || g_bg_col_mode[7] == 3) {
                GXS_LoadBG3Bmp(ptr, offset, size);
            } else {
                GXS_LoadBG3Char(ptr, offset, size);
            }
            break;
        case 16:
            GXS_LoadBG3Bmp(ptr, offset, size);
            break;
        case 18:
            GX_LoadOBJ(ptr, offset, size);
            break;
        case 20:
            GXS_LoadOBJ(ptr, offset, size);
            break;
    }
}

void *createBmpPtr(s32 width, s32 height) {
    void *ptr = mallocBDS(width * height * 2 + 4);
    memcpyBDS(ptr, &width, 2);
    memcpyBDS(ptr + 2, &height, 2);
    memsetBDS(ptr + 4, 0xff, width * height * 2);
    return ptr;
}

void readBmpFileToVRAM(s32 id, s32 param2, u32 offset) {
    void *ptr;
    u16 width, height;
    readFile(id, &ptr);
    memcpyBDS(&width, ptr, 2);
    memcpyBDS(&height, ptr + 2, 2);
    transToVRAM(param2, ptr + 4, width * height * 2, offset);
    freeBDS(ptr);
}

void readBmpPtrToBmpPtr(void *src, void *dst) {
    u16 width, height;
    memcpyBDS(&width, src, 2);
    memcpyBDS(&height, src + 2, 2);
    readBmpPtrAreaToBmpPtrPos(src, 0, 0, width, height, dst, 0, 0);
}

void readBmpPtrToBmpPtrPos(void *src, void *dst, s32 x, s32 y) {
    u16 width, height;
    memcpyBDS(&width, src, 2);
    memcpyBDS(&height, src + 2, 2);
    readBmpPtrAreaToBmpPtrPos(src, 0, 0, width, height, dst, x, y);
}

void readBmpPtrAreaToBmpPtrPos(void *src, s32 src_x, s32 src_y, s32 src_width, s32 src_height,
                               void *dst, s32 dst_x, s32 dst_y) {
    u16 src_max_width;
    u16 src_max_height;
    u16 dst_max_width;
    u16 dst_max_height;
    s32 dst_width;
    s32 dst_height;

    memcpyBDS(&src_max_width, src, 2);
    memcpyBDS(&src_max_height, src + 2, 2);
    memcpyBDS(&dst_max_width, dst, 2);
    memcpyBDS(&dst_max_height, (u32) dst + 2, 2);

    if (src_x < 0) {
        src_width += src_x;
        src_x = 0;
        if (src_width < 0) {
            return;
        }
    }
    if (src_x + src_width > src_max_width) {
        src_width = src_max_width - src_x;
    }

    if (src_y < 0) {
        src_height += src_y;
        src_y = 0;
        if (src_height < 0) {
            return;
        }
    }
    if (src_y + src_height > src_max_height) {
        src_height = src_max_height - src_y;
    }

    if (dst_y < 0) {
        src_y      = src_y - dst_y;
        dst_height = src_height + dst_y;
        dst_y      = 0;
    } else {
        dst_height = src_height;
    }
    if (dst_y + dst_height > dst_max_height) {
        dst_height = dst_max_height - dst_y;
    }

    if (dst_x < 0) {
        src_x     = src_x - dst_x;
        dst_width = src_width + dst_x;
        dst_x     = 0;
    } else {
        dst_width = src_width;
    }
    if (dst_x + dst_width > dst_max_width) {
        dst_width = dst_max_width - dst_x;
    }

    if (dst_height > 0 && dst_width > 0) {
        void *read_ptr  = src + 4 + (src_y * src_max_width + src_x) * 2;
        void *write_ptr = (u32) dst + 4 + (dst_y * dst_max_width + dst_x) * 2;
        s32 y;
        for (y = 0; y < dst_height; ++y) {
            memcpyBDS(write_ptr, read_ptr, dst_width * 2);
            read_ptr += src_max_width * 2;
            write_ptr += dst_max_width * 2;
        }
        DC_FlushAll();
    }
}

void readAlphaPtrToBmpPtr(void *src, void *dst) {
    u16 width;
    u16 height;
    memcpyBDS(&width, src, 2);
    memcpyBDS(&height, src + 2, 2);
    readAlphaPtrAreaToBmpPtrPos(src, 0, 0, width, height, dst, 0, 0);
}

void readAlphaPtrToBmpPtrPos(void *src, void *dst, s32 x, s32 y) {
    u16 width;
    u16 height;
    memcpyBDS(&width, src, 2);
    memcpyBDS(&height, src + 2, 2);
    readAlphaPtrAreaToBmpPtrPos(src, 0, 0, width, height, dst, x, y);
}

void readAlphaPtrAreaToBmpPtrPos(void *src, s32 src_x, s32 src_y, s32 src_width, s32 src_height,
                                 void *dst, s32 dst_x, s32 dst_y) {
    u8 *alpha_ptr;
    u16 *read_ptr;
    u16 *write_ptr;
    u8 *prev_alpha_ptr;
    u16 *prev_read_ptr;
    u16 *prev_write_ptr;
    u16 src_max_width;
    u16 src_max_height;
    u16 dst_max_width;
    u16 dst_max_height;
    s32 x;
    s32 y;
    s32 dst_width;
    s32 dst_height;

    memcpyBDS(&src_max_width, src, 2);
    memcpyBDS(&src_max_height, src + 2, 2);
    memcpyBDS(&dst_max_width, dst, 2);
    memcpyBDS(&dst_max_height, (u32) dst + 2, 2);

    if (src_x < 0) {
        src_width += src_x;
        src_x = 0;
        if (src_width < 0) {
            return;
        }
    }
    if (src_x + src_width > src_max_width) {
        src_width = src_max_width - src_x;
    }

    if (src_y < 0) {
        src_height += src_y;
        src_y = 0;
        if (src_height < 0) {
            return;
        }
    }
    if (src_y + src_height > src_max_height) {
        src_height = src_max_height - src_y;
    }

    if (dst_y < 0) {
        src_y -= dst_y;
        dst_height = src_height + dst_y;
        dst_y      = 0;
    } else {
        dst_height = src_height;
    }
    if (dst_y + dst_height > dst_max_height) {
        dst_height = dst_max_height - dst_y;
    }

    if (dst_x < 0) {
        src_x -= dst_x;
        dst_width = src_width + dst_x;
        dst_x     = 0;
    } else {
        dst_width = src_width;
    }
    if (dst_x + dst_width > dst_max_width) {
        dst_width = dst_max_width - dst_x;
    }

    if (dst_height > 0 && dst_width > 0) {
        read_ptr  = src + 4 + (src_y * src_max_width + src_x) * 2;
        write_ptr = (u32) dst + 4 + (dst_y * dst_max_width + dst_x) * 2;
        alpha_ptr = src + 4 + src_max_width * src_max_height * 2 + src_y * src_max_width + src_x;
        for (y = 0; y < dst_height; ++y) {
            prev_write_ptr = write_ptr;
            prev_read_ptr  = read_ptr;
            prev_alpha_ptr = alpha_ptr;
            for (x = 0; x < dst_width; ++x) {
                u32 src_a = *alpha_ptr;
                if (src_a == 255) {
                    *write_ptr = *read_ptr;
                } else if (src_a != 0) {
                    u32 src_r  = *read_ptr & 0x7c00;
                    u32 src_g  = *read_ptr & 0x3e0;
                    u32 src_b  = *read_ptr & 0x1f;
                    u32 dst_r  = *write_ptr & 0x7c00;
                    u32 dst_g  = *write_ptr & 0x3e0;
                    u32 dst_b  = *write_ptr & 0x1f;
                    u32 dst_a  = 255 - src_a;
                    src_r      = (src_r * src_a / 255 + dst_r * dst_a / 255) & 0x7c00;
                    src_g      = (src_g * src_a / 255 + dst_g * dst_a / 255) & 0x3e0;
                    src_b      = (src_b * src_a / 255 + dst_b * dst_a / 255) & 0x1f;
                    *write_ptr = src_r | src_g | src_b | 0x8000;
                }
                read_ptr++;
                write_ptr++;
                alpha_ptr++;
            }
            read_ptr  = prev_read_ptr + src_max_width;
            write_ptr = prev_write_ptr + dst_max_width;
            alpha_ptr = prev_alpha_ptr + src_max_width;
        }
        DC_FlushAll();
    }
}

void setBmpTextColor(s32 index, u16 col) {
    g_bmp_font_color[index] = col;
}

void setTextToBmpPtrPos(void *dst, char *text, s32 text_size, u8 param4, s32 dst_x, s32 dst_y) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 size;
    s32 code;
    char *text_ptr;
    u8 *alpha_ptr;
    u8 *buf;
    u8 mask;
    u8 index;
    u8 glyph[128];
    u16 *color_ptr;
    u16 width;
    u16 height;

    if (g_font_type == 99) {
        return;
    }

    if (g_font_type <= 2) {
        size = 16;
    } else {
        size = 12;
    }

    width  = text_size * 8;
    height = 16;
    buf    = mallocBDS(width * height * 2 + width * height + 4);
    memsetBDS(buf, 0, width * height * 2 + width * height + 4);
    memcpyBDS(buf, &width, 2);
    memcpyBDS(buf + 2, &height, 2);

    color_ptr = buf + 4;
    alpha_ptr = buf + 4 + width * height * 2;

    text_ptr = text;
    if (g_font_type < 6 || 11 < g_font_type) {
        if (g_font_type == 0 || g_font_type == 3) {
            for (i = 0; i < text_size / 2; ++i) {
                code = getFontCode(&text_ptr);
                FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 32, 0);
                FS_ReadFile(&g_font_fsfile, glyph, 32);

                for (y = 0; y < 8; ++y) {
                    mask = 1;
                    for (x = 0; x < 8; ++x) {
                        if ((glyph[y] & mask) != 0) {
                            *(color_ptr + y * width + x + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + y * width + x + i * size) = 255;
                        } else {
                            *(color_ptr + y * width + x + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + y * width + x + i * size) = 0;
                        }

                        if ((glyph[y + 8] & mask) != 0) {
                            *(color_ptr + y * width + (x + 8) + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + y * width + (x + 8) + i * size) = 255;
                        } else {
                            *(color_ptr + y * width + (x + 8) + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + y * width + (x + 8) + i * size) = 0;
                        }

                        if ((glyph[y + 16] & mask) != 0) {
                            *(color_ptr + (y + 8) * width + x + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + (y + 8) * width + x + i * size) = 255;
                        } else {
                            *(color_ptr + (y + 8) * width + x + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + (y + 8) * width + x + i * size) = 0;
                        }

                        if ((glyph[y + 24] & mask) != 0) {
                            *(color_ptr + (y + 8) * width + (x + 8) + i * size) =
                                g_bmp_font_color[1];
                            *(alpha_ptr + (y + 8) * width + (x + 8) + i * size) = 255;
                        } else {
                            *(color_ptr + (y + 8) * width + (x + 8) + i * size) =
                                g_bmp_font_color[0];
                            *(alpha_ptr + (y + 8) * width + (x + 8) + i * size) = 0;
                        }

                        mask <<= 1;
                    }
                }
            }
        } else {
            if (g_font_type == 1 || g_font_type == 4) {
                for (i = 0; i < text_size / 2; ++i) {
                    code = getFontCode(&text_ptr);
                    FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 64, 0);
                    FS_ReadFile(&g_font_fsfile, glyph, 64);

                    x = 0;
                    y = 0;
                    for (j = 0; j < 64; ++j) {
                        index                                   = glyph[j] & 0x3;
                        *(color_ptr + y * width + x + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + x + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + x + i * size) = 255;
                        }

                        index                                         = (glyph[j] & 0xc) >> 2;
                        *(color_ptr + y * width + (x + 1) + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + (x + 1) + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + (x + 1) + i * size) = 255;
                        }

                        index                                         = (glyph[j] & 0x30) >> 4;
                        *(color_ptr + y * width + (x + 2) + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + (x + 2) + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + (x + 2) + i * size) = 255;
                        }

                        index                                         = (glyph[j] & 0xc0) >> 6;
                        *(color_ptr + y * width + (x + 3) + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + (x + 3) + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + (x + 3) + i * size) = 255;
                        }

                        x += 4;
                        if (x == 8 || x == 16) {
                            y++;
                            x -= 8;
                            if (y == 8 || y == 16) {
                                if (x == 0) {
                                    y -= 8;
                                    x += 8;
                                } else {
                                    x = 0;
                                }
                            }
                        }
                    }
                }
            } else {
                for (i = 0; i < text_size / 2; ++i) {
                    code = getFontCode(&text_ptr);
                    FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 128, 0);
                    FS_ReadFile(&g_font_fsfile, glyph, 128);

                    x = 0;
                    y = 0;
                    for (j = 0; j < 64; ++j) {
                        index                                   = glyph[j] & 0xf;
                        *(color_ptr + y * width + x + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + x + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + x + i * size) = 255;
                        }

                        index                                         = (glyph[j] & 0xf0) >> 4;
                        *(color_ptr + y * width + (x + 1) + i * size) = g_bmp_font_color[index];
                        if (index == 0) {
                            *(alpha_ptr + y * width + (x + 1) + i * size) = 0;
                        } else {
                            *(alpha_ptr + y * width + (x + 1) + i * size) = 255;
                        }

                        x += 2;
                        if (x == 8 || x == 16) {
                            y = y + 1;
                            x -= 8;
                            if (y == 8 || y == 16) {
                                if (x == 0) {
                                    y = 0;
                                    x += 8;
                                } else {
                                    x = 0;
                                }
                            }
                        }
                    }
                }
            }
        }
    }
    DC_FlushAll();
    readAlphaPtrToBmpPtrPos(buf, dst, dst_x, dst_y);
    freeBDS(buf);
}

void setCodeToBmpPtrPos(void *dst, char *text, s32 text_size, u8 param4, s32 dst_x, s32 dst_y) {
    s32 i;
    s32 j;
    s32 x;
    s32 y;
    s32 size;
    s32 code;
    u16 *text_ptr;
    u8 *alpha_ptr;
    u8 *buf;
    u8 mask;
    u8 index;
    u8 glyph[128];
    u16 *color_ptr;
    u16 width;
    u16 height;

    if (g_font_type == 99) {
        return;
    }

    if (g_font_type <= 2) {
        size = 16;
    } else {
        size = 12;
    }

    width  = text_size * 8;
    height = 16;
    buf    = mallocBDS(width * height * 2 + width * height + 4);
    memsetBDS(buf, 0, width * height * 2 + width * height + 4);
    memcpyBDS(buf, &width, 2);
    memcpyBDS(buf + 2, &height, 2);

    color_ptr = buf + 4;
    alpha_ptr = buf + 4 + width * height * 2;

    text_ptr = text;
    if ((g_font_type < 6) || (11 < g_font_type)) {
        if (g_font_type == 0 || g_font_type == 3) {
            for (i = 0; i < text_size / 2; ++i) {
                code = *text_ptr;
                FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 32, 0);
                FS_ReadFile(&g_font_fsfile, glyph, 32);

                for (y = 0; y < 8; ++y) {
                    mask = 1;
                    for (x = 0; x < 8; ++x) {
                        if ((glyph[y] & mask) != 0) {
                            *(color_ptr + y * width + x + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + y * width + x + i * size) = 255;
                        } else {
                            *(color_ptr + y * width + x + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + y * width + x + i * size) = 0;
                        }

                        if ((glyph[y + 8] & mask) != 0) {
                            *(color_ptr + y * width + (x + 8) + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + y * width + (x + 8) + i * size) = 255;
                        } else {
                            *(color_ptr + y * width + (x + 8) + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + y * width + (x + 8) + i * size) = 0;
                        }

                        if ((glyph[y + 16] & mask) != 0) {
                            *(color_ptr + (y + 8) * width + x + i * size) = g_bmp_font_color[1];
                            *(alpha_ptr + (y + 8) * width + x + i * size) = 255;
                        } else {
                            *(color_ptr + (y + 8) * width + x + i * size) = g_bmp_font_color[0];
                            *(alpha_ptr + (y + 8) * width + x + i * size) = 0;
                        }

                        if ((glyph[y + 24] & mask) != 0) {
                            *(color_ptr + (y + 8) * width + (x + 8) + i * size) =
                                g_bmp_font_color[1];
                            *(alpha_ptr + (y + 8) * width + (x + 8) + i * size) = 255;
                        } else {
                            *(color_ptr + (y + 8) * width + (x + 8) + i * size) =
                                g_bmp_font_color[0];
                            *(alpha_ptr + (y + 8) * width + (x + 8) + i * size) = 0;
                        }

                        mask <<= 1;
                    }
                }
                text_ptr++;
            }
        } else if (g_font_type == 1 || g_font_type == 4) {
            for (i = 0; i < text_size / 2; ++i) {
                code = *text_ptr;
                FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 64, 0);
                FS_ReadFile(&g_font_fsfile, glyph, 64);

                x = 0;
                y = 0;
                for (j = 0; j < 64; ++j) {
                    index                                   = glyph[j] & 0x3;
                    *(color_ptr + y * width + x + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + x + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + x + i * size) = 255;
                    }

                    index                                         = (glyph[j] & 0xc) >> 2;
                    *(color_ptr + y * width + (x + 1) + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + (x + 1) + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + (x + 1) + i * size) = 255;
                    }

                    index                                         = (glyph[j] & 0x30) >> 4;
                    *(color_ptr + y * width + (x + 2) + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + (x + 2) + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + (x + 2) + i * size) = 255;
                    }

                    index                                         = (glyph[j] & 0xc0) >> 6;
                    *(color_ptr + y * width + (x + 3) + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + (x + 3) + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + (x + 3) + i * size) = 255;
                    }

                    x += 4;
                    if (x == 8 || x == 16) {
                        y++;
                        x -= 8;
                        if (y == 8 || y == 16) {
                            if (x == 0) {
                                y -= 8;
                                x += 8;
                            } else {
                                x = 0;
                            }
                        }
                    }
                }
                text_ptr++;
            }
        } else {
            for (i = 0; i < text_size / 2; ++i) {
                code = *text_ptr;
                FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 128, 0);
                FS_ReadFile(&g_font_fsfile, glyph, 128);

                x = i * 16;
                y = 0;
                for (j = 0; j < 64; j++) {
                    index                                   = glyph[j] & 0xf;
                    *(color_ptr + y * width + x + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + x + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + x + i * size) = 255;
                    }

                    index                                         = (glyph[j] & 0xf0) >> 4;
                    *(color_ptr + y * width + (x + 1) + i * size) = g_bmp_font_color[index];
                    if (index == 0) {
                        *(alpha_ptr + y * width + (x + 1) + i * size) = 0;
                    } else {
                        *(alpha_ptr + y * width + (x + 1) + i * size) = 255;
                    }

                    x += 2;
                    if (x == 8 || x == 16) {
                        y = y + 1;
                        x -= 8;
                        if (y == 8 || y == 16) {
                            if (x == 0) {
                                y = 0;
                                x += 8;
                            } else {
                                x = 0;
                            }
                        }
                    }
                }
                text_ptr++;
            }
        }
    }
    DC_FlushAll();
    readAlphaPtrToBmpPtrPos(buf, dst, dst_x, dst_y);
    freeBDS(buf);
}

void setObjCharMap(s32 plane, s32 ch) {
    GXOBJVRamModeChar mode;
    if (ch == 2) {
        mode = GX_OBJVRAMMODE_CHAR_1D_64K;
    } else if (ch == 4) {
        mode = GX_OBJVRAMMODE_CHAR_1D_128K;
    } else if (ch == 8) {
        mode = GX_OBJVRAMMODE_CHAR_1D_256K;
    } else {
        mode = GX_OBJVRAMMODE_CHAR_1D_32K;
    }
    if (plane & 0x100) {
        GX_SetOBJVRamModeChar(mode);
    }
    if (plane & 0x200) {
        GXS_SetOBJVRamModeChar(mode);
    }
}

void setFadeSystem(s32 layers, s32 index, bool32 use) {
    u32 mask = 1;
    u16 bit  = 1 << index;
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_use); ++i) {
        if ((layers & mask) != 0) {
            if (use) {
                g_fade_use[i] |= bit;
            } else {
                g_fade_use[i] &= ~bit;
            }
        }
        mask <<= 1;
    }
}

void resetFade(s32 layers, s32 fade) {
    u32 mask = 1;
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_now); ++i) {
        if ((layers & mask) != 0) {
            g_fade_count[i] = -1;
            g_fade_req[1]   = 1;
            if (fade == 0) {
                g_fade_now[i] = 32;
            } else if (fade == 1) {
                g_fade_now[i] = 0;
            } else if (fade == 2) {
                g_fade_now[i] = 64;
            } else if (fade == 3) {
                g_fade_now[i] = 16;
            }
        }
        mask <<= 1;
    }
}

void setFade(s32 layers, s32 fade, s32 time) {
    u32 mask = 1;
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_start); ++i) {
        if ((layers & mask) != 0) {
            g_fade_start[i] = g_fade_now[i];
            if (fade == 0) {
                g_fade_end[i] = 32;
            } else if (fade == 1) {
                g_fade_end[i] = 0;
            } else if (fade == 2) {
                g_fade_end[i] = 64;
            } else if (fade == 3) {
                g_fade_end[i] = 16;
            }
            g_fade_req[i]   = 1;
            g_fade_count[i] = 0;
            g_fade_time[i]  = time;
            g_fade_now[i]   = g_fade_start[i];
        }
        mask <<= 1;
    }
    execFadeCalc();
}

void setFadeFrom(s32 layers, s32 start, s32 end, s32 time) {
    u32 mask = 1;
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_start); ++i) {
        if ((layers & mask) != 0) {
            if (start == 0) {
                g_fade_start[i] = 32;
            } else if (start == 1) {
                g_fade_start[i] = 0;
            } else if (start == 2) {
                g_fade_start[i] = 64;
            } else if (start == 3) {
                g_fade_start[i] = 16;
            }
            if (end == 0) {
                g_fade_end[i] = 32;
            } else if (end == 1) {
                g_fade_end[i] = 0;
            } else if (end == 2) {
                g_fade_end[i] = 64;
            } else if (end == 3) {
                g_fade_end[i] = 16;
            }
            g_fade_req[i]   = 1;
            g_fade_count[i] = 0;
            g_fade_time[i]  = time;
            g_fade_now[i]   = g_fade_start[i];
        }
        mask <<= 1;
    }
    execFadeCalc();
}

void execFadeBlend(void) {
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_count); ++i) {
        if (g_fade_count[i] == -1) {
            continue;
        }
        g_fade_count[i]++;
        g_fade_now[i] = g_fade_start[i] +
                        (g_fade_count[i] * (g_fade_end[i] - g_fade_start[i])) / g_fade_time[i];
        g_fade_req[i] = 1;
        if (g_fade_count[i] == g_fade_time[i]) {
            g_fade_count[i] = -1;
        }
    }
    execFadeCalc();
}

void execFadeCalc(void) {
    u16 *read_ptr;
    u16 *write_ptr;
    u16 mask;
    s32 i;
    s32 j;
    s32 k;
    s32 r;
    s32 g;
    s32 b;

    for (i = 0; i < ARRAY_LEN(g_fade_now); ++i) {
        if (g_fade_req[i] != 1) {
            continue;
        }
        read_ptr  = (u16 *) g_fade_pal[i];
        write_ptr = (u16 *) g_fade_pal[i + 4];
        mask      = 1;
        if (g_fade_now[i] < 32) {
            for (j = 0; j < 16; ++j) {
                if ((g_fade_use[i] & mask) != 0) {
                    for (k = 0; k < 16; ++k) {
                        b          = (*read_ptr & 0x1f) * g_fade_now[i] / 32;
                        g          = (*read_ptr & 0x3e0) * g_fade_now[i] / 32;
                        r          = (*read_ptr & 0x7c00) * g_fade_now[i] / 32;
                        *write_ptr = (b & 0x1f) + (g & 0x3e0) + (r & 0x7c00);
                        read_ptr++;
                        write_ptr++;
                    }
                } else {
                    for (k = 0; k < 16; ++k) {
                        *write_ptr = *read_ptr;
                        read_ptr++;
                        write_ptr++;
                    }
                }
                mask = (u16) (mask << 1);
            }
        } else if (g_fade_now[i] > 32) {
            for (j = 0; j < 16; ++j) {
                if ((g_fade_use[i] & mask) != 0) {
                    for (k = 0; k < 16; ++k) {
                        b = *read_ptr & 0x1f;
                        g = (*read_ptr & 0x3e0) >> 5;
                        r = (*read_ptr & 0x7c00) >> 10;
                        b += (31 - b) * (g_fade_now[i] - 32) / 32;
                        g += (31 - g) * (g_fade_now[i] - 32) / 32;
                        r += (31 - r) * (g_fade_now[i] - 32) / 32;
                        *write_ptr = (b & 0x1f) + ((g << 5) & 0x3e0) + ((r << 10) & 0x7c00);
                        read_ptr++;
                        write_ptr++;
                    }
                } else {
                    for (k = 0; k < 16; ++k) {
                        *write_ptr = *read_ptr;
                        read_ptr++;
                        write_ptr++;
                    }
                }
                mask = (u16) (mask << 1);
            }
        } else {
            for (j = 0; j < 256; ++j) {
                *write_ptr = *read_ptr;
                read_ptr++;
                write_ptr++;
            }
        }
        g_fade_req[i] = 2;
    }
}

void transToPal(void) {
    if (g_fade_req[0] == 2) {
        GX_LoadBGPltt(g_fade_pal[4], 0, 512);
        g_fade_req[0] = 0;
    }
    if (g_fade_req[1] == 2) {
        GX_LoadOBJPltt(g_fade_pal[5], 0, 512);
        g_fade_req[1] = 0;
    }
    if (g_fade_req[2] == 2) {
        GXS_LoadBGPltt(g_fade_pal[6], 0, 512);
        g_fade_req[2] = 0;
    }
    if (g_fade_req[3] == 2) {
        GXS_LoadOBJPltt(g_fade_pal[7], 0, 512);
        g_fade_req[3] = 0;
    }
}

bool32 isFade(s32 layers) {
    u32 mask = 1;
    s32 i;
    for (i = 0; i < ARRAY_LEN(g_fade_count); ++i) {
        if ((layers & mask) != 0 && g_fade_count[i] != -1) {
            return true;
        }
        mask <<= 1;
    }
    return false;
}

void setAlpha(s32 src_plane, s32 dst_plane, s32 alpha) {
    s32 main_src_plane = GX_BLEND_PLANEMASK_NONE;
    s32 sub_src_plane  = GX_BLEND_PLANEMASK_NONE;
    s32 main_dst_plane = GX_BLEND_PLANEMASK_NONE;
    s32 sub_dst_plane  = GX_BLEND_PLANEMASK_NONE;

    if (src_plane & 0x1) {
        main_src_plane |= GX_BLEND_PLANEMASK_BG0;
    }
    if (src_plane & 0x2) {
        main_src_plane |= GX_BLEND_PLANEMASK_BG1;
    }
    if (src_plane & 0x4) {
        main_src_plane |= GX_BLEND_PLANEMASK_BG2;
    }
    if (src_plane & 0x8) {
        main_src_plane |= GX_BLEND_PLANEMASK_BG3;
    }
    if (src_plane & 0x100) {
        main_src_plane |= GX_BLEND_PLANEMASK_OBJ;
    }
    if (src_plane & 0x10) {
        sub_src_plane |= GX_BLEND_PLANEMASK_BG0;
    }
    if (src_plane & 0x20) {
        sub_src_plane |= GX_BLEND_PLANEMASK_BG1;
    }
    if (src_plane & 0x40) {
        sub_src_plane |= GX_BLEND_PLANEMASK_BG2;
    }
    if (src_plane & 0x80) {
        sub_src_plane |= GX_BLEND_PLANEMASK_BG3;
    }
    if (src_plane & 0x200) {
        sub_src_plane |= GX_BLEND_PLANEMASK_OBJ;
    }

    if (dst_plane & 0x1) {
        main_dst_plane |= GX_BLEND_PLANEMASK_BG0;
    }
    if (dst_plane & 0x2) {
        main_dst_plane |= GX_BLEND_PLANEMASK_BG1;
    }
    if (dst_plane & 0x4) {
        main_dst_plane |= GX_BLEND_PLANEMASK_BG2;
    }
    if (dst_plane & 0x8) {
        main_dst_plane |= GX_BLEND_PLANEMASK_BG3;
    }
    if (dst_plane & 0x100) {
        main_dst_plane |= GX_BLEND_PLANEMASK_OBJ;
    }
    if (dst_plane & 0x10) {
        sub_dst_plane |= GX_BLEND_PLANEMASK_BG0;
    }
    if (dst_plane & 0x20) {
        sub_dst_plane |= GX_BLEND_PLANEMASK_BG1;
    }
    if (dst_plane & 0x40) {
        sub_dst_plane |= GX_BLEND_PLANEMASK_BG2;
    }
    if (dst_plane & 0x80) {
        sub_dst_plane |= GX_BLEND_PLANEMASK_BG3;
    }
    if (dst_plane & 0x200) {
        sub_dst_plane |= GX_BLEND_PLANEMASK_OBJ;
    }

    alpha = MIN(16, alpha);
    if (main_src_plane != GX_BLEND_PLANEMASK_NONE || main_dst_plane != GX_BLEND_PLANEMASK_NONE) {
        if (alpha == -1) {
            G2_BlendNone();
        } else {
            G2_SetBlendAlpha(main_src_plane, main_dst_plane, alpha, 16 - alpha);
        }
    }
    if (sub_src_plane != GX_BLEND_PLANEMASK_NONE || sub_dst_plane != GX_BLEND_PLANEMASK_NONE) {
        if (alpha == -1) {
            G2S_BlendNone();
        } else {
            G2S_SetBlendAlpha(sub_src_plane, sub_dst_plane, alpha, 16 - alpha);
        }
    }
}

void setPalette(s32 palette, s32 index, void *ptr, s32 size) {
    OS_LockMutex(&g_mutex);
    if (palette == 0x8) {
        MI_DmaCopy16(3, ptr, g_fade_pal[0] + index * 32, size * 32);
        g_fade_req[0] = 1;
    } else if (palette == 0x11) {
        MI_DmaCopy16(3, ptr, g_fade_pal[2] + index * 32, size * 32);
        g_fade_req[2] = 1;
    } else if (palette == 0x13) {
        MI_DmaCopy16(3, ptr, g_fade_pal[1] + index * 32, size * 32);
        g_fade_req[1] = 1;
    } else if (palette == 0x15) {
        MI_DmaCopy16(3, ptr, g_fade_pal[3] + index * 32, size * 32);
        g_fade_req[3] = 1;
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setFileToPalette(s32 palette, s32 index, s32 id, s32 param4, s32 size) {
    void *ptr;
    readFile(id, &ptr);
    setPalette(palette, index, ptr + param4 * 32, size);
    freeBDS(ptr);
}

void setExtPalette(bool32 param1, bool32 param2, bool32 param3, bool32 param4) {
    if (param1) {
        if (param3) {
            GX_TrySetBankForBGExtPltt(GX_VRAM_BGEXTPLTT_01_F);
        } else if (!GX_TrySetBankForBGExtPltt(GX_VRAM_BGEXTPLTT_0123_FG)) {
            GX_TrySetBankForBGExtPltt(GX_VRAM_BGEXTPLTT_01_F);
        }
    } else {
        GX_ResetBankForBGExtPltt();
    }

    if (param2) {
        GX_TrySetBankForSubBGExtPltt(GX_VRAM_SUB_BGEXTPLTT_0123_H);
    } else {
        GX_ResetBankForSubBGExtPltt();
    }

    if (param3) {
        if (!GX_TrySetBankForOBJExtPltt(GX_VRAM_OBJEXTPLTT_0_G)) {
            GX_TrySetBankForOBJExtPltt(GX_VRAM_OBJEXTPLTT_0_F);
        }
    } else {
        GX_ResetBankForOBJExtPltt();
    }

    if (param4) {
        GX_TrySetBankForSubOBJExtPltt(GX_VRAM_SUB_OBJEXTPLTT_0_I);
    } else {
        GX_ResetBankForSubOBJExtPltt();
    }
}

void setFileToExtPalette(s32 palette, s32 index, s32 id) {
    void *ptr;
    u32 size = readFile(id, &ptr);
    if (palette == 0x8) {
        GX_BeginLoadBGExtPltt();
        GX_LoadBGExtPltt(ptr, 256 * index * sizeof(u16), size);
        GX_EndLoadBGExtPltt();
    } else if (palette == 0x11) {
        GXS_BeginLoadBGExtPltt();
        GXS_LoadBGExtPltt(ptr, 256 * index * sizeof(u16), size);
        GXS_EndLoadBGExtPltt();
    } else if (palette == 0x13) {
        GX_BeginLoadOBJExtPltt();
        GX_LoadOBJExtPltt(ptr, 256 * index * sizeof(u16), size);
        GX_EndLoadOBJExtPltt();
    } else if (palette == 0x15) {
        GXS_BeginLoadOBJExtPltt();
        GXS_LoadOBJExtPltt(ptr, 256 * index * sizeof(u16), size);
        GXS_EndLoadOBJExtPltt();
    }
    freeBDS(ptr);
}

void setObjData(s32 index, void *dst, s32 size) {
    OS_LockMutex(&g_mutex);
    if (index < 128) {
        MI_DmaCopy32(3, dst, &g_main_oam[index], sizeof(GXOamAttr) * size);
    } else {
        MI_DmaCopy32(3, dst, &g_sub_oam[index - 128], sizeof(GXOamAttr) * size);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPos(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        G2_GetOBJPosition(oam + i, &x, &y);
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 192;
        }
        G2_SetOBJPosition(oam + i, x, y);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataChar(s32 index, void *dst, s32 size, s32 ch) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        u32 char_name = G2_GetOBJCharName(oam + i) + ch;
        G2_SetOBJCharName(oam + i, char_name);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPal(s32 index, void *dst, s32 size, s32 palette) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        u32 color      = G2_GetOBJColorParam(oam + i) + palette;
        GXOamMode mode = G2_GetOBJMode((volatile GXOamAttr *) oam + i);
        G2_SetOBJMode(oam + i, mode, color);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPosChar(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y, s32 ch) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        u32 char_name;
        G2_GetOBJPosition(oam + i, &x, &y);
        char_name = G2_GetOBJCharName(oam + i) + ch;
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 192;
        }
        G2_SetOBJPosition(oam + i, x, y);
        G2_SetOBJCharName(oam + i, char_name);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPosPal(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y, s32 palette) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        u32 color;
        GXOamMode mode;
        G2_GetOBJPosition(oam + i, &x, &y);
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 256; // bug?
        }
        G2_SetOBJPosition(oam + i, x, y);
        color = G2_GetOBJColorParam(oam + i) + palette;
        mode  = G2_GetOBJMode(oam + i);
        G2_SetOBJMode(oam + i, mode, color);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataCharPal(s32 index, void *dst, s32 size, s32 ch, s32 palette) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        u32 color;
        GXOamMode mode;
        u32 char_name = G2_GetOBJCharName(oam + i) + ch;
        G2_SetOBJCharName(oam + i, char_name);
        color = G2_GetOBJColorParam(oam + i) + palette;
        mode  = G2_GetOBJMode((volatile GXOamAttr *) oam + i);
        G2_SetOBJMode(oam + i, mode, color);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPosCharPal(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y, s32 ch,
                          s32 palette) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        u32 color;
        GXOamMode mode;
        u32 char_name = G2_GetOBJCharName(oam + i) + ch;
        G2_SetOBJCharName(oam + i, char_name);
        color = G2_GetOBJColorParam(oam + i) + palette;
        mode  = G2_GetOBJMode((volatile GXOamAttr *) oam + i);
        G2_SetOBJMode(oam + i, mode, color);
        G2_GetOBJPosition(oam + i, &x, &y);
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 256; // bug?
        }
        G2_SetOBJPosition(oam + i, x, y);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPosAlpha(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        s32 color;
        G2_GetOBJPosition(oam + i, &x, &y);
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 192;
        }
        G2_SetOBJPosition(oam + i, x, y);
        color = G2_GetOBJColorParam(oam + i);
        G2_SetOBJMode(oam + i, GX_OAM_MODE_XLU, color);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjDataPosPalAlpha(s32 index, void *dst, s32 size, s32 dst_x, s32 dst_y, s32 palette) {
    s32 i;
    GXOamAttr *oam;

    OS_LockMutex(&g_mutex);
    if (index < 128) {
        oam = &g_main_oam[index];
    } else {
        oam = &g_sub_oam[index - 128];
    }

    MI_DmaCopy32(3, dst, oam, size * sizeof(GXOamAttr));
    DC_FlushAll();
    for (i = 0; i < size; ++i) {
        s32 x;
        s32 y;
        s32 color;
        G2_GetOBJPosition(oam + i, &x, &y);
        x += dst_x;
        y += dst_y;
        if (x <= -64 || x > 256) {
            x = 256;
        }
        if (y <= -64 || y > 192) {
            y = 256; // bug?
        }
        G2_SetOBJPosition(oam + i, x, y);
        color = G2_GetOBJColorParam(oam + i) + palette;
        G2_SetOBJMode(oam + i, GX_OAM_MODE_XLU, color);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void clearObjData(s32 index) {
    OS_LockMutex(&g_mutex);
    if (index == 0x102 || index == 0x100) {
        MI_DmaFill32(3, g_main_oam, 192, sizeof(GXOamAttr) * 128);
    }
    if (index == 0x102 || index == 0x101) {
        MI_DmaFill32(3, g_sub_oam, 192, sizeof(GXOamAttr) * 128);
    }
    if (index < 128) {
        MI_DmaFill32(3, &g_main_oam[index], 192, sizeof(GXOamAttr));
    } else if (index < 256) {
        MI_DmaFill32(3, &g_sub_oam[index - 128], 192, sizeof(GXOamAttr));
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void clearObjDatas(s32 index, s32 size) {
    OS_LockMutex(&g_mutex);
    if (index < 128) {
        MI_DmaFill32(3, &g_main_oam[index], 192, sizeof(GXOamAttr) * size);
    } else if (index < 256) {
        MI_DmaFill32(3, &g_sub_oam[index - 128], 192, sizeof(GXOamAttr) * size);
    }
    DC_FlushAll();
    OS_UnlockMutex(&g_mutex);
}

void setObjMosaicSize(s32 width, s32 height) {
    G2_SetOBJMosaicSize(width, height);
    G2S_SetOBJMosaicSize(width, height);
}

void initPad(void) {
    TPCalibrateParam calibrate_param;
    g_key_pad_data  = 0;
    g_key_trg_data  = 0;
    g_key_rep_data  = 0;
    g_key_rep_used  = PAD_ALL;
    g_key_rep       = 0;
    g_key_count     = 0;
    g_key_rep_time1 = 30;
    g_key_rep_time2 = 6;
    if (!TP_GetUserInfo(&calibrate_param)) {
        OS_Panic();
    }
    TP_SetCalibrateParam(&calibrate_param);
    g_tp_x            = 0;
    g_tp_y            = 0;
    g_tp_mode         = 0;
    g_tp_touch_before = false;
    g_tp_rect         = NULL;
    initTouchPenData();
}

void usePadRepeat(u16 pad, bool32 enable) {
    if (enable) {
        g_key_rep_used |= pad;
    } else {
        g_key_rep_used &= ~pad;
    }
}

void execPad(void) {
    u16 unk;
    u16 pad;
    TPData raw_sample;
    TPData calibrated_sample;

    pad            = PAD_Read();
    g_key_trg_data = (g_key_pad_data ^ pad) & pad;
    g_key_pad_data = pad;
    unk            = g_key_rep_used & pad;
    g_key_rep_data = 0;
    if (g_key_count == 0) {
        if (unk != 0) {
            g_key_rep_data = unk;
            g_key_rep      = unk;
            g_key_count    = 1;
            g_key_time     = g_key_rep_time1;
        }
    } else if (g_key_count == 1) {
        u16 unk2 = g_key_rep & PAD_BUTTON_ALL;
        u16 unk3 = unk & PAD_BUTTON_ALL;
        if (unk == 0) {
            g_key_rep_data = 0;
            g_key_rep      = 0;
            g_key_count    = 0;
        } else if (unk2 == unk3) {
            g_key_rep_data = 0;
            g_key_rep      = unk;
            g_key_time--;
            if (g_key_time == 0) {
                g_key_count = 2;
                g_key_time  = g_key_rep_time2;
            }
        } else {
            g_key_rep_data = unk;
            g_key_rep      = unk;
            g_key_time     = g_key_rep_time1;
        }
    } else {
        u16 unk2 = g_key_rep & PAD_BUTTON_ALL;
        u16 unk3 = unk & PAD_BUTTON_ALL;
        if (unk == 0) {
            g_key_rep_data = 0;
            g_key_rep      = 0;
            g_key_count    = 0;
        } else if (unk2 == unk3 || unk3 == 0) {
            g_key_rep = unk;
            g_key_time--;
            if (g_key_time == 0) {
                g_key_rep_data = unk;
                g_key_time     = g_key_rep_time2;
            } else {
                g_key_rep_data = 0;
            }
        } else {
            g_key_rep_data = unk;
            g_key_rep      = unk;
            g_key_time     = g_key_rep_time1;
            g_key_count    = 1;
        }
    }
    while (TP_RequestRawSampling(&raw_sample)) {
    }
    TP_GetCalibratedPoint(&calibrated_sample, &raw_sample);
    if (calibrated_sample.touch) {
        if (g_tp_touch_before) {
            g_tp_mode = 2;
        } else {
            g_tp_mode = 1;
        }
        g_tp_touch_before = true;
        switch (calibrated_sample.validity) {
            case TP_VALIDITY_VALID:
                g_tp_x = calibrated_sample.x;
                g_tp_y = calibrated_sample.y;
                break;
            case TP_VALIDITY_INVALID_X:
                g_tp_y = calibrated_sample.y;
                break;
            case TP_VALIDITY_INVALID_Y:
                g_tp_x = calibrated_sample.x;
                break;
            case TP_VALIDITY_INVALID_XY:
        }
    } else {
        if (g_tp_touch_before) {
            g_tp_mode = 3;
        } else {
            g_tp_mode = 0;
        }
        g_tp_touch_before = false;
    }
    execTouchPenKey();
    if (g_key_pad_data == (PAD_BUTTON_SELECT | PAD_BUTTON_START | PAD_BUTTON_R | PAD_BUTTON_L)) {
        OS_ResetSystem(1);
    }
}

u16 getPad(void) {
    return g_key_pad_data;
}

u16 getPadTrg(void) {
    return g_key_trg_data;
}

u16 getPadRep(void) {
    return g_key_rep_data;
}

u16 getTouchMode(void) {
    return g_tp_mode;
}

void getTouchPen(u16 *mode, u16 *x, u16 *y) {
    *mode = g_tp_mode;
    *x    = g_tp_x;
    *y    = g_tp_y;
}

void initTouchPenData(void) {
    g_tp_pause         = false;
    g_tp_double_move   = false;
    g_tp_key_trg       = false;
    g_tp_key_use       = true;
    g_tp_select        = -1;
    g_tp_old_select    = -1;
    g_tp_decide        = -1;
    g_tp_cursor_mode   = 0;
    g_tp_cursor_select = 0;
    g_tp_used_key      = 0xf9;
    g_tp_key_func[0]   = 0;
    g_tp_key_func[1]   = 0;
    g_tp_key_func[2]   = 0;
    g_tp_key_func[3]   = 0;
    g_tp_key_func[4]   = 0;
    g_tp_key_func[5]   = 0;
    g_tp_key_func[6]   = 1;
    g_tp_key_para[6]   = 1;
    g_tp_key_up        = PAD_KEY_UP;
    g_tp_key_down      = PAD_KEY_DOWN;
    g_tp_key_left      = PAD_KEY_LEFT;
    g_tp_key_right     = PAD_KEY_RIGHT;
    g_tp_key_a         = PAD_BUTTON_A | PAD_BUTTON_START;
    g_tp_item_num      = 0;
    g_tp_no_move       = false;
    if (g_tp_rect) {
        freeBDS(g_tp_rect);
        g_tp_rect = NULL;
    }
}

void execTouchPenKey(void) {
    u16 mode;
    u16 x;
    u16 y;
    u16 pad;
    s16 i;
    bool done;

    if (g_tp_item_num == 0) {
        return;
    }
    if (g_tp_pause) {
        return;
    }

    g_tp_old_select = g_tp_select;
    g_tp_no_move    = false;
    g_tp_decide     = -1;
    getTouchPen(&mode, &x, &y);
    if (g_tp_key_trg) {
        pad = getPadTrg();
    } else {
        pad = getPadRep();
    }
    if (mode == 3) {
        g_tp_cursor_mode = 0;
        g_tp_decide      = g_tp_select;
        g_tp_select      = -1;
    } else if (mode == 1 || mode == 2) {
        g_tp_select = -1;
        for (i = 0; i < g_tp_item_num; ++i) {
            if (x >= g_tp_rect[i * 8 + 0] && x < g_tp_rect[i * 8 + 0] + g_tp_rect[i * 8 + 2] &&
                y >= g_tp_rect[i * 8 + 1] && y < g_tp_rect[i * 8 + 1] + g_tp_rect[i * 8 + 3]) {
                g_tp_select = i;
                break;
            }
        }
    } else if (g_tp_key_use) {
        done = false;
        if ((pad & PAD_BUTTON_B) != 0) {
            if (g_tp_key_func[0] == 2) {
                g_tp_decide = g_tp_key_para[0];
            } else if (g_tp_key_func[0] == 3) {
                if (g_tp_select == g_tp_key_para[0]) {
                    g_tp_decide = g_tp_key_para[0];
                } else {
                    g_tp_select = g_tp_key_para[0];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_X) != 0) {
            if (g_tp_key_func[1] == 2) {
                g_tp_decide = g_tp_key_para[1];
            } else if (g_tp_key_func[1] == 3) {
                if (g_tp_select == g_tp_key_para[1]) {
                    g_tp_decide = g_tp_key_para[1];
                } else {
                    g_tp_select = g_tp_key_para[1];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_Y) != 0) {
            if (g_tp_key_func[2] == 2) {
                g_tp_decide = g_tp_key_para[2];
            } else if (g_tp_key_func[2] == 3) {
                if (g_tp_select == g_tp_key_para[2]) {
                    g_tp_decide = g_tp_key_para[2];
                } else {
                    g_tp_select = g_tp_key_para[2];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_L) != 0) {
            if (g_tp_key_func[3] == 2) {
                g_tp_decide = g_tp_key_para[3];
            } else if (g_tp_key_func[3] == 3) {
                if (g_tp_select == g_tp_key_para[3]) {
                    g_tp_decide = g_tp_key_para[3];
                } else {
                    g_tp_select = g_tp_key_para[3];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_R) != 0) {
            if (g_tp_key_func[4] == 2) {
                g_tp_decide = g_tp_key_para[4];
            } else if (g_tp_key_func[4] == 3) {
                if (g_tp_select == g_tp_key_para[4]) {
                    g_tp_decide = g_tp_key_para[4];
                } else {
                    g_tp_select = g_tp_key_para[4];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_SELECT) != 0) {
            if (g_tp_key_func[5] == 2) {
                g_tp_decide = g_tp_key_para[5];
            } else if (g_tp_key_func[5] == 3) {
                if (g_tp_select == g_tp_key_para[5]) {
                    g_tp_decide = g_tp_key_para[5];
                } else {
                    g_tp_select = g_tp_key_para[5];
                }
                done = true;
            }
        }
        if ((pad & PAD_BUTTON_START) != 0) {
            if (g_tp_key_func[6] == 2) {
                g_tp_decide = g_tp_key_para[6];
            } else if (g_tp_key_func[6] == 3) {
                if (g_tp_select == g_tp_key_para[6]) {
                    g_tp_decide = g_tp_key_para[6];
                } else {
                    g_tp_select = g_tp_key_para[6];
                }
                done = true;
            }
        }
        if (g_tp_cursor_mode == 0) {
            if ((pad & g_tp_used_key) != 0 && g_tp_cursor_select != -1) {
                g_tp_cursor_mode = 1;
                g_tp_select      = g_tp_cursor_select;
            }
        } else if (g_tp_decide == -1 && !done) {
            if ((pad & g_tp_key_a) != 0) {
                g_tp_decide = g_tp_select;
                return;
            }
            if ((pad & g_tp_key_up) != 0) {
                if (g_tp_rect[g_tp_select * 8 + 4] != -1) {
                    done        = true;
                    g_tp_select = g_tp_rect[g_tp_select * 8 + 4];
                } else {
                    g_tp_no_move = 1;
                }
            } else if ((pad & g_tp_key_down) != 0) {
                if (g_tp_rect[g_tp_select * 8 + 5] != -1) {
                    done        = true;
                    g_tp_select = g_tp_rect[g_tp_select * 8 + 5];
                } else {
                    g_tp_no_move = 1;
                }
            }
            if (!done || g_tp_double_move != 0) {
                if ((pad & g_tp_key_left) != 0) {
                    if (g_tp_rect[g_tp_select * 8 + 6] != -1) {
                        g_tp_select = g_tp_rect[g_tp_select * 8 + 6];
                        done        = true;
                    } else {
                        g_tp_no_move = true;
                    }
                } else if ((pad & g_tp_key_right) != 0) {
                    if (g_tp_rect[g_tp_select * 8 + 7] != -1) {
                        g_tp_select = g_tp_rect[g_tp_select * 8 + 7];
                    } else {
                        g_tp_no_move = true;
                    }
                }
            }
            g_tp_cursor_select = g_tp_select;
        }
    }
}

void setTouchPenData(s32 id) {
    void *ptr;
    u32 size;
    if (g_tp_rect) {
        freeBDS(g_tp_rect);
    }
    size          = readFile(id, &ptr);
    g_tp_rect     = ptr;
    g_tp_item_num = size / 16;
    if (g_tp_cursor_select >= g_tp_item_num) {
        g_tp_select        = -1;
        g_tp_old_select    = -1;
        g_tp_decide        = -1;
        g_tp_cursor_mode   = 0;
        g_tp_cursor_select = 0;
    }
}

void pauseTouchPenData(void) {
    g_tp_cursor_mode = 0;
    g_tp_decide      = -1;
    g_tp_select      = -1;
    g_tp_pause       = true;
}

void resumeTouchPenData(void) {
    g_tp_pause = false;
}

s16 getTouchPenSelect(void) {
    return g_tp_select;
}

s16 getTouchPenOldSelect(void) {
    return g_tp_old_select;
}

s16 getTouchPenDecide(void) {
    return g_tp_decide;
}

bool32 isSelectTouchPen(void) {
    return g_tp_cursor_mode == 0;
}

void setTouchPenUseKey(bool32 value) {
    g_tp_key_use = value;
}

void setTouchPenDoubleMove(bool32 value) {
    g_tp_double_move = value;
}

void resetTouchPenKeyFunc(u16 pad) {
    if ((pad & PAD_BUTTON_B) != 0) {
        if (g_tp_key_func[0] == 1) {
            g_tp_key_left &= ~0x2;
            g_tp_key_right &= ~0x2;
            g_tp_key_up &= ~0x2;
            g_tp_key_down &= ~0x2;
            g_tp_key_a &= ~0x2;
            g_tp_used_key &= ~0x2;
        }
        g_tp_key_func[0] = 0;
    }
    if ((pad & PAD_BUTTON_X) != 0) {
        if (g_tp_key_func[1] == 1) {
            g_tp_key_left &= ~0x400;
            g_tp_key_right &= ~0x400;
            g_tp_key_up &= ~0x400;
            g_tp_key_down &= ~0x400;
            g_tp_key_a &= ~0x400;
            g_tp_used_key &= ~0x400;
        }
        g_tp_key_func[1] = 0;
    }
    if ((pad & PAD_BUTTON_Y) != 0) {
        if (g_tp_key_func[2] == 1) {
            g_tp_key_left &= ~0x800;
            g_tp_key_right &= ~0x800;
            g_tp_key_up &= ~0x800;
            g_tp_key_down &= ~0x800;
            g_tp_key_a &= ~0x800;
            g_tp_used_key &= ~0x800;
        }
        g_tp_key_func[2] = 0;
    }
    if ((pad & PAD_BUTTON_L) != 0) {
        if (g_tp_key_func[3] == 1) {
            g_tp_key_left &= ~0x200;
            g_tp_key_right &= ~0x200;
            g_tp_key_up &= ~0x200;
            g_tp_key_down &= ~0x200;
            g_tp_key_a &= ~0x200;
            g_tp_used_key &= ~0x200;
        }
        g_tp_key_func[3] = 0;
    }
    if ((pad & PAD_BUTTON_R) != 0) {
        if (g_tp_key_func[4] == 1) {
            g_tp_key_left &= ~0x100;
            g_tp_key_right &= ~0x100;
            g_tp_key_up &= ~0x100;
            g_tp_key_down &= ~0x100;
            g_tp_key_a &= ~0x100;
            g_tp_used_key &= ~0x100;
        }
        g_tp_key_func[4] = 0;
    }
    if ((pad & PAD_BUTTON_SELECT) != 0) {
        if (g_tp_key_func[5] == 1) {
            g_tp_key_left &= ~0x4;
            g_tp_key_right &= ~0x4;
            g_tp_key_up &= ~0x4;
            g_tp_key_down &= ~0x4;
            g_tp_key_a &= ~0x4;
            g_tp_used_key &= ~0x4;
        }
        g_tp_key_func[5] = 0;
    }
    if ((pad & PAD_BUTTON_START) != 0) {
        if (g_tp_key_func[6] == 1) {
            g_tp_key_left &= ~0x8;
            g_tp_key_right &= ~0x8;
            g_tp_key_up &= ~0x8;
            g_tp_key_down &= ~0x8;
            g_tp_key_a &= ~0x8;
            g_tp_used_key &= ~0x8;
        }
        g_tp_key_func[6] = 0;
    }
}

void setTouchPenKeyDecide(u16 pad, s16 param) {
    resetTouchPenKeyFunc(pad);
    if ((pad & PAD_BUTTON_B) != 0) {
        g_tp_key_func[0] = 2;
        g_tp_key_para[0] = param;
    }
    if ((pad & PAD_BUTTON_X) != 0) {
        g_tp_key_func[1] = 2;
        g_tp_key_para[1] = param;
    }
    if ((pad & PAD_BUTTON_Y) != 0) {
        g_tp_key_func[2] = 2;
        g_tp_key_para[2] = param;
    }
    if ((pad & PAD_BUTTON_L) != 0) {
        g_tp_key_func[3] = 2;
        g_tp_key_para[3] = param;
    }
    if ((pad & PAD_BUTTON_R) != 0) {
        g_tp_key_func[4] = 2;
        g_tp_key_para[4] = param;
    }
    if ((pad & PAD_BUTTON_SELECT) != 0) {
        g_tp_key_func[5] = 2;
        g_tp_key_para[5] = param;
    }
    if ((pad & PAD_BUTTON_START) != 0) {
        g_tp_key_func[6] = 2;
        g_tp_key_para[6] = param;
    }
}

void setTouchPenKeySelect(u16 pad, s16 param) {
    resetTouchPenKeyFunc(pad);
    if ((pad & PAD_BUTTON_B) != 0) {
        g_tp_key_func[0] = 3;
        g_tp_key_para[0] = param;
    }
    if ((pad & PAD_BUTTON_X) != 0) {
        g_tp_key_func[1] = 3;
        g_tp_key_para[1] = param;
    }
    if ((pad & PAD_BUTTON_Y) != 0) {
        g_tp_key_func[2] = 3;
        g_tp_key_para[2] = param;
    }
    if ((pad & PAD_BUTTON_L) != 0) {
        g_tp_key_func[3] = 3;
        g_tp_key_para[3] = param;
    }
    if ((pad & PAD_BUTTON_R) != 0) {
        g_tp_key_func[4] = 3;
        g_tp_key_para[4] = param;
    }
    if ((pad & PAD_BUTTON_SELECT) != 0) {
        g_tp_key_func[5] = 3;
        g_tp_key_para[5] = param;
    }
    if ((pad & PAD_BUTTON_START) != 0) {
        g_tp_key_func[6] = 3;
        g_tp_key_para[6] = param;
    }
}

void setTouchPenKeyEmu(u16 pad, u16 emu_pad) {
    u16 *key;
    if (emu_pad == PAD_KEY_LEFT) {
        key = &g_tp_key_left;
    } else if (emu_pad == PAD_KEY_RIGHT) {
        key = &g_tp_key_right;
    } else if (emu_pad == PAD_KEY_UP) {
        key = &g_tp_key_up;
    } else if (emu_pad == PAD_KEY_DOWN) {
        key = &g_tp_key_down;
    } else if (emu_pad == PAD_BUTTON_A) {
        key = &g_tp_key_a;
    } else {
        return;
    }

    resetTouchPenKeyFunc(pad);
    if ((pad & PAD_BUTTON_B) != 0) {
        g_tp_key_func[0] = 1;
        g_tp_key_para[0] = emu_pad;
        *key |= PAD_BUTTON_B;
        g_tp_used_key |= PAD_BUTTON_B;
    }
    if ((pad & PAD_BUTTON_X) != 0) {
        g_tp_key_func[1] = 1;
        g_tp_key_para[1] = emu_pad;
        *key |= PAD_BUTTON_X;
        g_tp_used_key |= PAD_BUTTON_X;
    }
    if ((pad & PAD_BUTTON_Y) != 0) {
        g_tp_key_func[2] = 1;
        g_tp_key_para[2] = emu_pad;
        *key |= PAD_BUTTON_Y;
        g_tp_used_key |= PAD_BUTTON_Y;
    }
    if ((pad & PAD_BUTTON_L) != 0) {
        g_tp_key_func[3] = 1;
        g_tp_key_para[3] = emu_pad;
        *key |= PAD_BUTTON_L;
        g_tp_used_key |= PAD_BUTTON_L;
    }
    if ((pad & PAD_BUTTON_R) != 0) {
        g_tp_key_func[4] = 1;
        g_tp_key_para[4] = emu_pad;
        *key |= PAD_BUTTON_R;
        g_tp_used_key |= PAD_BUTTON_R;
    }
    if ((pad & PAD_BUTTON_SELECT) != 0) {
        g_tp_key_func[5] = 1;
        g_tp_key_para[5] = emu_pad;
        *key |= PAD_BUTTON_SELECT;
        g_tp_used_key |= PAD_BUTTON_SELECT;
    }
    if ((pad & PAD_BUTTON_START) != 0) {
        g_tp_key_func[6] = 1;
        g_tp_key_para[6] = emu_pad;
        *key |= PAD_BUTTON_START;
        g_tp_used_key |= PAD_BUTTON_START;
    }
}

void setTouchPenKeySelectPos(s16 pos) {
    g_tp_cursor_select = pos;
    if (g_tp_cursor_mode != 1) {
        return;
    }
    g_tp_select = pos;
    if (pos == -1) {
        g_tp_cursor_mode = 0;
    }
}

s16 getTouchPenRectX(s16 x) {
    if (g_tp_rect) {
        return g_tp_rect[x * 8 + 0];
    }
    return -1;
}

s16 getTouchPenRectY(s16 y) {
    if (g_tp_rect) {
        return g_tp_rect[y * 8 + 1];
    }
    return -1;
}

void initFileSystem(void) {
    OS_InitMutex(&g_file_mutex);
    g_file_mode = 0;
    FS_InitFile(&g_fsfile);
    if (FS_OpenFile(&g_fsfile, "rom:/data.bin")) {
        g_file_mode = 1;
    }
    g_font_use = false;
    FS_InitFile(&g_font_fsfile);
    if (FS_OpenFile(&g_font_fsfile, "rom:/data.bin")) {
        g_font_use      = true;
        g_font_file_num = -1;
    }
}

void execFileSystem(void) {}

u32 readFile(s32 id, void **dst) {
    u32 size = 0;
    if (g_file_mode != 1) {
        void *ptr;
        OS_LockMutex(&g_file_mutex);
        FS_SeekFile(&g_fsfile, g_pack_data_info_adrs[id], FS_SEEK_SET);
        FS_ReadFile(&g_fsfile, &size, 4);
        ptr = mallocBDS(size);
        FS_ReadFile(&g_fsfile, ptr, size);
        DC_FlushAll();
        size = decodeLZ(ptr, size, dst);
        OS_UnlockMutex(&g_file_mutex);
    }
    return size;
}

u32 getFontCode(char **text) {
    u8 *text_ptr;
    s32 code;

    text_ptr = (u8 *) *text;
    code     = 0;
    if (*text_ptr >= 0x20 && *text_ptr <= 0x7f) {
    } else if (*text_ptr >= 0x81 && *text_ptr <= 0x84) {
        code = (*text_ptr - 0x81) * 0xbc;
        code += *++text_ptr - 0x40;
        if (*text_ptr >= 0x80) {
            code--;
        }
    } else if (*text_ptr >= 0x87 && *text_ptr <= 0x88) {
        code = 0x2f0;
        code += *++text_ptr - 0x40;
        if (*text_ptr >= 0x80) {
            code--;
        }
    } else if (*text_ptr >= 0x89 && *text_ptr <= 0x9f) {
        code = (*text_ptr - 0x89) * 0xbc + 0x3ac;
        code += *++text_ptr - 0x40;
        if (*text_ptr >= 0x80) {
            code--;
        }
    } else if (*text_ptr >= 0xe0 && *text_ptr <= 0xea) {
        code = (*text_ptr - 0xe0) * 0xbc + 0x1490;
        code += *++text_ptr - 0x40;
        if (*text_ptr >= 0x80) {
            code--;
        }
    }
    *text = text_ptr + 1;
    return code;
}

void setFontFile(s32 id) {
    u8 buf[4];
    if (!g_font_use || g_font_file_num == id) {
        return;
    }
    FS_SeekFile(&g_font_fsfile, g_pack_data_info_adrs[id] + 4, 0);
    FS_ReadFile(&g_font_fsfile, buf, 4);
    if (!memcmpBDS(buf, "FNT", 3)) {
        g_font_type     = buf[3];
        g_font_file_pos = g_pack_data_info_adrs[id] + 8;
        g_font_file_num = id;
    } else {
        g_font_type = 99;
    }
}

void setTextToFontPtr(void *dst, char *text, s32 size, u8 param4) {
    s32 i;
    u32 code;
    u32 write_ptr;
    char *text_ptr;

    if (g_font_type == 99) {
        return;
    }

    param4    = (u8) (param4 & 0xf | (param4 & 0xf) << 4);
    text_ptr  = text;
    write_ptr = dst;
    if (g_font_type >= 6 && g_font_type <= 11) {
    } else if (g_font_type == 0 || g_font_type == 3) {
        u8 glyph[32];
        u8 *color_ptr;
        s32 j;
        color_ptr = write_ptr;
        for (i = 0; i < size / 2; ++i) {
            code = getFontCode(&text_ptr);
            FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * sizeof(glyph), 0);
            FS_ReadFile(&g_font_fsfile, glyph, sizeof(glyph));
            for (j = 0; j < sizeof(glyph); ++j) {
                color_ptr[0] = ((glyph[j] & 0x2) << 3) | ((glyph[j] & 0x1) >> 0);
                color_ptr[1] = ((glyph[j] & 0x8) << 1) | ((glyph[j] & 0x4) >> 2);
                color_ptr[2] = ((glyph[j] & 0x20) >> 1) | ((glyph[j] & 0x10) >> 4);
                color_ptr[3] = ((glyph[j] & 0x80) >> 3) | ((glyph[j] & 0x40) >> 6);
                color_ptr += 4;
            }
        }
    } else if (g_font_type == 1 || g_font_type == 4) {
        u8 glyph[64];
        u8 *color_ptr;
        s32 j;
        color_ptr = write_ptr;
        for (i = 0; i < size / 2; ++i) {
            code = getFontCode(&text_ptr);
            FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * sizeof(glyph), 0);
            FS_ReadFile(&g_font_fsfile, glyph, sizeof(glyph));
            for (j = 0; j < sizeof(glyph); ++j) {
                color_ptr[0] = ((glyph[j] & 0xc) << 2) | ((glyph[j] & 0x3) >> 0);
                color_ptr[1] = ((glyph[j] & 0xc0) >> 2) | ((glyph[j] & 0x30) >> 4);
                color_ptr += 2;
            }
        }
    } else {
        for (i = 0; i < size / 2; ++i) {
            code = getFontCode(&text_ptr);
            FS_SeekFile(&g_font_fsfile, g_font_file_pos + code * 128, 0);
            FS_ReadFile(&g_font_fsfile, write_ptr, 128);
            write_ptr += 128;
        }
    }
    DC_FlushAll();
    if (param4 > 0) {
        u8 *color_ptr = dst;
        for (i = 0; i < size * 64; ++i) {
            *color_ptr = *color_ptr + param4;
            color_ptr++;
        }
        DC_FlushAll();
    }
}

void setCodeToFontPtr(void *dst, char *text, s32 size, u8 param4) {
    u32 write_ptr;
    s32 i;
    u16 *text_ptr;

    if (g_font_type == 99) {
        return;
    }
    param4    = param4 & 0xf | (param4 & 0xf) << 4;
    text_ptr  = text;
    write_ptr = dst;
    if ((g_font_type < 6) || (0xb < g_font_type)) {
        if (g_font_type == 0 || g_font_type == 3) {
            u8 glyph[32];
            u8 *color_ptr;
            s32 j;
            color_ptr = write_ptr;
            for (i = 0; i < size / 2; ++i) {
                FS_SeekFile(&g_font_fsfile, g_font_file_pos + *text_ptr * sizeof(glyph), 0);
                FS_ReadFile(&g_font_fsfile, glyph, sizeof(glyph));
                for (j = 0; j < (s32) sizeof(glyph); ++j) {
                    color_ptr[0] = ((glyph[j] & 0x2) << 3) | ((glyph[j] & 0x1) >> 0);
                    color_ptr[1] = ((glyph[j] & 0x8) << 1) | ((glyph[j] & 0x4) >> 2);
                    color_ptr[2] = ((glyph[j] & 0x20) >> 1) | ((glyph[j] & 0x10) >> 4);
                    color_ptr[3] = ((glyph[j] & 0x80) >> 3) | ((glyph[j] & 0x40) >> 6);
                    color_ptr += 4;
                }
                text_ptr++;
            }
        } else {
            if (g_font_type == 1 || g_font_type == 4) {
                u8 glyph[64];
                u8 *color_ptr;
                s32 j;
                color_ptr = write_ptr;
                for (i = 0; i < size / 2; ++i) {
                    FS_SeekFile(&g_font_fsfile, g_font_file_pos + *text_ptr * sizeof(glyph), 0);
                    FS_ReadFile(&g_font_fsfile, glyph, sizeof(glyph));
                    for (j = 0; j < (s32) sizeof(glyph); ++j) {
                        color_ptr[0] = ((glyph[j] & 0xc) << 2) | ((glyph[j] & 0x3) >> 0);
                        color_ptr[1] = ((glyph[j] & 0xc0) >> 2) | ((glyph[j] & 0x30) >> 4);
                        color_ptr += 2;
                    }
                    text_ptr++;
                }
            } else {
                for (i = 0; i < size / 2; ++i) {
                    FS_SeekFile(&g_font_fsfile, g_font_file_pos + *text_ptr * 128, 0);
                    FS_ReadFile(&g_font_fsfile, write_ptr, 128);
                    write_ptr += 128;
                    text_ptr++;
                }
            }
        }
    }
    DC_FlushAll();
    if (param4 > 0) {
        u8 *color_ptr = dst;
        for (i = 0; i < size * 64; ++i) {
            *color_ptr = *color_ptr + param4;
            color_ptr++;
        }
        DC_FlushAll();
    }
}

void readTextPtrToFontVRAM(char *text, s32 size, u8 param3, s32 param4, u32 offset) {
    void *ptr = mallocBDS(size * 64);
    setTextToFontPtr(ptr, text, size, param3);
    transToVRAM(param4, ptr, size * 64, offset);
    freeBDS(ptr);
}

void readCodePtrToFontVRAM(u8 *text, s32 size, u8 param3, s32 param4, u32 offset) {
    void *ptr = mallocBDS(size * 64);
    setCodeToFontPtr(ptr, text, size, param3);
    transToVRAM(param4, ptr, size * 64, offset);
    freeBDS(ptr);
}

void initMemory(void) {
    void *arena;
    void *heap_ptr;
    OSHeapHandle heap;

    arena = OS_InitAlloc(OS_ARENA_MAIN, OS_GetMainArenaLo(), OS_GetMainArenaHi(), 2);
    OS_SetMainArenaLo(arena);
    heap_ptr = OS_AllocFromMainArenaLo(0x200000, 0x20);
    heap     = OS_CreateHeap(0, heap_ptr, heap_ptr + 0x200000);
    OS_SetCurrentHeap(OS_ARENA_MAIN, heap);
    OS_DumpHeap(OS_ARENA_MAIN, OS_CURRENT_HEAP_HANDLE);
}

void *mallocBDS(u32 size) {
    return OS_Alloc(size);
}

void freeBDS(void *ptr) {
    if (ptr) {
        OS_Free(ptr);
    }
}

void memsetBDS(void *ptr, u8 value, u32 size) {
    MI_CpuFill8(ptr, value, size);
    DC_FlushAll();
}

s32 memcmpBDS(const char *src, const char *dst, u32 size) {
    return STD_CompareNString(src, dst, size);
}

void memcpyBDS(void *dst, const void *src, u32 size) {
    MI_CpuCopy8(src, dst, size);
    DC_FlushAll();
}

char *strcpyBDS(char *dst, const char *src) {
    return STD_CopyString(dst, src);
}

void strcatBDS(char *dst, const char *src) {
    while (*dst != '\0') {
        dst++;
    }
    STD_CopyString(dst, src);
}

s32 strlenBDS(char *src) {
    s32 len = 0;
    while (*src != '\0') {
        len++;
        src++;
    }
    return len;
}

u32 decodeLZ(void *src, u32 src_size, void **dst) {
    s32 window_size;
    s32 max_copy_length;
    u32 size;
    u32 decompiled_size;
    u8 *read_ptr;
    u8 *buf;
    u8 *write_ptr;
    s32 distance;
    s32 window_pos;
    s32 length;
    s32 i;
    u32 flags;

    if (!memcmpBDS(src, "LZ08", 4)) {
        window_size     = 512;
        max_copy_length = 130;
    } else if (!memcmpBDS(src, "LZ12", 4)) {
        window_size     = 4096;
        max_copy_length = 18;
    } else {
        *dst = src;
        return src_size;
    }
    memcpyBDS(&size, src + 4, 4);
    decompiled_size = size;
    read_ptr        = src + 8;
    buf             = mallocBDS(size);
    write_ptr       = buf;

    window_pos = window_size - max_copy_length;
    for (i = 0; i < window_pos; ++i) {
        g_lzss_text[i] = 0;
    }

    flags = 0;
    while (size > 0) {
        flags >>= 1;
        if ((flags & 0x100) == 0) {
            // read flag byte
            flags = *read_ptr++ | 0xff00;
        }
        if ((flags & 1) != 0) {
            // parse literal
            *write_ptr                = *read_ptr++;
            g_lzss_text[window_pos++] = *write_ptr++;
            if (--size == 0) {
                break;
            }
            window_pos &= window_size - 1;
        } else {
            // parse length-distance pair
            distance = *read_ptr++;
            length   = *read_ptr++;
            if (window_size == 4096) {
                distance |= (length & 0xf0) << 4;
                length = (length & 0xf) + 2;
            } else {
                distance |= (length & 0x80) << 1;
                length = (length & 0x7f) + 2;
            }
            for (i = 0; i <= length; i++) {
                s32 c        = g_lzss_text[(distance + i) & (window_size - 1)];
                *write_ptr++ = c;
                if (--size == 0) {
                    break;
                }
                g_lzss_text[window_pos++] = c;
                window_pos &= window_size - 1;
            }
        }
    }
    freeBDS(src);
    *dst = (s32) buf;
    DC_FlushAll();
    return decompiled_size;
}

void initSound(void) {
    u8 channels[3] = {4, 5, 15};

    OS_InitMutex(&g_sound_mutex);
    OS_CreateThread(&g_strmThread, strmThread, NULL,
                    g_strmThreadStack + 0x400 / sizeof(*g_strmThreadStack), 0x400, 12);
    OS_WakeupThreadDirect(&g_strmThread);
    g_strm.isPlay = false;
    NNS_SndInit();
    g_sound_heap_handle = NNS_SndHeapCreate(&g_sound_heap, sizeof(g_sound_heap));
    NNS_SndArcInit(&g_sound_arc, "rom:/sound_data.sdat", g_sound_heap_handle, false);
    NNS_SndArcPlayerSetup(g_sound_heap_handle);
    NNS_SndHandleInit(&g_bgm_handle);
    NNS_SndHandleInit(&g_se_handle);
    g_cri_st_flag          = false;
    g_cri_mn_flag          = false;
    g_cri_st_ptr           = NULL;
    g_cri_mn_ptr           = NULL;
    g_cri_st_id_req        = -1;
    g_cri_st_id            = -1;
    g_cri_mn_id            = -1;
    g_cri_heap.malloc_func = mallocBDS;
    g_cri_heap.free_func   = freeBDS;
    criSs_Initialize_DS(&g_cri_heap, 1, &channels[2], NULL);
    g_cri_ssply_m = criSsPly_Create(&g_cri_heap, 1, false);
    criSsPly_SetFadeTime(g_cri_ssply_m, 0, 0);
    g_cri_mn_flag     = true;
    g_bgm_flag        = true;
    g_se_flag         = true;
    g_wav_flag        = true;
    g_adx_flag        = true;
    g_bgm_play_req    = false;
    g_bgm_play_flag   = false;
    g_bgm_memory_flag = false;
    g_bgm_id          = -1;
    g_bgm_id_req      = -1;
    g_se_id           = -1;
    g_se_bank_id      = -1;
    g_movie_volume    = 127;
}

void setBGMFlag(bool32 value) {
    g_bgm_flag = value;
    if (g_bgm_flag) {
        resumeBGM();
    } else {
        pauseBGM();
    }
}

void setSEFlag(bool32 value) {
    g_se_flag = value;
    if (!g_se_flag) {
        stopSE();
    }
}

void setWAVFlag(bool32 value) {
    g_wav_flag = value;
    if (!g_wav_flag && isPlayWAV()) {
        stopWAV();
    }
}

void execSound(void) {
    OS_LockMutex(&g_sound_mutex);
    if (g_bgm_id_req != -1) {
        if (g_bgm_id != g_bgm_id_req) {
            stopBGM();
            if (g_bgm_memory_flag) {
                NNS_SndHeapLoadState(g_sound_heap_handle, 1);
            }
            g_bgm_memory_flag = true;
            NNS_SndHeapSaveState(g_sound_heap_handle);
            if (!NNS_SndArcLoadSeq(g_bgm_id_req, g_sound_heap_handle)) {
                OS_Panic();
            }
            g_bgm_id        = g_bgm_id_req;
            g_bgm_play_flag = false;
        }
        g_bgm_id_req = -1;
    }
    if (g_bgm_play_req) {
        if (g_bgm_id != -1 && !g_bgm_play_flag) {
            NNS_SndArcPlayerStartSeq(&g_bgm_handle, g_bgm_id);
            g_bgm_play_flag = true;
            if (!g_bgm_flag) {
                pauseBGM();
            }
        }
        g_bgm_play_req = false;
    }
    OS_UnlockMutex(&g_sound_mutex);
    OS_LockMutex(&g_mutex);
    while (SND_RecvCommandReply(SND_COMMAND_NOBLOCK) != NULL) {
    }
    SND_FlushCommand(SND_COMMAND_NOBLOCK);
    OS_UnlockMutex(&g_mutex);
    OS_LockMutex(&g_mutex);
    NNS_SndMain();
    OS_UnlockMutex(&g_mutex);
}

void playAdxM(s32 id) {
    CriSsPlyStatus status;
    if (!g_adx_flag) {
        return;
    }
    OS_LockMutex(&g_mutex);
    status = criSsPly_GetStatus(g_cri_ssply_m);
    OS_UnlockMutex(&g_mutex);
    if (status == CRISSPLY_STATUS_PREP && g_cri_mn_id == id) {
        return;
    }
    if (status == CRISSPLY_STATUS_PLAYING || status == CRISSPLY_STATUS_PREP) {
        stopAdxM();
    }
    if (g_cri_mn_id != id) {
        if (g_cri_mn_ptr) {
            freeBDS(g_cri_mn_ptr);
        }
        g_cri_mn_size = readFile(id, &g_cri_mn_ptr);
        g_cri_mn_id   = id;
    }
    OS_LockMutex(&g_mutex);
    criSsPly_PlayFromMemory(g_cri_ssply_m, g_cri_mn_ptr, g_cri_mn_size);
    OS_UnlockMutex(&g_mutex);
}

void playAdxMstream(char *name) {
    CriSsPlyStatus status;
    if (!g_adx_flag) {
        return;
    }
    OS_LockMutex(&g_mutex);
    status = criSsPly_GetStatus(g_cri_ssply_m);
    OS_UnlockMutex(&g_mutex);
    if (status == CRISSPLY_STATUS_PREP && g_cri_mn_id == -2) {
        return;
    }
    if (status == CRISSPLY_STATUS_PLAYING || status == CRISSPLY_STATUS_PREP) {
        stopAdxM();
    }
    if (g_cri_mn_id != -2) {
        if (g_cri_mn_ptr) {
            freeBDS(g_cri_mn_ptr);
            g_cri_mn_ptr = NULL;
        }
        g_cri_mn_id = -2;
    }
    strcpyBDS(g_cri_mn_name, name);
    OS_LockMutex(&g_mutex);
    criSsPly_Play(g_cri_ssply_m, name);
    OS_UnlockMutex(&g_mutex);
}

void stopAdxM(void) {
    CriSsPlyStatus status;
    OS_LockMutex(&g_mutex);
    status = criSsPly_GetStatus(g_cri_ssply_m);
    OS_UnlockMutex(&g_mutex);
    if (status == CRISSPLY_STATUS_PLAYING || status == CRISSPLY_STATUS_PREP) {
        OS_LockMutex(&g_mutex);
        criSsPly_Stop(g_cri_ssply_m);
        OS_UnlockMutex(&g_mutex);
    }
}

bool32 isPlayAdxM(void) {
    CriSsPlyStatus status;
    OS_LockMutex(&g_mutex);
    status = criSsPly_GetStatus(g_cri_ssply_m);
    OS_UnlockMutex(&g_mutex);
    if (status == CRISSPLY_STATUS_PLAYING || status == CRISSPLY_STATUS_PREP) {
        return true;
    }
    return false;
}

void setBGM(s32 id) {
    OS_LockMutex(&g_sound_mutex);
    g_bgm_id_req = id;
    OS_UnlockMutex(&g_sound_mutex);
}

void playBGM(void) {
    OS_LockMutex(&g_sound_mutex);
    g_bgm_play_req = true;
    OS_UnlockMutex(&g_sound_mutex);
}

void pauseBGM(void) {
    if (g_bgm_id != -1 && g_bgm_play_flag) {
        NNS_SndPlayerPause(&g_bgm_handle, true);
    }
}

void resumeBGM(void) {
    if (g_bgm_id != -1 && g_bgm_play_flag) {
        NNS_SndPlayerPause(&g_bgm_handle, false);
    }
}

void stopBGM(void) {
    if (g_bgm_id != -1 && g_bgm_play_flag) {
        NNS_SndPlayerStopSeq(&g_bgm_handle, 0);
        g_bgm_play_flag = false;
    }
}

void fadeBGM(s32 fade) {
    if (g_bgm_id != -1 && g_bgm_play_flag) {
        NNS_SndPlayerStopSeq(&g_bgm_handle, fade);
        g_bgm_play_flag = false;
    }
}

void setBGMVolume(s32 volume) {
    NNS_SndPlayerSetInitialVolume(&g_bgm_handle, volume * 127 / 100);
}

void setSE(s32 id, s32 bank_id) {
    stopSE();
    OS_LockMutex(&g_sound_mutex);
    if (g_se_id != -1) {
        NNS_SndHeapLoadState(g_sound_heap_handle, 0);
    }
    g_se_id      = id;
    g_se_bank_id = bank_id;
    NNS_SndArcLoadSeqArc(id, g_sound_heap_handle);
    NNS_SndArcLoadBank(bank_id, g_sound_heap_handle);
    if (g_bgm_id != -1) {
        NNS_SndHeapSaveState(g_sound_heap_handle);
        g_bgm_memory_flag = true;
        if (!NNS_SndArcLoadSeq(id, g_sound_heap_handle)) {
            OS_Panic();
        }
    }
    OS_UnlockMutex(&g_sound_mutex);
}

void playSE(s32 se) {
    if (g_se_id != -1 && g_se_flag) {
        OS_LockMutex(&g_sound_mutex);
        NNS_SndArcPlayerStartSeqArc(&g_se_handle, g_se_id, se);
        OS_UnlockMutex(&g_sound_mutex);
    }
}

void stopSE(void) {
    if (g_se_id != -1) {
        NNS_SndPlayerStopSeq(&g_se_handle, 0);
    }
}

void strmThread(void *) {
    OSMessage message;
    OS_InitMessageQueue(&g_msgQ, g_msgBuf, 1);
    while (true) {
        OS_ReceiveMessage(&g_msgQ, &message, OS_MESSAGE_BLOCK);
        readStrmData(message);
    }
}

void readStrmData(StreamInfo *stream) {
    u32 size;
    u32 i;
    u8 *lbuf;
    u8 *rbuf;
    if (stream->dataSize <= 0) {
        stopStream(stream);
        return;
    }
    if (stream->bufPage == 0) {
        stream->bufPage = 1;
        lbuf            = g_strm_lbuf;
        rbuf            = g_strm_rbuf;
    } else {
        stream->bufPage = 0;
        lbuf            = g_strm_lbuf + 0x8000;
        rbuf            = g_strm_rbuf + 0x8000;
    }
    if (stream->format.channels == 1) {
        size = FS_ReadFile(&stream->file, g_strm_tmp, MIN(stream->dataSize, 0x8000));
        if (size == -1) {
            OS_Panic();
        }
        if (stream->format.bitPerSample == 16) {
            for (i = 0; i < size / sizeof(s16); ++i) {
                ((s16 *) lbuf)[i] = ((s16 *) g_strm_tmp)[i];
            }
            for (; i < 0x8000 / sizeof(s16); ++i) {
                ((s16 *) lbuf)[i] = 0;
            }
        } else {
            for (i = 0; i < size; i = i + 1) {
                lbuf[i] = g_strm_tmp[i] - 128;
            }
            for (; i < 0x8000; ++i) {
                lbuf[i] = 0;
            }
        }
    } else {
        size = FS_ReadFile(&stream->file, g_strm_tmp, MIN(stream->dataSize, 0x10000));
        if (size == -1) {
            OS_Panic();
        }
        if (stream->format.bitPerSample == 16) {
            for (i = 0; i < (s32) size / 2 / sizeof(s16); ++i) {
                ((s16 *) lbuf)[i] = ((s16 *) g_strm_tmp)[i * 2];
                ((s16 *) rbuf)[i] = ((s16 *) g_strm_tmp)[i * 2 + 1];
            }
            for (; i < 0x8000 / sizeof(u16); i = i + 1) {
                ((s16 *) lbuf)[i] = 0;
                ((s16 *) rbuf)[i] = 0;
            }
        } else {
            for (i = 0; i < (s32) size / 2 / sizeof(u8); ++i) {
                lbuf[i] = g_strm_tmp[i * 2] - 128;
                rbuf[i] = g_strm_tmp[i * 2 + 1] - 128;
            }
            for (; i < 0x8000 / sizeof(u8); ++i) {
                lbuf[i] = 0;
                rbuf[i] = 0;
            }
        }
    }
    stream->dataSize -= size;
}

void stopStream(StreamInfo *stream) {
    if (!stream->isPlay) {
        return;
    }
    stream->isPlay = false;
    SND_StopTimer(0x8020, 0, 1, 0);
    SND_UnlockChannel(0x8020, 0);
    SND_FlushCommand(SND_COMMAND_BLOCK);
    if (FS_IsFile(&stream->file)) {
        FS_CloseFile(&stream->file);
    }
}

void stopWAV(void) {
    stopStream(&g_strm);
}

bool32 isPlayWAV(void) {
    return g_strm.isPlay;
}

void moSoundCallbackFunction(void *) {
    g_mo_nb_sound_packet_streamed++;
}

void moStartSoundStream(u32 frequency) {
    s32 sound_tick = SND_TIMER_CLOCK / frequency;
    s32 alarm_tick = sound_tick * 2 * (MO_GetNbSamplePerAudioPacket(g_mo_handle) / 64);
    DC_StoreRange(g_mo_audio_sample_buffer,
                  g_mo_sound_buffer_nb_packets * MO_GetNbSamplePerAudioPacket(g_mo_handle) * 2);
    SND_LockChannel(1, 0);
    SND_SetupChannelPcm(0, 1, g_mo_audio_sample_buffer, 1, 0,
                        g_mo_sound_buffer_nb_packets * MO_GetNbSamplePerAudioPacket(g_mo_handle) /
                            2,
                        g_movie_volume, 0, sound_tick, 0x40);
    SND_SetupAlarm(1, alarm_tick, alarm_tick, moSoundCallbackFunction, 0);
    SND_StartTimer(1, 0, 2, 0);
    SND_FlushCommand(1);
}

void moStopSound(void) {
    SND_StopTimer(1, 0, 2, 0);
    SND_UnlockChannel(1, 0);
    SND_FlushCommand(SND_COMMAND_BLOCK);
}

u16 *moGetBackBuffer(void) {
    if (g_mo_displayed_buffer == 0) {
        return G2_GetBG3ScrPtr();
    } else {
        return G2_GetBG2ScrPtr();
    }
}

void moFlip(void) {
    if (g_mo_displayed_buffer == 0) {
        setVisibleReq(0x4, 0);
        setVisibleReq(0x8, 1);
    } else {
        setVisibleReq(0x4, 1);
        setVisibleReq(0x8, 0);
    }
    g_mo_displayed_buffer ^= 1;
}

void moBlitAndFlip(MOHandle handle) {
    while (!g_mo_flip_status) {
    }
    while (g_mo_blit_image_flag != true) {
    }
    g_mo_blit_image_flag = false;
    OS_LockMutex(&g_mutex);
    MO_BlitFrameImage(handle, moGetBackBuffer(), 256, MO_QUALITY_ENHANCEMENT_NONE);
    OS_UnlockMutex(&g_mutex);
    g_mo_flip_status = false;
}

void AlarmIntr(void *) {
    g_mo_blit_image_flag = true;
}

void *MO_Malloc(u32 size) {
    return mallocBDS(size);
}

void MO_Free(void *ptr) {
    freeBDS(ptr);
}

void moThread(void *) {
    s32 i;
    u64 frame;
    OSTime time;

    g_mo_nb_frame_buffered = 0;
    g_mo_current_frame     = 0;
    g_mo_total_nb_frames   = MO_GetNbFrame(g_mo_handle);
    g_mo_nb_sound_packet_per_frame =
        (s32) ((u64) MO_GetAudioFrequency(g_mo_handle) * 0x1000000 /
               ((u64) MO_GetVideoFps(g_mo_handle) * MO_GetNbSamplePerAudioPacket(g_mo_handle))) +
        1;
    g_mo_sound_buffer_nb_packets =
        g_mo_nb_sound_packet_per_frame * (g_mo_nb_frame_buffered_max + 1);
    g_mo_audio_sample_buffer =
        mallocBDS(g_mo_sound_buffer_nb_packets * MO_GetNbSamplePerAudioPacket(g_mo_handle) * 2);
    OS_LockMutex(&g_mutex);
    memsetBDS(g_mo_audio_sample_buffer, 0,
              g_mo_sound_buffer_nb_packets * MO_GetNbSamplePerAudioPacket(g_mo_handle) * 2);
    OS_UnlockMutex(&g_mutex);
    g_mo_nb_sound_packet_streamed  = 0;
    g_mo_audio_sample_buffer_index = 0;
    g_mo_nb_sound_packet_pushed    = 0;
    g_mo_displayed_buffer          = 0;
    g_mo_flip_status               = true;
    g_mo_skip_done                 = false;
    OS_CreateAlarm(&alarm);
    time = OS_GetTick();
    OS_SetPeriodicAlarm(&alarm, time + 5,
                        OS_MicroSecondsToTicks(65536000000 / MO_GetVideoFps(g_mo_handle)),
                        AlarmIntr, NULL);
    g_mo_play_flag = true;
    while (g_mo_play_flag && !g_mo_end_req) {
        if (g_mo_flag == 0) {
            return;
        }
        if (g_mo_pause_flag != 0) {
            return;
        }
        OS_LockMutex(&g_mutex);
        frame = MO_ReadFrame(g_mo_handle);
        OS_UnlockMutex(&g_mutex);
        if (frame != 0) {
            OS_LockMutex(&g_mutex);
            MO_UnpackFrameImage(g_mo_handle);
            OS_UnlockMutex(&g_mutex);
            g_mo_nb_frame_buffered++;
            if ((OS_GetConsoleType() & OS_CONSOLE_ISDEBUGGER) != 0 ||
                (OS_GetConsoleType() & OS_CONSOLE_NITRO) != 0) {
                g_mo_nb_unpacked_sound_packets = MO_GetFrameNbAudioPacket(g_mo_handle);
                for (i = 0; i < g_mo_nb_unpacked_sound_packets; ++i) {
                    if (g_mo_sound_started) {
                        if (g_mo_nb_sound_packet_streamed < g_mo_nb_sound_packet_pushed) {
                            while (g_mo_sound_buffer_nb_packets - (g_mo_nb_sound_packet_pushed -
                                                                   g_mo_nb_sound_packet_streamed) ==
                                   0) {
                            }
                        }
                    }
                    OS_LockMutex(&g_mutex);
                    MO_BlitFrameSoundOnePacket(g_mo_handle, g_mo_audio_sample_buffer +
                                                                g_mo_audio_sample_buffer_index * 2);
                    DC_StoreRange(g_mo_audio_sample_buffer + g_mo_audio_sample_buffer_index * 2,
                                  MO_GetNbSamplePerAudioPacket(g_mo_handle) * 2);
                    OS_UnlockMutex(&g_mutex);
                    g_mo_audio_sample_buffer_index =
                        g_mo_audio_sample_buffer_index + MO_GetNbSamplePerAudioPacket(g_mo_handle);
                    if (g_mo_audio_sample_buffer_index ==
                        g_mo_sound_buffer_nb_packets * MO_GetNbSamplePerAudioPacket(g_mo_handle)) {
                        g_mo_audio_sample_buffer_index = 0;
                    }
                    g_mo_nb_sound_packet_pushed++;
                }
                if (g_mo_sound_started == false &&
                    g_mo_nb_frame_buffered >= g_mo_nb_frame_buffered_max) {
                    moStartSoundStream(MO_GetAudioFrequency(g_mo_handle));
                    g_mo_sound_started = true;
                }
            }
            if ((g_mo_nb_frame_buffered >= g_mo_nb_frame_buffered_max) ||
                MO_GetAudioFrequency(g_mo_handle) == 0) {
                g_mo_nb_remaining_sound_packets_to_stream =
                    g_mo_nb_sound_packet_pushed - g_mo_nb_sound_packet_streamed;
                if (g_mo_nb_remaining_sound_packets_to_stream <=
                        g_mo_nb_sound_packet_per_frame * 3 &&
                    MO_GetAudioFrequency(g_mo_handle) == 0) {
                    OS_LockMutex(&g_mutex);
                    MO_SkipFrameImage(g_mo_handle);
                    OS_UnlockMutex(&g_mutex);
                    g_mo_skip_done = true;
                } else {
                    moBlitAndFlip(g_mo_handle);
                    g_mo_skip_done = false;
                }
            }
            g_mo_current_frame++;
            if (g_mo_current_frame == g_mo_total_nb_frames) {
                g_mo_end_req = true;
            }
        } else {
            g_mo_end_req = true;
        }
    }
}

void playMovie(s32 id) {
    if (!g_mo_flag) {
        return;
    }
    stopMovie();
    g_mo_sound_started      = false;
    g_mo_playback_cancelled = false;
    g_mo_pause_flag         = false;
    if (g_main_bg_vram == GX_VRAM_BG_512_ABCD || g_main_bg_vram == GX_VRAM_BG_384_ABC ||
        g_main_bg_vram == GX_VRAM_BG_384_ABD || g_main_bg_vram == GX_VRAM_BG_256_AB) {
        setBgMode(4, 0, 0, 0, 3);
        setBgMode(8, 0, 0x24, 0, 3);
        setVisible(0xf, 0);
        setBgPos(0xc, 0, 0);
        FS_SeekFile(&g_mo_fsfile, g_pack_data_info_adrs[id] + 4, 0);
        g_mo_nb_frame_buffered_max = 6;
        g_mo_handle                = MO_OpenMovie(&g_mo_fsfile, g_mo_nb_frame_buffered_max);
        if (g_mo_handle != 0) {
            g_moThreadStack = mallocBDS(0x400);
            OS_CreateThread(&g_moThread, moThread, 0,
                            g_moThreadStack + 0x400 / sizeof(*g_moThreadStack), 0x400, 0x14);
            OS_WakeupThreadDirect(&g_moThread);
        }
    }
}

void initMovie(void) {
    u32 dtcm_size;
    u32 itcm_size;
    g_mo_play_flag   = false;
    g_mo_flag        = false;
    g_mo_end_req     = false;
    g_mo_flip_status = true;
    FS_InitFile(&g_mo_fsfile);
    if (FS_OpenFile(&g_mo_fsfile, "rom:/data.bin")) {
        g_mo_flag = true;
    }
    itcm_size = OS_GetITCMArenaHi() - OS_GetITCMArenaLo();
    if (itcm_size >= MO_GetOptimalITCMSize()) {
        itcm_size = MO_GetOptimalITCMSize();
    }
    dtcm_size = OS_GetDTCMArenaHi() - OS_GetDTCMArenaLo();
    if (dtcm_size >= MO_GetOptimalDTCMSize()) {
        dtcm_size = MO_GetOptimalDTCMSize();
    }
    MO_InitITCMArea(OS_GetITCMArenaLo(), itcm_size);
    MO_InitDTCMArea(OS_GetDTCMArenaLo(), dtcm_size);
}

void execMovie(void) {
    if (!g_mo_end_req) {
        return;
    }
    endMovie();
    g_mo_end_req = false;
}

void stopMovie(void) {
    if (!g_mo_flag || !g_mo_play_flag) {
        return;
    }
    g_mo_playback_cancelled = true;
    endMovie();
}

void endMovie(void) {
    u32 i;
    if (!OS_IsThreadTerminated(&g_moThread)) {
        OS_KillThread(&g_moThread, 0);
        while (!OS_IsThreadTerminated(&g_moThread)) {
            OS_Sleep(100);
        }
    }
    freeBDS(g_moThreadStack);
    if ((g_mo_playback_cancelled == 0)) {
        for (i = 0; i < g_mo_nb_frame_buffered_max - 1; ++i) {
            moBlitAndFlip(g_mo_handle);
        }
    }
    if (((OS_GetConsoleType() & OS_CONSOLE_ISDEBUGGER) != 0 ||
         (OS_GetConsoleType() & OS_CONSOLE_NITRO) != 0) &&
        g_mo_sound_started == true) {
        moStopSound();
    }
    g_mo_flip_status = true;
    OS_CancelAlarm(&alarm);
    freeBDS(g_mo_audio_sample_buffer);
    MO_CloseMovie(g_mo_handle);
    setVisible(0xf, false);
    g_mo_play_flag = false;
}

bool32 isPlayMovie(void) {
    return g_mo_play_flag;
}

s32 getMovieFrame(void) {
    return g_mo_current_frame;
}

s32 getMovieTotalFrame(void) {
    return g_mo_total_nb_frames;
}

void setMovieVolume(s32 volume) {
    g_movie_volume = volume * 127 / 100;
}

void initRandom(void) {
    u32 value;
    s32 i;
    RTCDate date;
    RTCTime time;
    RTC_GetDate(&date);
    RTC_GetTime(&time);
    mag01[0] = 0;
    mag01[1] = 0x9908b0df;
    value    = RTC_ConvertDateTimeToSecond(&date, &time) & 0xffffffff;
    for (i = 0; i < ARRAY_LEN(mt); ++i) {
        mt[i] = value & 0xffff0000;
        value = value * 0x10dcd + 1;
        mt[i] |= (value & 0xffff0000) >> 16;
        value = value * 0x10dcd + 1;
    }
    mti = ARRAY_LEN(mt);
}

u32 getRandom(void) {
    s32 i;
    u32 unk;
    if (mti >= ARRAY_LEN(mt)) {
        for (i = 0; i < 0xe3; ++i) {
            unk   = mt[i] & 0x80000000 | mt[i + 1] & 0x7fffffff;
            mt[i] = mt[i + 0x18d] ^ (unk >> 1) ^ mag01[unk & 1];
        }
        for (; i < 0x26f; ++i) {
            unk   = mt[i] & 0x80000000 | mt[i + 1] & 0x7fffffff;
            mt[i] = mt[i - 0xe3] ^ (unk >> 1) ^ mag01[unk & 1];
        }
        unk       = mt[0x26f] & 0x80000000 | mt[0] & 0x7fffffff;
        mt[0x26f] = mt[0x18c] ^ (unk >> 1) ^ mag01[unk & 1];
        mti       = 0;
    }
    unk = mt[mti++];
    unk ^= unk >> 11;
    unk ^= (unk << 7) & 0x9d2c5680;
    unk ^= (unk << 15) & 0xefc60000;
    return unk ^ unk >> 18;
}

void initCard(void) {
    g_backup_ready = false;
    g_backup_used  = false;
    g_card_id      = OS_GetLockID();
    if (g_card_id == OS_LOCK_ID_ERROR) {
        OS_Panic();
    }
}

void setBackupDevice(s32 device) {
    CARDBackupType backup_types[] = {
        CARD_BACKUP_TYPE_EEPROM_4KBITS,   CARD_BACKUP_TYPE_EEPROM_64KBITS,
        CARD_BACKUP_TYPE_EEPROM_512KBITS, CARD_BACKUP_TYPE_FLASH_2MBITS,
        CARD_BACKUP_TYPE_FLASH_4MBITS,    CARD_BACKUP_TYPE_FLASH_8MBITS,
        CARD_BACKUP_TYPE_FRAM_256KBITS,
    };
    g_backup_device = device;
    CARD_LockBackup(g_card_id);
    if (CARD_IdentifyBackup(backup_types[device])) {
        g_backup_ready = true;
    }
    CARD_UnlockBackup(g_card_id);
}

bool32 readBackup(void *ptr, u32 offset, u32 size) {
    bool32 result;
    if (!g_backup_ready) {
        return false;
    }
    if (g_backup_used) {
        return false;
    }
    CARD_LockBackup(g_card_id);
    if (CARD_IsBackupEeprom()) {
        CARD_ReadEepromAsync(offset, ptr, size, NULL, NULL);
    } else if (CARD_IsBackupFlash()) {
        CARD_ReadFlashAsync(offset, ptr, size, NULL, NULL);
    } else if (CARD_IsBackupFram()) {
        CARD_ReadFramAsync(offset, ptr, size, NULL, NULL);
    }
    CARD_WaitBackupAsync();
    result = CARD_GetResultCode() == CARD_RESULT_SUCCESS;
    CARD_UnlockBackup(g_card_id);
    return result;
}

bool32 writeBackup(void *ptr, u32 offset, u32 size) {
    bool32 result;
    if (!g_backup_ready) {
        return false;
    }
    if (g_backup_used) {
        return false;
    }
    CARD_LockBackup(g_card_id);
    if (CARD_IsBackupEeprom()) {
        CARD_WriteAndVerifyEepromAsync(offset, ptr, size, NULL, NULL);
    } else if (CARD_IsBackupFlash()) {
        CARD_WriteAndVerifyFlashAsync(offset, ptr, size, NULL, NULL);
    } else if (CARD_IsBackupFram()) {
        CARD_WriteAndVerifyFramAsync(offset, ptr, size, NULL, NULL);
    }
    CARD_WaitBackupAsync();
    result = CARD_GetResultCode() == CARD_RESULT_SUCCESS;
    CARD_UnlockBackup(g_card_id);
    return result;
}

void getToday(u16 *year, u16 *month, u16 *day) {
    RTCDate date;
    RTC_GetDate(&date);
    if (year) {
        *year = date.year + 2000;
    }
    if (month) {
        *month = date.month;
    }
    if (day) {
        *day = date.day;
    }
}

void getNowTime(u8 *hour, u8 *minutes, u8 *second) {
    RTCTime time;
    RTC_GetTime(&time);
    if (hour) {
        *hour = time.hour;
    }
    if (minutes) {
        *minutes = time.minute;
    }
    if (second) {
        *second = time.second;
    }
}
