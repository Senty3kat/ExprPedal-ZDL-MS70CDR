/*
 * expr.c -- ExprPedal: expression pedal -> any effect parameter (MS-70CDR ZDL).
 *
 * No PC, no SysEx: the ZDL reads the pedal byte, drives the animated LCD
 * picture, and publishes settings at a FIXED address 0xC00F18A0 — the exact
 * layout that worked in 0.21m. The CFW hook expr_bridge reads it directly
 * (no ctx[3] indirection, which broke the parameter write in 0.22m).
 *
 * Config layout at 0xC00F18A0:
 *   +0  active (0/1)
 *   +4  slot     0..5
 *   +8  param    OS param 3..11 (UI Knob1..Knob9 -> +2; 3=Knob1 .. 11=Knob9)
 *   +12 min      0..100
 *   +16 max      0..100
 *   +20 curve    0/1/2
 *   +24 smooth   0..20
 *   +28 pedal     smoothed pedal byte 0..255
 *   +32 throttle counter (owned by the hook)
 *
 * Knobs (UI 0..100, LineSel clones may arrive as 0..1):
 *   Slot 0..5, Param 0..8 (Knob1..Knob9), Min 0..100, Max 0..100,
 *   Smooth 0..20, Curve 0=linear / 1=log / 2=reverse log.
 */

#include <stdint.h>

#include "../include/zoom_params.h"
#include "exprpedal_params.h"

#ifndef EXPR_AUDIO_FUNC
#define EXPR_AUDIO_FUNC Fx_DYN_ExprPedal
#endif

#define EX_DO_PRAGMA(x) _Pragma(#x)
#define EX_EXPAND_PRAGMA(x) EX_DO_PRAGMA(x)
#define EX_CODE_SECTION(f) EX_EXPAND_PRAGMA(CODE_SECTION(f, ".audio"))

EX_CODE_SECTION(EXPR_AUDIO_FUNC)

#define ZDL_PTR(type, word) ((type)(uintptr_t)(word))

#define EXPR_ENTRY_ADDR   0xC00F18A0u      /* active @+0, arena base @+4 */
#define EX_ADC            (*(volatile uint8_t *)(uintptr_t)0xC00EF7BBu)

#define EX_SM_X0     0.22675737f   /* 1 / (0.1 ms * 44100) */
#define EX_LOG2E     1.44269504f
#define EX_STATE_MAGIC 0x45585032u
#define EX_STATE_VER   5u
#define EX_FRAMES_OFF  0x1000u      /* arena: cached copy of all 8 RLE frames */

typedef struct ExState {
    uint32_t magic;
    uint32_t version;
    uint32_t initialized;
    uint32_t slot;
    uint32_t param;
    uint32_t min;
    uint32_t max;
    uint32_t curve;
    uint32_t smooth;
    uint32_t bias;
    uint32_t tick;        /* block counter for config publishing */
    float g;              /* smoothed pedal 0..1 */
    uint32_t frame;       /* frame currently on the LCD */
    uint32_t shown;       /* 0 until the first copy */
} ExState;

typedef union { float f; uint32_t u; } ExBits;

/* Animated screen frames (RLE blobs appended by the linker). */
extern const uint32_t Expr_Frames[];
extern uint32_t Expr_Pic[];
#ifndef EXPR_FRAMES
#define EXPR_FRAMES 8
#endif
#ifndef EXPR_PIC_WORDS
#define EXPR_PIC_WORDS 0
#endif

#define EX_SLOT_SLOT   (EXPR_SLOT_SLOT)
#define EX_PARAM_SLOT  (EXPR_PARAM_SLOT)
#define EX_MIN_SLOT    (EXPR_MIN_SLOT)
#define EX_MAX_SLOT    (EXPR_MAX_SLOT)
#define EX_SM_SLOT     (EXPR_SMOOTH_SLOT)
#define EX_CURVE_SLOT  (EXPR_CURVE_SLOT)
#define EX_BIAS_SLOT   (EXPR_BIAS_SLOT)

/* UI value arrives as 0..100 (LineSel clones: 0..1). */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_ui))
static inline float ex_ui(float raw, float def_ui)
{
    if (!(raw >= 0.0f && raw <= 100.0f)) return def_ui;
    if (raw <= 1.0f) return raw * 100.0f;
    return raw;
}

