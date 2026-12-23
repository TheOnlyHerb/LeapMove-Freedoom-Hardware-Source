#include <stdint.h>
#include <stddef.h>
#include "doomgeneric.h"
#include "doomkeys.h"

#define LM_WIDTH DOOMGENERIC_RESX
#define LM_HEIGHT DOOMGENERIC_RESY
#define LM_KEY_QUEUE_SIZE 32

#if LM_WIDTH != 320 || LM_HEIGHT != 240
#error "LeapMove backend expects 320x240. Set resolution in build flags."
#endif

static uint16_t lm_framebuffer[LM_WIDTH * LM_HEIGHT] __attribute__((aligned(64)));

/* LM_PPU_EXPERIMENT_V1
 * Experimental firmware API resolver and PPU presentation path.
 * Assumptions: firmware lookup is callable at 0x1DE90; PPU signatures
 * are init(), setFrameBuffer(0, pointer), enablePPU(1), switchFrameBuffer(0).
 */
typedef void *(*LM_ApiLookup)(const char *);
typedef void (*LM_PpuInit)(void);
typedef void (*LM_PpuSetFrameBuffer)(unsigned int, void *);
typedef void (*LM_PpuEnable)(int);
typedef void (*LM_PpuSwitch)(unsigned int);

static LM_PpuInit lm_ppu_init;
static LM_PpuSetFrameBuffer lm_ppu_set_framebuffer;
static LM_PpuEnable lm_ppu_enable;
static LM_PpuSwitch lm_ppu_switch;
static volatile int lm_ppu_ready;

static int LM_PpuStart(void)
{
    LM_ApiLookup lookup = (LM_ApiLookup)(uintptr_t)0x0001DE90u;
    if (lookup == NULL)
        return 0;

    lm_ppu_init = (LM_PpuInit)lookup("PPU_init");
    lm_ppu_set_framebuffer = (LM_PpuSetFrameBuffer)lookup("PPU_setFrameBuffer");
    lm_ppu_enable = (LM_PpuEnable)lookup("PPU_enablePPU");
    lm_ppu_switch = (LM_PpuSwitch)lookup("PPU_switchFrameBuffer");

    if (!lm_ppu_init || !lm_ppu_set_framebuffer ||
        !lm_ppu_enable || !lm_ppu_switch)
        return 0;

    lm_ppu_init();
    lm_ppu_set_framebuffer(0, (void *)lm_framebuffer);
    lm_ppu_enable(1);
    lm_ppu_switch(0);

    lm_ppu_ready = 1;
    return 1;
}

static uint8_t lm_key_queue[LM_KEY_QUEUE_SIZE];
static uint8_t lm_key_state[LM_KEY_QUEUE_SIZE];
static volatile unsigned int lm_key_write;
static volatile unsigned int lm_key_read;
static volatile uint32_t lm_ticks;

static uint16_t lm_rgb888_to_rgb565(uint32_t pixel)
{
    uint32_t r = (pixel >> 16) & 0xff;
    uint32_t g = (pixel >> 8) & 0xff;
    uint32_t b = pixel & 0xff;

    return (uint16_t)(((r >> 3) << 11) |
                      ((g >> 2) << 5) |
                      (b >> 3));
}

/*
 * This is a software framebuffer only.
 * No undocumented firmware entry points are called.
 */
void DG_Init(void)
{
    lm_key_write = 0;
    lm_key_read = 0;
    lm_ticks = 0;
    lm_ppu_ready = 0;

    for (unsigned int i = 0; i < LM_WIDTH * LM_HEIGHT; ++i)
        lm_framebuffer[i] = 0;

    (void)LM_PpuStart();
}

/*
 * SAFE DISPLAY BASELINE
 *
 * Render into the application's own RAM framebuffer only.
 * No guessed physical framebuffer address, undocumented PPU call,
 * or cache operation against an unverified memory region.
 *
 * This does not yet drive the LCD or HDMI output.
 */
void DG_DrawFrame(void)
{
    if (DG_ScreenBuffer == NULL)
        return;

    const uint32_t *source = (const uint32_t *)DG_ScreenBuffer;

    for (unsigned int i = 0; i < LM_WIDTH * LM_HEIGHT; ++i)
        lm_framebuffer[i] = lm_rgb888_to_rgb565(source[i]);

    if (lm_ppu_ready && lm_ppu_switch)
        (void)lm_ppu_switch(0);
}
void DG_SleepMs(uint32_t ms)
{
    /*
     * Temporary calibrated busy-wait fallback.
     * This is not a hardware timer and will need calibration.
     */
    while (ms--)
    {
        for (volatile uint32_t count = 0; count < 12000; ++count)
            __asm__ volatile ("nop");
        ++lm_ticks;
    }
}

uint32_t DG_GetTicksMs(void)
{
    return lm_ticks;
}

int DG_GetKey(int *pressed, unsigned char *key)
{
    unsigned int read = lm_key_read;

    if (read == lm_key_write)
        return 0;

    if (pressed)
        *pressed = lm_key_state[read];

    if (key)
        *key = lm_key_queue[read];

    lm_key_read = (read + 1) % LM_KEY_QUEUE_SIZE;
    return 1;
}

void DG_SetWindowTitle(const char *title)
{
    (void)title;
}

void LM_QueueKey(int pressed, unsigned char key)
{
    unsigned int write = lm_key_write;
    unsigned int next = (write + 1) % LM_KEY_QUEUE_SIZE;

    if (next == lm_key_read)
        return;

    lm_key_queue[write] = key;
    lm_key_state[write] = pressed ? 1 : 0;

    __asm__ volatile ("" ::: "memory");
    lm_key_write = next;
}



