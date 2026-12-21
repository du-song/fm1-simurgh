// SPDX-License-Identifier: AGPL-3.0-only
#include "panel.h"
#include <stdio.h>
#include <wasi/api.h>
#include "display.h"

// The host provides fixed linear memory and no WASI imports.
void *sbrk(intptr_t increment)
{
    return increment ? (void *)-1 : (void *)(__builtin_wasm_memory_size(0)*65536u);
}

int32_t __imported_wasi_snapshot_preview1_random_get(int32_t buf,int32_t n)
{
    return __WASI_ERRNO_NOSYS;
}

static fm1panel_t pad;
static const int8_t matrix[6][FM1P_NCOL]=FM1P_KEYMAP_INIT;
static fm1p_edges_t button_edges, note_edges;
static uint32_t now, last_frame;

static void lamp(int id,int level)
{
    fm1p_led_id(&pad,&matrix[0][0],id,level);
}

// Keep the field guide silent until PLAY or the first note. Once the
// transport has been used, STOP stays silent even while editing the flock.
static int waiting=1;

static void first_note(void)
{
    if (waiting) buttons(1u<<PLAY_STOP);
    waiting=0;
}

static int midi_in(uint32_t packet)
{
    int status=(packet>>8)&240, note=(packet>>16)&127;
    if (status==144 && (packet>>24) && note>=48 && note<48+BIRDS) first_note();
    if (status==176 && note==120) waiting=0;
    midi_event(packet);
    return 1;
}

static void tick(uint32_t ms)
{
    uint32_t pressed, taps;
    now=ms;
    journey_tick(now);
    fm1p_edges(&button_edges,pad.buttons,fm1p_take_button_taps(&pad),&pressed,NULL);
    uint32_t down=fm1p_edges(&note_edges,pad.keys,fm1p_take_key_taps(&pad),&taps,NULL);
    if (pressed&(1u<<PLAY_STOP)) waiting=0;
    buttons(pressed);
    for (int i=0;i<7;i++) knob(i,fm1p_take_enc(&pad,i));
    if (waiting && panel.page!=CHORUS_PAGE)
        for (int i=0;i<27;i++)
            if ((taps&(1u<<i)) && keys[i]>=0) first_note();
    play_keys(down,taps);
    panel.master=pad.master*pad.master/256;
}

static void frame(void)
{
    static const uint8_t levels[]={0,FM1P_LED_FAINT,FM1P_LED_MID,FM1P_LED_LIT};
    for (int i=0;i<27;i++) lamp(14+i,levels[key_state(keys[i])]);
    lamp(0,bank_no?0:255);
    lamp(1,bank_no?255:0);
    lamp(PLAY_STOP,panel.mute?56+(wave_at(now*2097152u)>>10):255);
    lamp(FX,panel.page?255:0);
    lamp(EDIT,panel.page==CHORUS_PAGE?255:0);
    lamp(REC,panel.automatic?255:0);
    lamp(SEQ,journey.on?255:0);
    lamp(HOME,panel.help?255:0);
    if (pad.lcd_writes && now-last_frame<FRAME_MS) return;
    last_frame=now;
    paint(now);
    fm1p_lcd_out_native(&pad,screen);
}

uint32_t fm1core_labels_epoch(void) { return 1+panel.page; }

const char *fm1core_label(int32_t which)
{
    static const char *const black[]={"QUEST","LOVE","KNOWLEDGE","DETACH","UNITY",
                                      "WONDER","VANISH","JET","RAIL","MARKET","STYLE"};
    static const char *const parameters[]={
        "MUSIC","FIELD","ECHO","HUMAN","ROOT","LIGHT","TIDE","BLOOM",
        "PULSE","RATE","DRIFT","RANGE","MIN MS","MAX MS","REPEAT","TONE",
        "BIRDS","RATE","FAR","REPLY"};
    if (which>=FM1CORE_LBL_BLACK0 && which<FM1CORE_LBL_N) return black[which-FM1CORE_LBL_BLACK0];
    if (which>=FM1P_E_K1 && which<=FM1P_E_K4)
        return parameters[4*panel.page+which-FM1P_E_K1];
    return NULL;
}

static void ui_info(char *buf,uint32_t n)
{
    snprintf(buf,n,"%s %s %s %s",valleys[panel.scene].name,styles[panel.style],
             panel.mute?"STOP":"PLAY",journey.on?"JOURNEY":"");
}

static void init(int demo)
{
    fm1p_panel_default(&pad);
    if (!pad.master) pad.master=900;
    start_sound();
    stop_transport();
    frame();
}

// The FM-1 renders 64 stereo frames of signed 24-bit PCM per half-buffer.
static void audio(int16_t *out,uint32_t frames)
{
    _Static_assert(FM1P_BLOCK%BLOCK==0 && FM1P_FS==RATE,"Unexpected host audio format");
    int32_t pcm[2*BLOCK];
    for (uint32_t i=0;i<frames;i+=BLOCK) {
        render(pcm,now);
        for (int j=0;j<2*BLOCK;j++) *out++=pcm[j]>>8;
    }
}

const fm1core_t *fm1core_get(uint32_t abi)
{
    static const fm1core_t core={
        .abi_version=FM1CORE_ABI, .id=FM1CORE_ID, .name=FM1CORE_NAME,
        .version=FM1CORE_VERSION, .source_url=FM1CORE_SOURCE,
        .family="felucca_bsp", .license="AGPL-3.0-only AND GPL-3.0-only",
        .panel=&pad, .keymap=&matrix[0][0],
        .button_names={"FX","SEL","ENV","LFO","EDIT","GLO","HOME","SAVE","ARP","SEQ","PLAY","REC","OCT-","OCT+"},
        .init=init, .tick=tick, .frame=frame, .audio=audio, .midi_in=midi_in, .ui_info=ui_info
    };
    return abi==FM1CORE_ABI ? &core : NULL;
}
