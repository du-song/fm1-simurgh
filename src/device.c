/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 Leo Kuroshita (@kurogedelic), Hügelton Instruments */
// Startup, timer and update hooks adapted from felucca-bsp examples/hwtest.
#include <stdint.h>
#define FELUCCA_OTA 1
#define FELUCCA_ID "FM-1_730004"
#define FELUCCA_USB_MANUFACTURER "Simurgh"
#define FELUCCA_USB_PRODUCT "Simurgh FM-1"
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#include "fm1_time.h"
#include "fm1_sys.h"
#include "fm1_irq.h"
#include "fm1_guard.h"
#include "fm1_timer.h"
#include "fm1_audio.h"
#include "fm1_input.h"
#include "fm1_adc.h"
#include "fm1_lcd.h"
#include "fm1_flash.h"
#include "libc.c"
#include "usb.c"
#include "ota.c"

extern uint32_t _data_start[], _data_end[], _data_load[], _bss_start[], _bss_end[];
extern uint32_t _rt_start[], _rt_end[], _rt_load[];   /* code that runs from RAM: the flash driver (fm1_flash.h) */

static volatile uint32_t ms;
static uint32_t boots_ok;
/* volatile (felucca-bsp#17): a static the compiler sees only ever given the magic took it as zero at start, shrank
 * magic and pending to 1-bit flags and dropped the compare, so what the stock firmware left in RAM passed for a
 * record and the first boot after an install landed in UBOOT */
static volatile struct { uint32_t magic, pending, failed; } guard __attribute__((section(".noinit")));
void fm1_timer5_irq(void)                       /* 10 kHz: key scan, ms, USB at 2 kHz */
{
    static uint32_t sub, last, acc;
    uint32_t t = fm1_ticks();
    fm1_timer5_ack();
    fm1_input_tick();
    acc += t - last;
    last = t;
    while (acc >= 1000u * FM1_TICKS_PER_US) {
        acc -= 1000u * FM1_TICKS_PER_US;
        ms++;
    }
    if (++sub == 5u) {
        sub = 0;
        usb_poll();
    }
}
extern void isr_timer5(void);

/* ---- screen colours and application drawing use the board panel driver ---- */
enum { RED = 0xF800, GRN = 0x07E0, BLU = 0x001F, WHT = 0xFFFF, BLK = 0, DIM = 0x2104, CYN = 0x07FF, YEL = 0xFFE0 };

/* ---- the update (ota.c): the installer's M-UPGRADE session over USB-MIDI ---- */
static uint8_t flash_ok;                        /* the expected flash part: the update may write it */
static uint32_t ota_now_ms(void) { return ms; }
static void ota_idle(void) { fm1_wdt_feed(); }
static int ota_in_area(uint32_t off, uint32_t n) { return FL_IN(off, n, OTA_AREA, OTA_AREA + OTA_AREA_LEN); }
static int ota_erase(uint32_t off)
{
    uint32_t took;
    if (!ota_in_area(off, 0x1000u) || (off & 0xFFFu))
        return -8;
    return fl_erase4k(off, &took);
}
static int ota_prog(uint32_t off, const void *p, uint32_t n)
{
    if (!ota_in_area(off, n))
        return -8;
    return fl_write(off, p, n);
}
static int ota_fread(uint32_t off, void *p, uint32_t n)
{
    return fl_read(off, p, n);
}
static void ota_show(uint32_t step, int32_t code)   /* the steps as a bar across the bottom; red on a failure */
{
    fm1_lcd_fill_rect(0, 200, 240, 24, BLK);
    if (step < 9u)
        fm1_lcd_fill_rect(0, 200, (step > 6u ? 6u : step) * 40u, 24, CYN);
    else
        fm1_lcd_fill_rect(0, 200, 240, 24, code == 1 ? GRN : RED);
}
static void ota_commit(const uint8_t *parm)
{
    guard.pending = 0;                          /* an intentional reset, not a failed boot */
    guard.failed = 0;
    usb_detach();
    fm1_delay_ms(30);
    fm1_enter_update(parm);
}

/* A fault shows red before reboot. */
static void fm1_fault(const fm1_crash_t *c)
{
    (void)c;
    fm1_lcd_fill_rect(0, 0, 240, 240, RED);
    fm1_delay_ms(1500);
    fm1_reboot();
}

#include "play.h"
#include "display.h"

extern void isr_alnk0(void);
static int32_t dma[4*BLOCK] __attribute__((aligned(32)));

void fm1_alnk0_irq(void)
{
    uint8_t flags=fm1_audio_pending();
    fm1_audio_ack_aux(flags);
    if (flags & FM1_AUDIO_HALF) {
        int32_t *p=dma+fm1_audio_free_half()*2*BLOCK;
        render(p,ms);
        fm1_audio_ack_half();
    }
}

static void open_audio(void)
{
    if (fm1_audio_init_checked(dma,4*BLOCK,2*BLOCK,FM1_AUDIO_RATE,isr_alnk0,3)) {
        fm1_lcd_fill_rect(0,0,240,240,RED);
        fm1_delay_ms(1500);
        fm1_reboot();
    }
}