/* 2^x on [-150,4] without math.h (duckjr dj_exp2, extended range). */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_exp2))
static inline float ex_exp2(float x)
{
    if (x < -150.0f) x = -150.0f;
    if (x > 4.0f) x = 4.0f;
    int32_t i = (int32_t)x;
    if ((float)i > x) i -= 1;
    float f = x - (float)i;
    float p = 1.0f + f * (0.69606564f + f * (0.22449433f + f * 0.07944023f));
    ExBits v;
    v.u = ((uint32_t)(i + 127)) << 23;
    return v.f * p;
}

/* Reciprocal without a runtime divf helper (safe on [-large,large]). */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_rcp))
static inline float ex_rcp(float x)
{
    ExBits u;
    u.f = x;
    u.u = 0x7EF311C3u - u.u;          /* seed ~1/x */
    float r = u.f;
    r = r * (2.0f - x * r);
    r = r * (2.0f - x * r);
    return r;
}

/* log2(x) for x in [1e-6, 16], no math.h. Mantissa series in t=(m-1)/(m+1). */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_log2))
static inline float ex_log2(float x)
{
    ExBits u;
    u.f = x;
    int32_t e = (int32_t)((u.u >> 23) & 0xFFu) - 127;
    u.u = (u.u & 0x007FFFFFu) | 0x3F800000u;   /* mantissa m in [1,2) */
    float m = u.f;
    float t = (m - 1.0f) * ex_rcp(m + 1.0f);
    float t2 = t * t;
    float p = t * (1.0f + t2 * (0.33333333f + t2 * (0.2f + t2 * 0.14285714f)));
    return (float)e + 2.88539008f * p;
}

/* x^k for x in [0,1], k in [0.35,2.8], via 2^(k*log2(x)). */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_pow01))
static inline float ex_pow01(float x, float k)
{
    if (x <= 0.0f) return 0.0f;
    if (x >= 1.0f) return 1.0f;
    return ex_exp2(k * ex_log2(x));
}

/* Curves 0..6:
 * 0 Lin, 1 Log (v^2), 2 RLog (1-(1-v)^2),
 * 3 S (smoothstep), 4 reverse S, 5 Exp, 6 reverse Exp.
 * All map 0->0 and 1->1 exactly, so Min/Max stay the true endpoints. */
EX_DO_PRAGMA(FUNC_ALWAYS_INLINE(ex_apply_curve))
static inline float ex_apply_curve(float v, uint32_t mode)
{
    float t;
    if (mode == 1u) return v * v;
    if (mode == 2u) { t = 1.0f - v; return 1.0f - t * t; }
    if (mode == 3u) return v * v * (3.0f - 2.0f * v);                 /* S */
    if (mode == 4u) { t = 1.0f - v; return 1.0f - t * t * (3.0f - 2.0f * t); } /* reverse S */
    if (mode == 5u) { t = ex_exp2(4.0f * v); return (t - 1.0f) * (1.0f / 15.0f); } /* Exp */
    if (mode == 6u) { t = ex_exp2(4.0f * (1.0f - v)); return (16.0f - t) * (1.0f / 15.0f); } /* reverse Exp */
    return v;
}

