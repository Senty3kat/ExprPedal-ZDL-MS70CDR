/* Generated from manifest.json. Do not edit by hand. */
#ifndef EXPR_PARAMS_H
#define EXPR_PARAMS_H

#define EXPR_PARAM_COUNT 6

#define EXPR_SLOT_INDEX 0
#define EXPR_SLOT_SLOT 5
#define EXPR_SLOT_TYPE_KNOB 1
#define EXPR_SLOT_UI_MIN 0
#define EXPR_SLOT_UI_MAX 5
#define EXPR_SLOT_UI_DEFAULT 0
#define EXPR_SLOT_AUDIO_MIN 0.0f
#define EXPR_SLOT_AUDIO_MAX 1.0f
#define EXPR_SLOT_DEFAULT_NORM 0.0f

#define EXPR_PARAM_INDEX 1
#define EXPR_PARAM_SLOT 6
#define EXPR_PARAM_TYPE_KNOB 1
#define EXPR_PARAM_UI_MIN 0
#define EXPR_PARAM_UI_MAX 8
#define EXPR_PARAM_UI_DEFAULT 1
#define EXPR_PARAM_AUDIO_MIN 0.0f
#define EXPR_PARAM_AUDIO_MAX 1.0f
#define EXPR_PARAM_DEFAULT_NORM 0.125f

#define EXPR_MIN_INDEX 2
#define EXPR_MIN_SLOT 7
#define EXPR_MIN_TYPE_KNOB 1
#define EXPR_MIN_UI_MIN 0
#define EXPR_MIN_UI_MAX 100
#define EXPR_MIN_UI_DEFAULT 0
#define EXPR_MIN_AUDIO_MIN 0.0f
#define EXPR_MIN_AUDIO_MAX 1.0f
#define EXPR_MIN_DEFAULT_NORM 0.0f

#define EXPR_MAX_INDEX 3
#define EXPR_MAX_SLOT 8
#define EXPR_MAX_TYPE_KNOB 1
#define EXPR_MAX_UI_MIN 0
#define EXPR_MAX_UI_MAX 100
#define EXPR_MAX_UI_DEFAULT 100
#define EXPR_MAX_AUDIO_MIN 0.0f
#define EXPR_MAX_AUDIO_MAX 1.0f
#define EXPR_MAX_DEFAULT_NORM 1.0f

#define EXPR_SMOOTH_INDEX 4
#define EXPR_SMOOTH_SLOT 9
#define EXPR_SMOOTH_TYPE_KNOB 1
#define EXPR_SMOOTH_UI_MIN 0
#define EXPR_SMOOTH_UI_MAX 20
#define EXPR_SMOOTH_UI_DEFAULT 1
#define EXPR_SMOOTH_AUDIO_MIN 0.0f
#define EXPR_SMOOTH_AUDIO_MAX 1.0f
#define EXPR_SMOOTH_DEFAULT_NORM 0.05f

#define EXPR_CURVE_INDEX 5
#define EXPR_CURVE_SLOT 10
#define EXPR_CURVE_TYPE_KNOB 1
#define EXPR_CURVE_UI_MIN 0
#define EXPR_CURVE_UI_MAX 2
#define EXPR_CURVE_UI_DEFAULT 0
#define EXPR_CURVE_AUDIO_MIN 0.0f
#define EXPR_CURVE_AUDIO_MAX 1.0f
#define EXPR_CURVE_DEFAULT_NORM 0.0f
int ZDL_GetLabel_0(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "Slot1";
    else if (value <= 1u) s = "Slot2";
    else if (value <= 2u) s = "Slot3";
    else if (value <= 3u) s = "Slot4";
    else if (value <= 4u) s = "Slot5";
    else s = "Slot6";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}
int ZDL_GetLabel_1(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "Knob1";
    else if (value <= 1u) s = "Knob2";
    else if (value <= 2u) s = "Knob3";
    else if (value <= 3u) s = "Knob4";
    else if (value <= 4u) s = "Knob5";
    else if (value <= 5u) s = "Knob6";
    else if (value <= 6u) s = "Knob7";
    else if (value <= 7u) s = "Knob8";
    else s = "Knob9";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}
int ZDL_GetLabel_5(unsigned int value, char *out) {
    const char *s; int i;
    if (value <= 0u) s = "Lin";
    else if (value <= 1u) s = "Log";
    else s = "RLog";
    for (i=0; i<7; ++i) { out[i]=s[i]; if (!s[i]) return i; }
    out[7]=0; return 7;
}

#endif /* EXPR_PARAMS_H */