static void read_master(void)
{
    int a=fm1_adc_read(FM1_ADC_MASTER);
    if (a>=0) panel.master=a*a/256;
}

static void read_panel(void)
{
    uint32_t pressed=fm1_input_edges(0), taps=fm1_input_note_edges();
    int steps_in[7];
    for (int i=0;i<7;i++) steps_in[i]=fm1_enc_take(i);
    fm1_irq_off();
    journey_tick(ms);
    buttons(pressed);
    for (int i=0;i<7;i++) knob(i,steps_in[i]);
    play_keys(fm1_in.notes,taps);
    if (mi_w!=mi_r) {
        uint32_t pkt=midi_in_q[mi_r%MQ];
        RING_PUBLISH();
        mi_r++;
        midi_event(pkt);
    }
    fm1_irq_on();
}

static void lamps(uint32_t now)
{
    // Each hardware LED has one channel. Mirror the LCD colours with intensity.
    for (int i=0;i<27;i++) {
        static const uint8_t level[]={0,FM1_ANIM_GLOW,12,FM1_ANIM_FULL};
        fm1_led_lv[14+i]=level[key_state(keys[i])];
    }
    fm1_led_lv[0]=bank_no ? 0 : FM1_ANIM_FULL;
    fm1_led_lv[1]=bank_no ? FM1_ANIM_FULL : 0;
    fm1_led_lv[PLAY_STOP]=panel.mute ? 14+(wave_at(now*2097152u)>>12) : FM1_ANIM_FULL;
    fm1_led_lv[FX]=panel.page ? FM1_ANIM_FULL : 0;
    fm1_led_lv[EDIT]=panel.page==CHORUS_PAGE ? FM1_ANIM_FULL : 0;
    fm1_led_lv[REC]=panel.automatic ? FM1_ANIM_FULL : 0;
    fm1_led_lv[SEQ]=journey.on ? FM1_ANIM_FULL : 0;
    fm1_led_lv[HOME]=panel.help ? FM1_ANIM_FULL : 0;
}

static void app_main(void)
{
    uint32_t id=fl_jedec(), last=0, pot=0;
    flash_ok=id==0x856014u || id==0xB36014u;
    if (flash_ok) ota_boot_cleanup();
    fm1_lcd_init();
    fm1_input_init();
    fm1_adc_init();
    read_master();
    read_master();
    seed ^= fm1_ticks();
    start_sound();
    stop_transport();
    paint(0);
    fm1_lcd_blit(0,0,240,240,screen,240*240);
    fm1_led_levels_start();
    lamps(0);
    usb_start();
    fm1_timer5_start(isr_timer5,4);
    open_audio();
    fm1_guard_lock_top();
    fm1_lcd_backlight(1);
    fm1_irq_enable_all();
    for (;;) {
        uint32_t now=ms;
        fm1_wdt_feed();
        usb_retry(now);
        if (usb.uboot_req) {
            guard.pending=0;
            usb_detach();
            fm1_enter_uboot();
        }
        ota_service();
        if (usb.ota_req) {
            usb.ota_req=0;
            if (flash_ok) {
                fm1_irq_off();
                fm1_audio_stop();
                fm1_irq_on();
                ota_session();
                fm1_irq_off();
                fm1_guard_unlock_top();
                open_audio();
                fm1_guard_lock_top();
                fm1_irq_on();
            }
        }
        if (!boots_ok && now>2000u) {
            boots_ok=1;
            guard.pending=guard.failed=0;
        }
        read_panel();
        if (now-pot>=24) {
            pot=now;
            read_master();
            lamps(now);
        }
        if (now-last>=FRAME_MS) {
            last=now;
            paint(now);
            // Keep the panel live between strips of the LCD transfer.
            for (int y=0;y<240;y+=12) {
                fm1_lcd_blit(0,y,240,12,screen+y*240,240*12);
                read_panel();
            }
        }
    }
}

void fm1_cstart(void)
{
    uint32_t *s, *d;
    fm1_time_init();
    fm1_wdt_arm(0x0D);
    if (guard.magic != 0x53494D31u || guard.pending > 1u || guard.failed > 1u) {   /* they only ever hold 0 or 1 */
        guard.magic = 0x53494D31u;
        guard.failed = 0;
        guard.pending = 0;
    }
    if (guard.pending)
        guard.failed++;
    guard.pending = 1;
    if (guard.failed >= 2u) {
        guard.failed = 0;
        guard.pending = 0;
        fm1_enter_uboot();
    }
    fm1_irq_init();
    for (d = _bss_start; d < _bss_end; d++)
        *d = 0;
    for (s = _data_load, d = _data_start; d < _data_end; s++, d++)
        *d = *s;
    for (s = _rt_load, d = _rt_start; d < _rt_end; s++, d++)    /* the flash driver, run from RAM */
        *d = *s;
    fm1_guard_enable(FM1_GUARD_STACK | FM1_GUARD_WRITE | FM1_GUARD_BUS | FM1_GUARD_PC);
    app_main();
    for (;;)
        ;
}