void EXPR_AUDIO_FUNC(unsigned int *ctx)
{
    /* Linker init guard: copy magicA into magicB on every block. */
    unsigned int *magicSrc = ZDL_PTR(unsigned int *, ctx[12]);
    unsigned int *magicDst = ZDL_PTR(unsigned int *, *(unsigned int *)ZDL_PTR(unsigned int *, ctx[11]));
    *magicDst = *magicSrc;

    volatile uint32_t *entry = ZDL_PTR(volatile uint32_t *, EXPR_ENTRY_ADDR);
    float *params = ZDL_PTR(float *, ctx[1]);
    float *fxBuf  = ZDL_PTR(float *, ctx[5]);         /* in-place audio, 8L+8R */
    uint32_t ownSlot = (uint32_t)ctx[0];              /* slot this effect lives in */
    if (params[0] < 0.5f) { entry[0] = 0u; return; }   /* bypass: stop */

    /* Persistent state at the start of our own ctx[3] arena (duckjr convention). */
    volatile unsigned int *arena_desc = ZDL_PTR(volatile unsigned int *, ctx[3]);
    if (!arena_desc) return;
    uintptr_t base = (uintptr_t)arena_desc[0];
    if (base == 0u || (base & 3u) != 0u) return;
    ExState *st = ZDL_PTR(ExState *, base);
    if (st->magic != EX_STATE_MAGIC || st->version != EX_STATE_VER || !st->initialized) {
        st->magic = EX_STATE_MAGIC;
        st->version = EX_STATE_VER;
        st->initialized = 1u;
        st->slot = 0xFFFFFFFFu;
        st->param = 0xFFFFFFFFu;
        st->min = 0xFFFFFFFFu;
        st->max = 0xFFFFFFFFu;
        st->curve = 0xFFFFFFFFu;
        st->smooth = 0xFFFFFFFFu;
        st->bias = 0xFFFFFFFFu;
        st->tick = 0u;
        st->g = 0.0f;
        st->frame = 0xFFFFFFFFu;
        st->shown = 0u;
#if EXPR_PIC_WORDS > 0
        /* Vocowder pattern: copy all RLE frames from .const into our arena
         * once at init, so the audio callback never reads .const tables.
         * Only Expr_Pic (the firmware's live screen) stays in .const. */
        {
            volatile uint32_t *dst = (volatile uint32_t *)(base + EX_FRAMES_OFF);
            for (uint32_t f = 0u; f < (uint32_t)EXPR_FRAMES; f++) {
                const uint32_t *src = Expr_Frames + f * (uint32_t)EXPR_PIC_WORDS;
                for (uint32_t w = 0u; w < (uint32_t)EXPR_PIC_WORDS; w++) {
                    dst[f * (uint32_t)EXPR_PIC_WORDS + w] = src[w];
                }
            }
        }
#endif
    }

    float slotUi  = ex_ui(params[EX_SLOT_SLOT],  0.0f);
    float paramUi = ex_ui(params[EX_PARAM_SLOT], 0.0f);
    float minUi   = ex_ui(params[EX_MIN_SLOT],   0.0f);
    float maxUi   = ex_ui(params[EX_MAX_SLOT], 100.0f);
    float smUi    = ex_ui(params[EX_SM_SLOT],    8.0f);
    float curveUi = ex_ui(params[EX_CURVE_SLOT], 0.0f);
    float biasUi  = ex_ui(params[EX_BIAS_SLOT], 50.0f);

    /* Min > Max means inverted travel (remap runs downwards). */
    if (smUi > 20.0f) smUi = 20.0f;

    uint32_t slot = (uint32_t)(int32_t)(slotUi + 0.5f);   /* code 0..5, GUI shows Slot1..6 */
    if (slot > 5u) slot = 5u;
    uint32_t knob = (uint32_t)(int32_t)(paramUi + 0.5f);   /* UI Knob1..Knob9 = 0..8 */
    if (knob > 8u) knob = 8u;
    uint32_t param = knob + 2u;        /* UI Knob1(idx0)->OS param 2 = target Knob1 */
    uint32_t curve = (uint32_t)(int32_t)(curveUi + 0.5f);
    if (curve > 6u) curve = 0u;
    uint32_t lo   = (uint32_t)(int32_t)(minUi + 0.5f);
    uint32_t hi   = (uint32_t)(int32_t)(maxUi + 0.5f);
    uint32_t smth = (uint32_t)(int32_t)(smUi + 0.5f);
    uint32_t bias = (uint32_t)(int32_t)(biasUi + 0.5f);
    if (bias > 100u) bias = 100u;

    /* Publish settings only on change. The hook samples at ~80 Hz, so one
     * dirty flag is enough; it clears it after reading. */
    uint32_t dirty = 0u;
    if (!st->shown || slot != st->slot || param != st->param ||
        lo != st->min || hi != st->max || curve != st->curve ||
        smth != st->smooth || bias != st->bias) {
        st->slot = slot; st->param = param; st->min = lo;
        st->max = hi; st->curve = curve; st->smooth = smth;
        st->bias = bias;
        dirty = 1u;
        st->shown = 1u;
    }

    /* Pedal byte -> truncated ADC -> curve -> Min/Max -> smoothing.
     * The physical pedal never reaches the top of the ADC range: codes above
     * 200 are clipped to 200, the rest 0..200 is mapped to 0..1. The curve
     * shapes the pedal travel inside 0..1; Min/Max then map that into the
     * OUTPUT range of the target knob, so the curve always stays entirely
     * inside [Min, Max] and a narrow range gives finer resolution. */
    uint32_t adc = (uint32_t)EX_ADC;
    if (adc > 200u) adc = 200u;
    float raw = (float)adc * (1.0f / 200.0f);
    float shaped;
    /* Bias shifts the centre of ANY curve: exponent k = 2^((bias-50)/50*log2(4)).
     * Bias=50 -> k=1 (unchanged); 0 -> 0.35 (faster at start), 100 -> 2.8. */
    float k = ex_exp2(((float)bias - 50.0f) * 0.028f);
    shaped = ex_pow01(raw, k);
    shaped = ex_apply_curve(shaped, curve);
    float loF = lo * 0.01f;
    float hiF = hi * 0.01f;
    float v = loF + shaped * (hiF - loF);   /* curve stays inside [Min, Max] */
    /* Symmetric slew-rate smoothing. Smooth=1 crosses the full range in
     * ~0.1 s, Smooth=7 in ~0.26 s, Smooth=20 in ~2 s. The step is identical
     * up and down, including at the physical maximum — no snap: even Max is
     * reached through the same ramp. Smooth=0 leaves the raw ADC staircase. */
    if (smth == 0u) {
        st->g = v;                         /* no smoothing, visible staircase */
    } else {
        /* max_step = 0.001814 * exp(-0.15767*(smth-1)) per audio block. */
        float max_step = 0.00181422f * ex_exp2(-0.22741f * (float)(smth - 1u));
        float d = v - st->g;
        if (d >  max_step) d =  max_step;
        if (d < -max_step) d = -max_step;
        st->g += d;
        if (st->g < 0.0f) st->g = 0.0f; else if (st->g > 1.0f) st->g = 1.0f;
    }

    /* Volume-pedal mode: if the selected target slot is our own slot, the
     * chosen knob is ignored and the pedal becomes a plain volume pedal.
     * Gain is the smoothed value 0..1 (0 = silence, 1 = unity). The firmware
     * config stays inactive so its hook never turns our own knob. */
    if (slot == ownSlot) {
        int s;
        for (s = 0; s < 16; s++) fxBuf[s] *= st->g;
        entry[0] = 0u;                         /* stop the CFW hook */
        return;                                /* skip picture swap + config publish */
    }

#if EXPR_PIC_WORDS > 0
    /* Swap the LCD picture with the frame matching the pedal position. */
    {
        uint32_t fr = 0u;
        if      (st->g >= 0.93f) fr = 7u;
        else if (st->g >= 0.79f) fr = 6u;
        else if (st->g >= 0.64f) fr = 5u;
        else if (st->g >= 0.50f) fr = 4u;
        else if (st->g >= 0.36f) fr = 3u;
        else if (st->g >= 0.21f) fr = 2u;
        else if (st->g >= 0.07f) fr = 1u;
        if (fr != st->frame || !st->shown) {
            const uint32_t *src = (const uint32_t *)(base + EX_FRAMES_OFF)
                                + fr * (uint32_t)EXPR_PIC_WORDS;
            for (uint32_t i = 0; i < (uint32_t)EXPR_PIC_WORDS; i++) Expr_Pic[i] = src[i];
            st->frame = fr;
            st->shown = 1u;
        }
    }
#endif
    /* Publish at 0xC00F18A0 only once per 88 audio blocks (5512/88 = 62.5 Hz),
     * exactly the ADC poll rate. The hook cannot read faster than that, so
     * writing every block wasted bus cycles. ADC read and slew stay per block. */
    if ((st->tick & 87u) == 0u) {
        entry[0] = 1u;                       /* active: publish last */
        entry[1] = slot;
        entry[2] = param;
        entry[3] = lo;
        entry[4] = hi;
        entry[5] = curve;
        entry[6] = smth;
        /* float->int via 2^23 trick, no __c6xabi_fixfu helper. */
        ExBits pb;
        pb.f = st->g * 255.0f + 8388608.0f;   /* 2^23 */
        entry[7] = pb.u - 0x4B000000u;        /* pedal byte 0..255 */
    }
    st->tick++;
    (void)dirty;
}
