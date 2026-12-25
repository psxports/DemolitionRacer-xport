#include <stdlib.h>
#include <string.h>
#include <stdio.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

#define P32(a) (*(uint32 *)psx_addr((a), 4u))
#define P16(a) (*(uint16 *)psx_addr((a), 2u))
#define P8(a) (*(uint8 *)psx_addr((a), 1u))

typedef struct MENU_OPTION
{
    uint32 control_id;
    uint32 minimum;
    uint32 maximum;
    uint32 choice_count;
    uint32 *value;
    const uint32 *choices;
    uint32 *text_slots;
} MENU_OPTION;

MENU_NAVIGATION menu_nav;
MENU_OBJECTS menu_objects;
MENU_OBJECT_PACKETS menu_object_packets;

static MENU_OPTION menu_options[3];
static uint32 menu_option_count;

extern void pres_80094144(void);
extern void pres_80094238(void);
extern void pres_8009748C(void);
extern void pres_800983F4(void);
extern void pres_800991DC(void);
extern void pres_8009B270(void);
extern void pres_80094BF4(void);
extern void pres_8009B2A8(void);
extern void pres_800964DC(void);
extern void pres_80098404(void);
extern void pres_800985A8(void);
extern void pres_80099268(void);
extern void pres_80096E38(void);
extern void pres_8009414C(uint32 object);
extern void pres_80094240(uint32 object);
extern void pres_80097494(uint32 object);
extern void pres_800983FC(uint32 object);
extern void pres_800991E4(uint32 object);
extern void pres_8009B278(uint32 object);
extern void pres_80094E4C(uint32 object);
extern void pres_8009B2C8(uint32 object);
extern void pres_80098814(uint32 object);
extern void pres_80096608(uint32 object);
extern void pres_8009847C(uint32 object);
extern void pres_800986F4(uint32 object);
extern void pres_80099508(uint32 object);
extern void pres_8009B094(uint32 object);
extern void pres_80096ECC(uint32 object);
extern void pres_80093D1C(uint32 object);

typedef struct MENU_SCREEN
{
    void (*init)(void);
    void (*input)(uint32 object);
    const MENU_OBJECT_DESC *objects;
    uint32 count;
} MENU_SCREEN;

const MENU_GRADIENT name_cell_active = {32, 20, 0u, 0u, {{0, 160, 0}, {0, 160, 0}, {160, 160, 0}, {160, 160, 0}}};
const MENU_GRADIENT name_cell_empty = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}};
static const MENU_PREVIEW menu_preview = {1500, {0, 12, 0}, {0, 65536, 0}, {3276, 2457, 0}, {32, 32, 32}, {128, 128, 128}};

static const MENU_CURVE menu_curves[] = {
    {{4096u, 4096u}, {4096u, 0u}, {4096u, 512u}},
    {{4096u, 4096u}, {4096u, 0u}, {4096u, 512u}},
    {{0u, 0u}, {4096u, 4096u}, {224u, 4096u}},
    {{4096u, 4096u}, {0u, 0u}, {4096u, 224u}},
    {{4096u, 4096u}, {4096u, 4096u}, {224u, 4096u}},
    {{4096u, 0u}, {4096u, 4096u}, {224u, 4096u}},
    {{4096u, 4096u}, {0u, 4096u}, {4096u, 224u}},
    {{4096u, 4096u}, {4096u, 4096u}, {4096u, 4096u}},
    {{0u, 0u}, {4096u, 4096u}, {256u, 4096u}},
};

static const MENU_CHILD menu_children_0[] = {
    {0u, 0u, {.text_ref = 0x800A27D0u}, {472u, 213u}},
    {1u, 0u, {.sprite = "cross"}, {0x2000FFFDu, 0x0000FFFDu}},
    {8u},
};

static const MENU_CHILD menu_children_1[] = {
    {1u, 0u, {.sprite = "Bar2"}, {0x00010000u, 0x00020000u}},
    {1u, 0u, {.sprite = "Bar1"}, {0x20000000u, 0x80000000u}},
    {3u, 0u, {.gradient = {496, 3, 0u, 0u, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0x0000FF18u, 0x40000000u}},
    {8u},
};

static const MENU_CHILD menu_children_2[] = {
    {1u, 0u, {.sprite = "Dbar1"}, {0u, 0x00020000u}},
    {1u, 0u, {.sprite = "Dbar2"}, {0x40000000u, 0x80000000u}},
    {3u, 0u, {.gradient = {494, 3, 0u, 0u, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0u, 0x40000000u}},
    {3u, 0u, {.gradient = {6, 30, 0u, 0u, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0x40000000u, 0x20000002u}},
    {8u},
};

static const MENU_CHILD menu_children_3[] = {
    {0u, 0u, {.text_ref = 0x800A2834u}, {320u, 213u}},
    {1u, 0u, {.sprite = "triangle"}, {0x2000FFFDu, 0x0000FFFDu}},
    {8u},
};

static const MENU_CHILD menu_children_4[] = {
    {0u, 0u, {.text_ref = 0x800A42FCu}, {472u, 213u}},
    {1u, 0u, {.sprite = "cross"}, {0x2000FFFDu, 0x0000FFFDu}},
    {8u},
};

static const MENU_CHILD menu_children_5[] = {
    {0u, 0u, {.text_ref = 0x800A438Cu}, {320u, 213u}},
    {1u, 0u, {.sprite = "square"}, {0x2000FFFDu, 0x0000FFFDu}},
    {8u},
};

static const MENU_CHILD menu_children_6[] = {
    {1u, 1152u, {.sprite = "led"}, {0u, 0u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {3u, 0u, {.gradient = {191, 15, 0u, 0u, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {2u, 0x0000FFFFu}},
    {8u},
};

static const MENU_CHILD menu_children_7[] = {
    {1u, 1280u, {.sprite = "led"}, {0u, 0u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 1024u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {1u, 2048u, {.sprite = "led"}, {0x40000009u, 0x80000000u}},
    {3u, 0u, {.gradient = {191, 15, 0u, 0u, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {2u, 0x0000FFFFu}},
    {8u},
};

static const MENU_CHILD menu_children_8[] = {
    {1u, 32u, {.sprite = "Chick"}, {0x000200FFu, 0x00020078u}},
    {3u, 32u, {.gradient = {240, 66, 4294967196u, 0u, {{8, 16, 8}, {10, 16, 8}, {0, 0, 0}, {0, 0, 0}}}}, {4u, 2u}},
    {8u},
};

static const MENU_CHILD menu_children_9[] = {
    {1u, 32u, {.sprite = "Chase"}, {0x000202FFu, 0x00020078u}},
    {3u, 32u, {.gradient = {240, 66, 4294967196u, 0u, {{8, 16, 8}, {10, 16, 8}, {0, 0, 0}, {0, 0, 0}}}}, {4u, 2u}},
    {8u},
};

static const MENU_CHILD menu_children_10[] = {
    {0u, 256u, {.text_ref = 0x800A80CCu}, {0u, 0u}},
    {0u, 0u, {.text_ref = 0x800A8110u}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A8154u}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A8198u}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A81DCu}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A8220u}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A8264u}, {0x80000021u, 0u}},
    {0u, 0u, {.text_ref = 0x800A82A8u}, {0x80000021u, 0u}},
    {8u},
};

static const MENU_CHILD menu_children_11[] = {
    {3u, 128u, {.gradient = {32, 20, 0u, 0u, {{0, 160, 0}, {0, 160, 0}, {160, 160, 0}, {160, 160, 0}}}}, {0u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {3u, 0u, {.gradient = {32, 20, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0x40000002u, 0u}},
    {8u},
};

static const MENU_OBJECT_DESC menu_screen_0[] = {
    {0u, 0u, {.text_ref = 0x800A255Cu}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 144u, {.text_ref = 0x800A2928u}, {0u, 0u}, {0x00020100u, 0x000200D5u}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 16u, {.text_ref = 0x800A2B08u}, {0u, 0u}, {0x00020100u, 0x000200CBu}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 16u, {.text_ref = 0x800A29D0u}, {0u, 0u}, {0x00020100u, 0x000200CBu}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 16u, {.text_ref = 0x800A2C40u}, {0u, 0u}, {0x00020100u, 0x000200D5u}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 4u, {.text_ref = 0x800A25D4u}, {0u, 0u}, {0x00020100u, 77u}, {0x00020400u, 77u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A26D4u}, {5u, 5u}, {0x00020100u, 101u}, {0x0002FC00u, 101u}, {0x00020100u, 368u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 260u, {.text_ref = 0x800A2658u}, {5u, 5u}, {0x00020100u, 125u}, {0x00020400u, 125u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A2770u}, {0u, 0u}, {0x00020100u, 149u}, {0x0002FC00u, 149u}, {0x00020100u, 368u}, {&menu_curves[5], &menu_curves[6]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_1[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 4u, {.text_ref = 0x800A31E8u}, {5u, 5u}, {0x00020100u, 65u}, {0x00020400u, 65u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A3220u}, {5u, 5u}, {0x00020100u, 89u}, {0x00020400u, 89u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A325Cu}, {5u, 5u}, {0x00020100u, 113u}, {0x00020400u, 113u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A3294u}, {5u, 5u}, {0x00020100u, 137u}, {0x00020400u, 137u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A32CCu}, {5u, 5u}, {0x00020100u, 161u}, {0x00020400u, 161u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_2[] = {
    {0u, 0u, {.text_ref = 0x800A3468u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 4u, {.text_ref = 0x800A34C8u}, {0u, 0u}, {0x00020100u, 53u}, {0x00020400u, 53u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A3548u}, {0u, 0u}, {0x00020100u, 77u}, {0x0002FC00u, 77u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A35A0u}, {5u, 5u}, {0x00020100u, 101u}, {0x00020400u, 101u}, {0x00020100u, 0x0000FF80u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A364Cu}, {5u, 5u}, {0x00020100u, 125u}, {0x0002FC00u, 125u}, {0x00020100u, 368u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A36E0u}, {10u, 10u}, {0x00020100u, 149u}, {0x00020400u, 149u}, {0x00020100u, 368u}, {&menu_curves[5], &menu_curves[6]}, NULL},
    {0u, 4u, {.text_ref = 0x800A3798u}, {10u, 10u}, {0x00020100u, 173u}, {0x0002FC00u, 173u}, {0x00020100u, 368u}, {&menu_curves[5], &menu_curves[6]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_3[] = {
    {7u, 8224u, {0}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A3A44u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A3D58u}, {0u, 0u}, {248u, 0x0002001Bu}, {232u, 0x0002012Cu}, {232u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 272u, {.text_ref = 0x800A3CF0u}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 145u, {.sprite = "Arrow"}, {0u, 0u}, {0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {1u, 8u, {.sprite = "Arrow"}, {0u, 0u}, {0x000101FFu, 0x00020078u}, {0x00020240u, 0x00020078u}, {0x00020240u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {0u, 20u, {.text_ref = 0x800A3C2Cu}, {0u, 0u}, {0x00020100u, 101u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 20u, {.text_ref = 0x800A3C8Cu}, {0u, 0u}, {0x00020100u, 125u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_4[] = {
    {0u, 0u, {.text_ref = 0x800A4038u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_4},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4u, 0u, {0}, {0u, 0u}, {0x00010190u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_5},
    {0u, 0u, {.text_ref = 0x800A40FCu}, {0u, 0u}, {32u, 150u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A4178u}, {0u, 0u}, {32u, 162u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A41FCu}, {0u, 0u}, {32u, 174u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A426Cu}, {0u, 0u}, {32u, 186u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A40CCu}, {0u, 0u}, {204u, 0x0002001Bu}, {204u, 0x0002012Cu}, {204u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 272u, {.text_ref = 0x800A3CF0u}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 145u, {.sprite = "Arrow"}, {0u, 0u}, {0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {1u, 8u, {.sprite = "Arrow"}, {0u, 0u}, {0x000101FFu, 0x00020078u}, {0x00020240u, 0x00020078u}, {0x00020240u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {2u, 32u, {.preview = &menu_preview}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_5[] = {
    {0u, 0u, {.text_ref = 0x800A473Cu}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {1u, 160u, {.sprite = "Arrow"}, {0u, 0u}, {304u, 0x00020078u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, NULL},
    {1u, 33u, {.sprite = "Arrow"}, {0u, 0u}, {0x000100CFu, 0x00020078u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, NULL},
    {1u, 32u, {.sprite = "ArrowU"}, {0u, 0u}, {0x000200FFu, 0x00010058u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, NULL},
    {1u, 34u, {.sprite = "ArrowU"}, {0u, 0u}, {0x000200FFu, 152u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_6[] = {
    {0u, 0u, {.text_ref = 0x800A4998u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 4u, {.text_ref = 0x800A4A2Cu}, {0u, 0u}, {0x000100E8u, 89u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 0u, {.sprite = "led1"}, {0u, 0u}, {264u, 91u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[5], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {269u, 95u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, menu_children_6},
    {0u, 4u, {.text_ref = 0x800A4AB0u}, {0u, 0u}, {0x000100E8u, 113u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 0u, {.sprite = "led1"}, {0u, 0u}, {264u, 115u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {269u, 119u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, menu_children_7},
    {0u, 4u, {.text_ref = 0x800A4B34u}, {0u, 0u}, {0x000100E8u, 137u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_7[] = {
    {0u, 0u, {.text_ref = 0x800A50C4u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A5150u}, {0u, 0u}, {220u, 0x0002001Bu}, {232u, 0x0002012Cu}, {232u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 272u, {.text_ref = 0x800A3CF0u}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 145u, {.sprite = "Arrow"}, {0u, 0u}, {0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {1u, 8u, {.sprite = "Arrow"}, {0u, 0u}, {0x000101FFu, 0x00020078u}, {0x00020240u, 0x00020078u}, {0x00020240u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000200FFu, 0x00020078u}, {0x000100FFu, 512u}, {0x000100FFu, 512u}, {&menu_curves[8], &menu_curves[7]}, menu_children_8},
    {4u, 0u, {0}, {0u, 0u}, {0x000202FFu, 0x00020078u}, {0x000100FFu, 512u}, {0x000100FFu, 512u}, {&menu_curves[8], &menu_curves[7]}, menu_children_9},
};

static const MENU_OBJECT_DESC menu_screen_8[] = {
    {0u, 0u, {.text_ref = 0x800A5440u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 36u, {.text_ref = 0x800A54D4u}, {0u, 0u}, {0x000100E8u, 77u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A5558u}, {0u, 0u}, {0x000100E8u, 101u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A55E8u}, {0u, 0u}, {0x000100E8u, 125u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A5674u}, {0u, 0u}, {0x000100E8u, 149u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 32u, {.text_ref = 0x800A5764u}, {0u, 0u}, {264u, 77u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 32u, {.text_ref = 0x800A5734u}, {0u, 0u}, {264u, 101u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 32u, {.text_ref = 0x800A57B4u}, {0u, 0u}, {264u, 125u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_9[] = {
    {0u, 0u, {.text_ref = 0x800A5A0Cu}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {1u, 19u, {.sprite = "TMPLOGO"}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0u, 0u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {3u, 19u, {.gradient = {64, 64, 0u, 0u, {{0, 0, 16}, {0, 0, 16}, {0, 0, 16}, {0, 0, 16}}}}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0u, 0u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {0u, 16u, {.text_ref = 0x800A5EECu}, {0u, 0u}, {64u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 16u, {.text_ref = 0x800A5E14u}, {0u, 0u}, {64u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 292u, {.text_ref = 0x800A5A94u}, {0u, 0u}, {0x000201B0u, 65u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A5AF4u}, {0u, 0u}, {0x000201B0u, 89u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A5BC8u}, {0u, 0u}, {0x000201B0u, 113u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A5C34u}, {0u, 0u}, {0x000201B0u, 137u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 36u, {.text_ref = 0x800A5C8Cu}, {0u, 0u}, {0x000201B0u, 161u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 17u, {.sprite = "Arrow"}, {0u, 0u}, {0x000200B0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {1u, 16u, {.sprite = "Arrow"}, {0u, 0u}, {0x00020150u, 0x00020078u}, {0x00020240u, 0x00020078u}, {0x00020240u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {2u, 32u, {.preview = &menu_preview}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {5u, 32u, {.image = {0, 32, 96}}, {0u, 0u}, {24u, 80u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {6u, 32u, {.strip = {40, 40}}, {0u, 0u}, {64u, 128u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {3u, 4256u, {.gradient = {32, 32, 0u, 0u, {{0, 0, 255}, {0, 0, 255}, {0, 0, 255}, {0, 0, 255}}}}, {0u, 0u}, {72u, 72u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {1u, 32u, {.sprite = "paint"}, {0u, 0u}, {16u, 0x00020078u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {3u, 0u, {.gradient = {84, 4, 0u, 0u, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0u, 0u}, {24u, 177u}, {0u, 0u}, {0u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {3u, 32u, {.gradient = {6, 115, 0u, 0u, {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}, {0, 0, 0}}}}, {0u, 0u}, {108u, 66u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_10[] = {
    {0u, 0u, {.text_ref = 0x800A6404u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_11[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A6558u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 132u, {.text_ref = 0x800A65F4u}, {0u, 0u}, {0x00020100u, 101u}, {1000u, 0u}, {1000u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A667Cu}, {0u, 0u}, {0x00020100u, 125u}, {1000u, 0u}, {1000u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_12[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A68B8u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 132u, {.text_ref = 0x800A69A4u}, {0u, 0u}, {0x00020100u, 65u}, {1000u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A6A40u}, {0u, 0u}, {0x00020100u, 89u}, {1000u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A6AE8u}, {0u, 0u}, {0x00020100u, 113u}, {1000u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A6B6Cu}, {0u, 0u}, {0x00020100u, 137u}, {1000u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A6914u}, {0u, 0u}, {0x00020100u, 161u}, {1000u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_13[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_14[] = {
    {0u, 0u, {.text_ref = 0x800A7254u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 4u, {.text_ref = 0x800A72B4u}, {0u, 0u}, {0x00020100u, 101u}, {0u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A7314u}, {0u, 0u}, {0x00020100u, 125u}, {0u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_15[] = {
    {0u, 0u, {.text_ref = 0x800A7470u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 132u, {.text_ref = 0x800A7538u}, {0u, 0u}, {0x00020100u, 53u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A75C8u}, {0u, 0u}, {0x00020100u, 77u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A7670u}, {0u, 0u}, {0x00020100u, 101u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A77E0u}, {0u, 0u}, {0x00020100u, 125u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A7744u}, {0u, 0u}, {0x00020100u, 149u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A76E0u}, {0u, 0u}, {0x00020100u, 173u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_16[] = {
    {0u, 0u, {.text_ref = 0x800A7A64u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A40CCu}, {0u, 0u}, {320u, 0x0002001Bu}, {204u, 0x0002012Cu}, {204u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 0u, {.text_ref = 0x800A40FCu}, {0u, 0u}, {32u, 150u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A4178u}, {0u, 0u}, {32u, 162u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A41FCu}, {0u, 0u}, {32u, 174u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A426Cu}, {0u, 0u}, {32u, 186u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {1u, 145u, {.sprite = "Arrow"}, {0u, 0u}, {0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {0x0002FFC0u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {1u, 8u, {.sprite = "Arrow"}, {0u, 0u}, {0x000101FFu, 0x00020078u}, {0x00020240u, 0x00020078u}, {0x00020240u, 0x00020078u}, {&menu_curves[2], &menu_curves[2]}, NULL},
    {2u, 32u, {.preview = &menu_preview}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 272u, {.text_ref = 0x800A3CF0u}, {0u, 0u}, {0x00020100u, 0x00020078u}, {0u, 0u}, {0x000100FFu, 512u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_17[] = {
    {0u, 0u, {.text_ref = 0x800A837Cu}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200CEu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200DCu}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 4u, {.text_ref = 0x800A85A0u}, {0u, 0u}, {61u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A85E4u}, {0u, 0u}, {101u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8628u}, {0u, 0u}, {141u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A866Cu}, {0u, 0u}, {181u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A86B0u}, {0u, 0u}, {221u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A86F4u}, {0u, 0u}, {261u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8738u}, {0u, 0u}, {301u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A877Cu}, {0u, 0u}, {341u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A87C0u}, {0u, 0u}, {381u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8804u}, {0u, 0u}, {421u, 60u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8848u}, {0u, 0u}, {61u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A888Cu}, {0u, 0u}, {101u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A88D0u}, {0u, 0u}, {141u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8914u}, {0u, 0u}, {181u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8958u}, {0u, 0u}, {221u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A899Cu}, {0u, 0u}, {261u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A89E0u}, {0u, 0u}, {301u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8A24u}, {0u, 0u}, {341u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8A68u}, {0u, 0u}, {381u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8AACu}, {0u, 0u}, {421u, 100u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8AF0u}, {0u, 0u}, {61u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8B34u}, {0u, 0u}, {101u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8B78u}, {0u, 0u}, {141u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8BBCu}, {0u, 0u}, {181u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8C00u}, {0u, 0u}, {221u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8C44u}, {0u, 0u}, {261u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8C88u}, {0u, 0u}, {301u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8CCCu}, {0u, 0u}, {341u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8D10u}, {0u, 0u}, {381u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A8D54u}, {0u, 0u}, {421u, 140u}, {0x0000FC18u, 0x0000FC18u}, {0x0000FC18u, 0x0000FC18u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x00020088u, 0x000200B4u}, {1024u, 0u}, {1024u, 0u}, {&menu_curves[7], &menu_curves[7]}, menu_children_10},
    {4u, 0u, {0}, {0u, 0u}, {120u, 170u}, {1024u, 0u}, {1024u, 0u}, {&menu_curves[7], &menu_curves[7]}, menu_children_11},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_18[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_3},
    {0u, 0u, {.text_ref = 0x800A98A0u}, {0u, 0u}, {88u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {0u, 0u, {.text_ref = 0x800A9804u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_screen_19[] = {
    {0u, 256u, {.text_ref = 0x800A9520u}, {0u, 0u}, {40u, 0x0002001Bu}, {40u, 0x0002012Cu}, {40u, 0x0002012Cu}, {&menu_curves[3], &menu_curves[3]}, NULL},
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
    {0u, 132u, {.text_ref = 0x800A958Cu}, {0u, 0u}, {0x00020100u, 89u}, {0x0000FC18u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A95ECu}, {0u, 0u}, {0x00020100u, 113u}, {0x0000FC18u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
    {0u, 4u, {.text_ref = 0x800A9644u}, {0u, 0u}, {0x00020100u, 137u}, {0x0000FC18u, 0u}, {0x0000FC18u, 0u}, {&menu_curves[7], &menu_curves[7]}, NULL},
};

static const MENU_OBJECT_DESC menu_screen_20[] = {
    {4u, 0u, {0}, {0u, 0u}, {0x000101E8u, 0x000200D5u}, {0x000101A4u, 0x0002FED4u}, {0x000101A4u, 0x0002FED4u}, {&menu_curves[3], &menu_curves[3]}, menu_children_0},
    {4u, 0u, {0}, {0u, 0u}, {0x000101FFu, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {0x00010400u, 0x0002001Bu}, {&menu_curves[4], &menu_curves[4]}, menu_children_1},
    {4u, 0u, {0}, {0u, 0u}, {0u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {0x0000FC00u, 0x000200D5u}, {&menu_curves[4], &menu_curves[4]}, menu_children_2},
};

static const MENU_OBJECT_DESC menu_cursor_parts[] = {
    {1u, 96u, {.sprite = "buttonend"}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1u, 96u, {.sprite = "button"}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1u, 96u, {.sprite = "button"}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {1u, 96u, {.sprite = "buttonend"}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {&menu_curves[0], &menu_curves[1]}, NULL},
    {3u, 112u, {.gradient = {90, 30, 0u, 0u, {{0, 0, 32}, {0, 0, 32}, {0, 0, 16}, {0, 0, 0}}}}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {0u, 0u}, {&menu_curves[0], &menu_curves[1]}, NULL},
};

static const MENU_SCREEN menu_screens[] = {
    {main_menu_init, pres_80093D1C, menu_screen_0, 12u},
    {pres_80094144, pres_8009414C, menu_screen_1, 7u},
    {pres_80094238, pres_80094240, menu_screen_2, 11u},
    {pres_80094BF4, pres_80094E4C, menu_screen_3, 12u},
    {vehicle_menu_init, vehicle_menu_input, menu_screen_4, 15u},
    {pres_800964DC, pres_80096608, menu_screen_5, 8u},
    {sound_menu_init, sound_menu_input, menu_screen_6, 11u},
    {pres_80096E38, pres_80096ECC, menu_screen_7, 11u},
    {pres_8009748C, pres_80097494, menu_screen_8, 11u},
    {paint_menu_init, paint_menu_input, menu_screen_9, 22u},
    {pres_800983F4, pres_800983FC, menu_screen_10, 3u},
    {pres_80098404, pres_8009847C, menu_screen_11, 7u},
    {pres_800985A8, pres_800986F4, menu_screen_12, 10u},
    {unlock_notice_menu_init, pres_80098814, menu_screen_13, 2u},
    {pres_800991DC, pres_800991E4, menu_screen_14, 5u},
    {pres_80099268, pres_80099508, menu_screen_15, 11u},
    {split_vehicle_menu_init, split_vehicle_menu_input, menu_screen_16, 14u},
    {player_name_menu_init, player_name_menu_input, menu_screen_17, 37u},
    {pres_8009B270, pres_8009B278, menu_screen_18, 5u},
    {controls_menu_init, pres_8009B094, menu_screen_19, 7u},
    {pres_8009B2A8, pres_8009B2C8, menu_screen_20, 3u},
};

extern void menu_font_set_color(uint32 style);
extern void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);
extern void menu_wave_draw(sint32 x, sint32 y);
extern void paint_draw_sliders(void);

void menu_object_packets_init(void)
{
    FUNCTION_MARKER(0x8009B3E0u, "PRES.BIN");
    uint32 index;
    const TEXTURE_RECORD *texture;
    if (!gpu_register_packet_range(&menu_object_packets, sizeof(menu_object_packets)))
        abort();
    for (index = 0u; index < 256u; ++index)
    {
        POLY_FT4 *packet = menu_object_packets.sprite + index;
        setPolyFT4(packet);
        setSemiTrans(packet, 0);
        setShadeTex(packet, 0);
    }
    texture = texture_lookup("shadow");
    for (index = 0u; index < 256u; ++index)
    {
        POLY_GT4 *packet = menu_object_packets.gradient + index;
        setPolyGT4(packet);
        setShadeTex(packet, 0);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
        setUV4(packet,
            texture->u, texture->v,
            (uint8)((uint32)texture->w + texture->u + 255u), texture->v,
            texture->u, (uint8)((uint32)texture->h + texture->v + 255u),
            (uint8)((uint32)texture->w + texture->u + 255u),
            (uint8)((uint32)texture->h + texture->v + 255u));
    }
}

void menu_open(uint32 mode)
{
    FUNCTION_MARKER(0x8009EF04u, "PRES.BIN");
    uint32 value = P32(0x80065334u);
    const MENU_SCREEN *screen = &menu_screens[mode];
    const MENU_OBJECT_DESC *object;
    const MENU_CURVE *curve;
    uint32 index, count, candidate, left, right;
    MENU_OBJECT_DESC *copy;
    char number[12];
    menu_flow.anim_phase = 0u;
    menu_objects.count = 0u;
    menu_option_count = 0u;
    menu_objects.cursor_visible = 1u;
    menu_flow.action = 0u;
    snprintf(number, sizeof(number), "%d", (sint32)value);
    memcpy(psx_addr(0x800ABB88u, strlen(number) + 1u), number, strlen(number) + 1u);
    P32(0x800A2900u) = 0x800ABB88u;
    for (index = 0u; (sint32)index < (sint32)screen->count; ++index)
    {
        menu_nav.object_ref[index] = 0u;
    }
    menu_nav.count = 0u;
    for (index = 0u; index < screen->count; ++index)
    {
        object = screen->objects + index;
        /* Omit LOAD/SAVE and SCREEN CONFIGURATION from navigation and rendering */
        if (mode == 2u && (index == 5u || index == 7u))
            continue;
        menu_object_create(object);
        if (mode == 2u && (object->flags & 4u))
        {
            /* Close the removed rows while keeping the four options centered */
            value = index == 6u ? 0u : 24u;
            copy = menu_objects.node[menu_objects.count - 1u].desc;
            copy->pos[1] = (copy->pos[1] & 0xFFFF0000u) | (uint16)((uint16)copy->pos[1] - value);
            copy->start[1] = (copy->start[1] & 0xFFFF0000u) | (uint16)((uint16)copy->start[1] - value);
            copy->end[1] = (copy->end[1] & 0xFFFF0000u) | (uint16)((uint16)copy->end[1] - value);
        }
    }
    count = menu_option_count;
    for (index = 0u; (sint32)index < (sint32)count; ++index)
    {
        MENU_OPTION *option = menu_options + index;
        uint32 language = game_selection.language;
        value = *option->value;
        if (value >= option->choice_count)
        {
            xport_message_error("Demolition Racer: menu", "Invalid option choice");
            abort();
        }
        option->text_slots[language] = option->choices[value];
    }
    screen->init();
    value = menu_flow.scr;
    if (value != 17u)
    {
        value = menu_last_sel[value];
        if (mode == 2u && value >= menu_nav.count)
            value = 0u;
        menu_nav.sel = value;
        menu_nav.prev = value;
    }
    count = menu_objects.count;
    for (index = 0u; (sint32)index < (sint32)count; ++index)
    {
        if (menu_objects.node[index].parent)
            continue;
        copy = menu_objects.node[index].desc;
        if (copy->pos[0] & 0xFF000000u)
            continue;
        if (copy->pos[1] & 0xFF000000u)
            continue;
        curve = copy->curve[0];
        value = curve->rate[0];
        if (!value)
        {
            draft_agent1_missing_diagnostic("%s", "PRES division BREAK 7 at 8009F128\n");
            abort();
        }
        left = (uint32)(1048576 / (sint32)value);
        value = curve->rate[1];
        if (!value)
        {
            draft_agent1_missing_diagnostic("%s", "PRES division BREAK 7 at 8009F15C\n");
            abort();
        }
        right = (uint32)(1048576 / (sint32)value);
        if ((sint32)left < (sint32)right)
            left = right;
        candidate = ((copy->delay[0] + 2u) << 8) + left;
        if ((sint32)menu_flow.transition_ticks < (sint32)candidate)
            menu_flow.transition_ticks = candidate;
    }
    menu_cursor_create();
}

void menu_cursor_create(void)
{
    FUNCTION_MARKER(0x8009C23Cu, "PRES.BIN");
    uint32 base, index;
    if (!menu_nav.count)
        return;
    menu_nav.cursor_first = menu_objects.count;
    for (index = 0u; index < 5u; ++index)
    {
        menu_object_create(menu_cursor_parts + index);
    }
    base = menu_nav.cursor_first;
    for (index = 0u; index < 5u; ++index)
    {
        menu_objects.node[base + index].phase[1] = 4096u;
    }
    menu_cursor_update();
}

void menu_object_apply_flags(sint32 flags, MENU_OBJECT *entry)
{
    FUNCTION_MARKER(0x800A0240u, "PRES.BIN");
    uint32 bits = (uint32)flags, count;
    if (!(bits << 16))
        return;
    if (bits & 4u)
    {
        count = menu_nav.count;
        menu_nav.object_ref[count] = menu_objects.count;
        menu_nav.count = count + 1u;
    }
    if ((bits & 8u) && !(entry->blink & 0x7FFFu))
        entry->blink = 24u;
    if (bits & 16u)
        entry->blink = 0x8000u;
    if ((bits & 32u) && !menu_flow.anim_phase)
    {
        entry->phase[0] = 4096u;
        entry->phase[1] = 4096u;
    }
    if ((bits & 64u) && menu_flow.anim_phase == 1u)
    {
        entry->phase[0] = 4096u;
        entry->phase[1] = 4096u;
    }
    if (bits & 128u)
        menu_nav.grp[0] = menu_objects.count - 1u;
    if (bits & 256u)
        menu_nav.grp[1] = menu_objects.count - 1u;
    if (bits & 512u)
        entry->blink = 0u;
    if (bits & 4096u)
    {
        setSemiTrans(entry->packet.gradient, 0);
        setSemiTrans(entry->packet.gradient + 1, 0);
    }
}

void menu_object_create(const MENU_OBJECT_DESC *object)
{
    FUNCTION_MARKER(0x8009C35Cu, "PRES.BIN");
    MENU_OBJECT *entry = menu_objects.node + menu_objects.count;
    uint32 type, data, choices_ref, count, index;
    const TEXTURE_RECORD *tex;
    uint32 u0, u1, u2, u3, v0, v1, v2, v3, flags;
    memset(entry, 0, sizeof(*entry));
    type = (uint32)(sint32)(sint16)object->type;
    if (type < 8u && type != 4u)
    {
        entry->desc = menu_objects.desc + menu_objects.count;
        *entry->desc = *object;
    }
    switch (type)
    {
        case 0u:
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            entry->delay = object->delay[0];
            data = object->content.text_ref;
            index = P32(data) & 0x7Fu;
            if (index >= 3u)
                abort();
            entry->size[1] = (uint32)menu_fonts.row[index].cell_h + (uint32)(sint32)menu_fonts.row[index].baseline;
            data = object->content.text_ref;
            flags = game_selection.language << 2;
            entry->size[0] = menu_text_half_width(P32(data) & 0x7Fu, (const char *)psx_addr(P32(data + flags + 8u), 1u)) << 1;
            data = object->content.text_ref;
            choices_ref = P32(data + 28u);
            if (choices_ref)
            {
                MENU_OPTION *option;
                if (menu_option_count >= sizeof(menu_options) / sizeof(menu_options[0]))
                {
                    xport_message_error("Demolition Racer: menu", "Too many option controls");
                    abort();
                }
                option = menu_options + menu_option_count;
                /* Decode encoded resource references into native preference bindings */
                switch (P32(data + 44u))
                {
                    case 0x8005975Cu:
                        option->value = &game_settings.powerups_enabled;
                        break;
                    case 0x80059760u:
                        option->value = &game_settings.chase_laps;
                        break;
                    case 0x8005976Cu:
                        option->value = &game_settings.split_vertical;
                        break;
                    default:
                        xport_message_error("Demolition Racer: menu", "Unknown option binding");
                        abort();
                }
                option->control_id = P32(data + 40u);
                option->minimum = P32(data + 32u);
                option->maximum = P32(data + 36u);
                if (option->maximum > 5u)
                {
                    xport_message_error("Demolition Racer: menu", "Unsupported option choice table");
                    abort();
                }
                option->choice_count = option->maximum + 1u;
                option->choices = psx_addr(choices_ref, option->choice_count * 4u);
                option->text_slots = psx_addr(data + 8u, 20u);
                index = *option->value;
                if (index >= option->choice_count)
                {
                    xport_message_error("Demolition Racer: menu", "Invalid option choice");
                    abort();
                }
                flags = game_selection.language;
                option->text_slots[flags] = option->choices[index];
                ++menu_option_count;
            }
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            menu_objects.count = menu_objects.count + 1u;
            break;
        case 1u:
            tex = texture_lookup(object->content.sprite);
            entry->tex = tex;
            data = object->delay[0];
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            entry->color[0] = 128u;
            entry->color[1] = 128u;
            entry->color[2] = 128u;
            entry->delay = data;
            count = tex->w;
            entry->size[0] = count;
            if (!count)
                entry->size[0] = 256u;
            entry->size[1] = tex->h;
            entry->packet.sprite = menu_object_packets.sprite + menu_objects.count * 2u;
            u0 = tex->u;
            u1 = u0 + tex->w - 1u;
            u2 = u0;
            u3 = u1;
            v0 = tex->v;
            v1 = v0;
            v2 = v0 + tex->h - 1u;
            v3 = v2;
            flags = entry->desc->flags;
            if (flags & 1u)
            {
                uint32 temporary = u0;
                u0 = u1;
                u1 = temporary;
                u2 = u0;
                u3 = u1;
            }
            if (flags & 2u)
            {
                uint32 temporary = v0;
                v0 = v2;
                v2 = temporary;
                v1 = v0;
                v3 = v2;
            }
            for (index = 0u; index < 2u; ++index)
            {
                POLY_FT4 *packet = entry->packet.sprite + index;
                packet->p[1].attr = tex->tpage;
                packet->p[0].attr = tex->clut;
                setUV4(packet, u0, v0, u1, v1, u2, v2, u3, v3);
            }
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            menu_objects.count = menu_objects.count + 1u;
            break;
        case 2u:
            count = menu_objects.count;
            data = object->delay[0];
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            entry->size[0] = 256u;
            entry->size[1] = 256u;
            entry->angle[2] = 0u;
            entry->angle[1] = 0u;
            entry->angle[0] = 0u;
            entry->delay = data;
            data = (uint32)(sint32)object->content.preview->depth;
            menu_objects.count = count + 1u;
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            entry->pos[2] = data;
            break;
        case 3u:
            tex = texture_lookup("Shadow");
            entry->tex = tex;
            data = object->delay[0];
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            entry->delay = data;
            entry->size[0] = object->content.gradient.width;
            count = menu_objects.count;
            entry->packet.gradient = menu_object_packets.gradient + count * 2u;
            entry->size[1] = object->content.gradient.height;
            setSemiTrans(entry->packet.gradient, 1);
            setSemiTrans(menu_object_packets.gradient + menu_objects.count * 2u + 1u, 1);
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            menu_objects.count = menu_objects.count + 1u;
            break;
        case 4u:
        {
            const MENU_CHILD *part = object->children;
            for (; part->type != 8u; ++part)
            {
                MENU_OBJECT_DESC child = *object;
                child.type = part->type;
                child.flags = part->flags;
                child.content = part->content;
                child.children = NULL;
                if (part != object->children)
                {
                    child.pos[0] = part->pos[0];
                    child.pos[1] = part->pos[1];
                }
                menu_object_create(&child);
                if (part != object->children)
                    menu_objects.node[menu_objects.count - 1u].parent = entry;
            }
            break;
        }
        case 5u:
        case 6u:
            count = menu_objects.count;
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            entry->delay = object->delay[0];
            if (type == 5u)
            {
                entry->size[0] = (uint32)(sint32)object->content.image.width;
                data = (uint32)(sint32)object->content.image.height;
            }
            else
            {
                entry->size[0] = object->content.strip[0];
                data = object->content.strip[1];
            }
            menu_objects.count = count + 1u;
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            entry->size[1] = data;
            break;
        case 7u:
            count = menu_objects.count;
            data = object->delay[0];
            entry->phase[0] = 0u;
            entry->phase[1] = 0u;
            menu_objects.count = count + 1u;
            entry->pos[1] = 0x4000u;
            entry->pos[0] = 0x4000u;
            entry->delay = data;
            break;
        default:
            break;
    }
    /* Original A0240 applies the signed descriptor flags to the emitted entry */
    menu_object_apply_flags((sint32)(sint16)object->flags, entry);
}

static uint32 pres_signed_half(uint32 value)
{
    return (uint32)((sint32)(value + (value >> 31)) >> 1);
}

static uint32 pres_interpolate(uint32 current, uint32 previous, uint32 factor)
{
    uint32 product = factor * (previous - current);
    if ((sint32)product < 0)
        product += 4095u;
    return previous - (uint32)((sint32)product >> 12);
}

static uint32 pres_menu_buttons(void)
{
    return pad_inputs[menu_fonts.context.active_pad].pressed;
}

static MENU_OBJECT_DESC *pres_cursor_object(uint32 base, uint32 index)
{
    return menu_objects.node[base + index].desc;
}

void menu_cursor_update(void)
{
    FUNCTION_MARKER(0x8009B5F8u, "PRES.BIN");
    uint32 base = menu_nav.cursor_first, index, old;
    MENU_OBJECT_DESC *object;
    MENU_OBJECT *current, *previous;
    uint32 current_x, previous_x, current_flags, previous_flags, half, factor;
    uint32 left_current, left_previous, right_current, right_previous, position;
    if (menu_objects.node[base].phase[0] == 4096u && menu_objects.node[base].phase[1] == 4096u && !menu_flow.transition_ticks && P32(0x80064BECu) && P32(0x800A5A04u) == 2u && pres_menu_buttons())
    {
        old = menu_nav.sel;
        menu_nav.prev = old;
        if (menu_flow.scr != 17u)
        {
            if (pres_menu_buttons() & 0x40u)
            {
                if (old == menu_nav.count - 1u)
                    menu_nav.sel = 0u;
                else
                    menu_nav.sel = old + 1u;
                sub_8001D01C(0u);
            }
            if (pres_menu_buttons() & 0x10u)
            {
                position = menu_nav.sel;
                if (!position)
                    position = menu_nav.count;
                menu_nav.sel = position - 1u;
                sub_8001D01C(0u);
            }
        }
        else
        {
            if (pres_menu_buttons() & 0x40u)
            {
                menu_nav.sel = old + 10u;
                sub_8001D01C(0u);
            }
            if (pres_menu_buttons() & 0x10u)
            {
                menu_nav.sel = menu_nav.sel - 10u;
                sub_8001D01C(0u);
            }
            if (pres_menu_buttons() & 0x80u)
            {
                position = menu_nav.sel - 1u;
                menu_nav.sel = position;
                if (position == 0xFFFFFFFFu || position == 9u || position == 19u)
                    menu_nav.sel = 29u;
                sub_8001D01C(0u);
            }
            if (pres_menu_buttons() & 0x20u)
            {
                position = menu_nav.sel + 1u;
                menu_nav.sel = position;
                if (position == 10u)
                    menu_nav.sel = 0u;
                else if (position == 20u)
                    menu_nav.sel = 10u;
                else if (position == 30u)
                    menu_nav.sel = 20u;
                sub_8001D01C(0u);
            }
            position = menu_nav.sel;
            if ((sint32)position < 0)
                position += 30u;
            else
                position %= 30u;
            menu_nav.sel = position;
        }
        if (menu_nav.prev != menu_nav.sel)
        {
            base = menu_nav.cursor_first;
            for (index = 0u; index < 5u; ++index)
            {
                object = pres_cursor_object(base, index);
                menu_objects.node[(base + index)].phase[1] = 0u;
                object->start[1] = object->pos[1];
            }
        }
    }
    current = (menu_nav.object_ref[menu_nav.sel] ? menu_objects.node + menu_nav.object_ref[menu_nav.sel] - 1u : NULL);
    previous = (menu_nav.object_ref[menu_nav.prev] ? menu_objects.node + menu_nav.object_ref[menu_nav.prev] - 1u : NULL);
    if (menu_flow.scr == 17u)
    {
        current->size[0] = 15u;
        previous->size[0] = 15u;
    }
    current_x = current->desc->pos[0];
    previous_x = previous->desc->pos[0];
    half = pres_signed_half(current->size[0]);
    left_current = (current_x & 0xFFFFu) - half - 16u;
    left_previous = (previous_x & 0xFFFFu) - pres_signed_half(previous->size[0]) - 16u;
    current_flags = current_x & 0xFFFF0000u;
    previous_flags = previous_x & 0xFFFF0000u;
    if (current_flags & 0x10000u)
        left_current -= half;
    else if (!current_flags)
        left_current += half;
    if (previous_flags == 0x10000u)
        left_previous -= pres_signed_half(previous->size[0]);
    else if (!previous_flags)
        left_previous += pres_signed_half(previous->size[0]);
    base = menu_nav.cursor_first;
    factor = menu_objects.node[base].phase[1];
    position = pres_interpolate(left_current, left_previous, factor);
    object = pres_cursor_object(base, 0u);
    object->pos[0] = position | 0x10000u;
    object = pres_cursor_object(base, 0u);
    object->pos[1] = ((uint32)(uint16)current->desc->pos[1] - pres_signed_half(current->size[1]) + 17u) | 0x20000u;
    position = (uint16)pres_cursor_object(base, 0u)->pos[0];
    pres_cursor_object(base, 2u)->pos[0] = position;
    position = pres_cursor_object(base, 0u)->pos[1];
    pres_cursor_object(base, 2u)->pos[1] = position;
    if (menu_flow.scr != 17u)
        position = (uint32)(uint16)current->desc->pos[0] - pres_cursor_object(base, 2u)->pos[0] + 1u;
    else
        position = 24u;
    menu_objects.node[(base + 2u)].size[0] = position;

    half = pres_signed_half(current->size[0]);
    right_current = (uint32)(uint16)current->desc->pos[0] + half + 12u;
    right_previous = (uint32)(uint16)previous->desc->pos[0] + pres_signed_half(previous->size[0]) + 12u;
    if (current_flags & 0x10000u)
        right_current -= half;
    else if (!current_flags)
        right_current += half;
    if (previous_flags == 0x10000u)
        right_previous -= pres_signed_half(previous->size[0]);
    else if (!previous_flags)
        right_previous += pres_signed_half(previous->size[0]);
    base = menu_nav.cursor_first;
    factor = menu_objects.node[base].phase[1];
    pres_cursor_object(base, 3u)->pos[0] = pres_interpolate(right_current, right_previous, factor);
    position = pres_cursor_object(base, 0u)->pos[1];
    pres_cursor_object(base, 3u)->pos[1] = position;
    position = (uint16)current->desc->pos[0];
    if (menu_flow.scr != 17u)
    {
        pres_cursor_object(base, 1u)->pos[0] = position;
        position = pres_cursor_object(base, 3u)->pos[0] - pres_cursor_object(base, 1u)->pos[0] + 1u;
    }
    else
    {
        pres_cursor_object(base, 1u)->pos[0] = pres_cursor_object(base, 2u)->pos[0] + 23u;
        position = 20u;
    }
    menu_objects.node[(base + 1u)].size[0] = position;
    base = menu_nav.cursor_first;
    position = pres_cursor_object(base, 0u)->pos[1];
    pres_cursor_object(base, 1u)->pos[1] = position;
    position = (uint16)pres_cursor_object(base, 0u)->pos[0];
    pres_cursor_object(base, 4u)->pos[0] = position;
    position = (uint32)(uint16)pres_cursor_object(base, 0u)->pos[1] - 12u;
    pres_cursor_object(base, 4u)->pos[1] = position;
    position = pres_cursor_object(base, 4u)->pos[0] - 12u;
    position = (uint32)(uint16)pres_cursor_object(base, 3u)->pos[0] - position;
    menu_objects.node[(base + 4u)].size[0] = position;
    for (index = 0u; index < 5u; ++index)
    {
        object = pres_cursor_object(base, index);
        object->end[0] = object->pos[0];
        object = pres_cursor_object(base, index);
        object->end[1] = object->pos[1];
    }
}

static uint32 pres_scale_reciprocal(uint32 value, uint32 pc)
{
    if (!value)
    {
        draft_agent1_missing_diagnostic("PRES division BREAK 7 at %08X\n", pc);
        abort();
    }
    return (uint32)(1048576 / (sint32)value);
}

void menu_begin_exit(void)
{
    FUNCTION_MARKER(0x8009CD44u, "PRES.BIN");
    uint32 count = menu_objects.count, index, left, right, candidate;
    const MENU_CURVE *curve;
    MENU_OBJECT *entry;
    MENU_OBJECT_DESC *object;
    menu_flow.transition_ticks = 0u;
    for (index = 0u; (sint32)index < (sint32)count; ++index)
    {
        entry = menu_objects.node + index;
        entry->phase[0] = 0u;
        entry->phase[1] = 0u;
        entry->delay = entry->desc->delay[1];
        object = entry->desc;
        if (object->pos[0] & 0xFF000000u)
            continue;
        if (object->pos[1] & 0xFF000000u)
            continue;
        curve = object->curve[1];
        left = pres_scale_reciprocal(curve->rate[0], 0x8009CDF4u);
        right = pres_scale_reciprocal(curve->rate[1], 0x8009CE28u);
        if ((sint32)left < (sint32)right)
            left = right;
        candidate = ((object->delay[1] + 2u) << 8) + left;
        if ((sint32)menu_flow.transition_ticks < (sint32)candidate)
            menu_flow.transition_ticks = candidate;
    }
}

static void menu_options_cycle(uint32 selected)
{
    FUNCTION_MARKER(0x8009C120u, "PRES.BIN");
    uint32 buttons = pres_menu_buttons();
    uint32 direction = (buttons & 0x20u) ? 1u : ((buttons & 0x80u) ? 0xFFFFFFFFu : 0u);
    uint32 index, value, language;
    for (index = 0u; (sint32)index < (sint32)menu_option_count; ++index)
    {
        MENU_OPTION *option = menu_options + index;
        if (option->control_id != selected)
            continue;
        value = *option->value;
        if (direction == 0xFFFFFFFFu && (sint32)option->minimum >= (sint32)value)
            continue;
        if (direction == 1u && (sint32)value >= (sint32)option->maximum)
            continue;
        *option->value = value + direction;
        value = *option->value;
        if (value >= option->choice_count)
        {
            xport_message_error("Demolition Racer: menu", "Invalid option choice");
            abort();
        }
        language = game_selection.language;
        option->text_slots[language] = option->choices[value];
    }
}

void menu_update(uint32 menu)
{
    FUNCTION_MARKER(0x800A0080u, "PRES.BIN");
    uint32 object = 0u;
    MENU_OBJECT_DESC *selected;
    if (menu_flow.next_scr != 0xFFFFFFFFu || menu_flow.action == 7u)
    {
        if (!menu_flow.anim_phase && !menu_flow.transition_ticks)
        {
            uint32 index, selection;
            menu_begin_exit();
            index = menu_flow.scr;
            selection = menu_nav.sel;
            menu_flow.anim_phase = 1u;
            menu_last_sel[index] = (uint8)selection;
        }
        else if (menu_flow.anim_phase == 1u && !menu_flow.transition_ticks)
            menu_advance();
    }
    else if (!menu_flow.transition_ticks)
    {
        if ((sint32)menu_option_count > 0)
        {
            selected = menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1u].desc;
            menu_options_cycle(selected->content.text_ref);
        }
        if (menu_nav.count)
        {
            selected = menu_objects.node[menu_nav.object_ref[menu_nav.sel] - 1u].desc;
            object = selected->content.text_ref;
        }
        menu_screens[menu].input(object);
    }
    menu_animate_objects();
}

static uint32 pres_truncate_fixed(uint32 value)
{
    if ((sint32)value < 0)
        value += 4095u;
    return (uint32)((sint32)value >> 12);
}

static void pres_color_pulse(MENU_OBJECT *entry, sint32 both_channels)
{
    uint32 timer = (uint32)entry->pulse_ticks - 1u;
    uint32 level, amplitude;
    entry->pulse_ticks = (uint16)timer;
    if ((sint16)timer != -1)
        return;
    level = (uint32)(sint32)(sint16)entry->pulse;
    entry->pulse_ticks = 0u;
    if ((sint32)level > 0)
    {
        entry->pulse = (uint16)(level + 256u);
        if ((sint16)entry->pulse > 4096)
            entry->pulse = 4096u;
        amplitude = (uint32)(sint32)(sint16)entry->pulse;
    }
    else if ((sint32)level < 0)
    {
        entry->pulse = (uint16)(level - 256u);
        if ((sint16)entry->pulse < -4096)
            entry->pulse = (uint16)-4096;
        amplitude = (uint32)(sint32)(sint16)entry->pulse + 4096u;
    }
    else
        amplitude = 0u;
    if (both_channels)
    {
        entry->color[0] = (uint8)pres_truncate_fixed(amplitude * 96u);
        entry->color[1] = (uint8)(pres_truncate_fixed(amplitude * 207u) + 48u);
    }
    else
        entry->color[0] = (uint8)(pres_truncate_fixed(amplitude * 207u) + 48u);
}

void menu_object_tick(MENU_OBJECT *entry)
{
    FUNCTION_MARKER(0x800A03CCu, "PRES.BIN");
    uint32 flags = entry->blink, countdown = flags & 0x7FFFu;
    if (countdown)
    {
        uint32 preserved = flags & 0xFFFF8000u;
        --countdown;
        if (!countdown)
            flags = (preserved ^ 0xFFFF8000u) | 24u;
        else
            flags = countdown | preserved;
        entry->blink = (uint16)flags;
    }
    if (entry->desc->flags & 1024u)
        pres_color_pulse(entry, 1);
    if (entry->desc->flags & 2048u)
        pres_color_pulse(entry, 0);
}

static uint32 pres_position_alignment(uint32 encoded, uint32 extent)
{
    uint32 position = (uint32)(sint32)(sint16)encoded;
    if (encoded & 0x10000u)
        return position - extent + 1u;
    if (encoded & 0x20000u)
        return position - pres_signed_half(extent);
    return position;
}

static uint32 pres_spline_position(MENU_OBJECT *entry, const MENU_CURVE *curve, uint32 source, uint32 target, uint32 axis)
{
    uint32 phase = entry->phase[axis];
    uint32 square = pres_truncate_fixed(phase * phase);
    uint32 cubic = pres_truncate_fixed(square * phase);
    const uint32 *tangent = axis ? curve->y : curve->x;
    uint32 first = tangent[0], second = tangent[1];
    uint32 spline = ((square * 3u - cubic * 2u) << 12) + (cubic - square * 2u + phase) * first + (cubic - square) * second;
    uint32 extent = entry->size[axis];
    uint32 start = pres_position_alignment(source, extent);
    uint32 end = pres_position_alignment(target, entry->size[axis]);
    return start + pres_truncate_fixed((end - start) * pres_truncate_fixed(spline));
}

void menu_animate_objects(void)
{
    FUNCTION_MARKER(0x8009CEA8u, "PRES.BIN");
    MENU_OBJECT *entry, *linked;
    MENU_OBJECT_DESC *object;
    const MENU_CURVE *curve;
    uint32 index, mode, source_x = 0u, source_y = 0u, target_x = 0u, target_y = 0u;
    uint32 encoded, position, timer, phase;
    if (!menu_objects.count)
        return;
    if (menu_nav.count)
        menu_cursor_update();
    timer = menu_flow.transition_ticks - 256u;
    menu_flow.transition_ticks = timer;
    if ((sint32)timer < 0)
        menu_flow.transition_ticks = 0u;
    for (index = 0u; (sint32)index < (sint32)menu_objects.count; ++index)
    {
        entry = menu_objects.node + index;
        menu_object_tick(entry);
        mode = menu_flow.anim_phase;
        object = entry->desc;
        if (!mode)
        {
            curve = object->curve[0];
            source_x = object->start[0];
            source_y = object->start[1];
            target_x = object->pos[0];
            target_y = object->pos[1];
        }
        else if (mode == 1u)
        {
            curve = object->curve[1];
            source_x = object->pos[0];
            source_y = object->pos[1];
            target_x = object->end[0];
            target_y = object->end[1];
        }
        else
        {
            /* Original carries uninitialized incoming S2 through S6 for unsupported phases */
            draft_agent1_missing_diagnostic("PRES 8009CEA8 unsupported animation phase %u\n", mode);
            abort();
        }
        /* Preserve first-object count, Y and GPU header observations */
        encoded = entry->desc->pos[0];
        if (encoded & 0x40000000u)
        {
            position = (index == 0u ? menu_objects.count : menu_objects.node[index - 1u].pos[0]) + (index == 0u ? menu_wave.tail[1][0] : menu_objects.node[index - 1u].size[0]) - 1u;
            entry->pos[0] = position;
            position += (uint32)(sint32)(sint16)(uint16)entry->desc->pos[0];
            entry->pos[0] = position;
        }
        else if (encoded & 0x20000000u)
        {
            position = (index == 0u ? menu_objects.count : menu_objects.node[index - 1u].pos[0]) - entry->size[0] + 1u;
            entry->pos[0] = position;
            entry->pos[0] = position + (uint32)(sint32)(sint16)(uint16)entry->desc->pos[0];
        }
        else if ((sint32)encoded < 0)
        {
            position = (index == 0u ? menu_objects.count : menu_objects.node[index - 1u].pos[0]);
            entry->pos[0] = position;
            entry->pos[0] = position + (uint32)(sint32)(sint16)(uint16)entry->desc->pos[0];
        }
        else
        {
            linked = entry->parent;
            if (!linked)
                entry->pos[0] = pres_spline_position(entry, curve, source_x, target_x, 0u);
            else
            {
                position = (uint32)(sint32)(sint16)(linked->pos[0] + encoded);
                entry->pos[0] = position;
                encoded = entry->desc->pos[0];
                if (encoded & 0x10000u)
                    entry->pos[0] = position - 1u - entry->size[0];
                else if (encoded & 0x20000u)
                    entry->pos[0] = position - pres_signed_half(entry->size[0]);
            }
        }
        encoded = entry->desc->pos[1];
        if (encoded & 0x20000000u)
        {
            position = (index == 0u ? menu_objects.header_y : menu_objects.node[index - 1u].pos[1]) - entry->size[1] + 1u;
            entry->pos[1] = position;
            entry->pos[1] = position + (uint32)(sint32)(sint16)(uint16)entry->desc->pos[1];
        }
        else if (encoded & 0x40000000u)
        {
            position = (index == 0u ? menu_objects.header_y : menu_objects.node[index - 1u].pos[1]) + (index == 0u ? menu_wave.tail[1][1] : menu_objects.node[index - 1u].size[1]) - 1u;
            entry->pos[1] = position;
            entry->pos[1] = position + (uint32)(sint32)(sint16)(uint16)entry->desc->pos[1];
        }
        else if ((sint32)encoded < 0)
        {
            position = (index == 0u ? menu_objects.header_y : menu_objects.node[index - 1u].pos[1]);
            entry->pos[1] = position;
            entry->pos[1] = position + (uint32)(sint32)(sint16)(uint16)entry->desc->pos[1];
        }
        else
        {
            linked = entry->parent;
            if (!linked)
                entry->pos[1] = pres_spline_position(entry, curve, source_y, target_y, 1u);
            else
            {
                position = (uint32)(sint32)(sint16)(linked->pos[1] + encoded);
                entry->pos[1] = position;
                encoded = entry->desc->pos[1];
                if (encoded & 0x10000u)
                    entry->pos[1] = position - 1u - entry->size[1];
                else if (encoded & 0x20000u)
                    entry->pos[1] = position - pres_signed_half(entry->size[1]);
            }
        }
        timer = entry->delay - 1u;
        entry->delay = timer;
        if ((sint32)timer < 0)
        {
            entry->delay = 0u;
            phase = entry->phase[0] + curve->rate[0];
            entry->phase[0] = phase;
            if ((sint32)phase > 4096)
                entry->phase[0] = 4096u;
            phase = entry->phase[1] + curve->rate[1];
            entry->phase[1] = phase;
            if ((sint32)phase > 4096)
                entry->phase[1] = 4096u;
        }
    }
}







static void pres_render_model(MENU_OBJECT *entry)
{
    MATRIX matrix = {0};
    sint32 camera[3], target[3];
    const MENU_PREVIEW *preview = entry->desc->content.preview;
    uint32 ambient, index, mode;
    MODEL_MESH model = vehicle_models[0].current;
    MODEL_HEADER *header = (MODEL_HEADER *)model.data;
    matrix.m[0][0] = matrix.m[1][1] = matrix.m[2][2] = 4096;
    header->pos.x = (sint32)((uint32)entry->pos[0] << 8);
    header->pos.y = (sint32)((uint32)entry->pos[1] << 8);
    header->pos.z = (sint32)((uint32)entry->pos[2] << 8);
    vehicle_position[0][0] = header->pos.x;
    vehicle_position[0][1] = header->pos.y;
    vehicle_position[0][2] = header->pos.z;
    target[0] = 0;
    target[1] = header->pos.y;
    target[2] = header->pos.z;
    memcpy(camera, preview->camera, sizeof(camera));
    camera_set_pos(camera);
    camera_look_at(target, 2048u);
    for (index = 0u; index < 3u; ++index)
    {
        entry->angle[index] = (uint16)((uint32)entry->angle[index] + preview->spin[index]);
    }
    sub_8003C960((sint16 *)matrix.m, (const sint16 *)entry->angle);
    memcpy(&vehicle_orientation[0].transform, &matrix, sizeof(matrix));
    for (index = 0u; index < 3u; ++index)
    {
        ambient = P32(0x800ABC14u);
        P8(ambient + 12u + index) = preview->light[index];
    }
    for (index = 0u; index < 3u; ++index)
    {
        ambient = P32(0x800ABC14u);
        P8(ambient + 16u + index) = preview->ambient[index];
    }
    ambient = P32(0x800ABC14u);
    P16(ambient + 4u) = preview->direction[0];
    P16(ambient + 6u) = preview->direction[1];
    P16(ambient + 8u) = preview->direction[2];
    sub_8003C0B4(P8(ambient + 16u), P8(ambient + 17u), P8(ambient + 18u));
    ambient = P32(0x800ABC14u);
    light_set_vector(0u, (const sint16 *)psx_addr(ambient + 4u, 6u), P8(ambient + 12u), P8(ambient + 13u), P8(ambient + 14u));
    ambient = P32(0x800ABC14u);
    light_set_vector(1u, (const sint16 *)psx_addr(ambient + 4u, 6u), 0u, 0u, 0u);
    ambient = P32(0x800ABC14u);
    light_set_vector(2u, (const sint16 *)psx_addr(ambient + 4u, 6u), 0u, 0u, 0u);
    light_apply_object(&matrix);
    geometry_set_object_view(&matrix, &header->pos);
    mode = menu_flow.scr;
    if (mode == 4u || mode == 9u || mode == 16u)
    {
        menu_model_draw_envmap(model);
        model_draw(model);
        vehicle_draw_wheels(0u);
    }
    else
        model_draw(model);
}

void menu_objects_draw(void)
{
    FUNCTION_MARKER(0x8009DA08u, "PRES.BIN");
    uint32 x = game_settings.scr_x, y = game_settings.scr_y, count = menu_objects.count;
    MENU_OBJECT *entry;
    MENU_OBJECT_DESC *object;
    uint32 index, type, data, component, base, height, row, channel;
    uint32 value, product, source, destination, color[3], style;
    PSX_RECT rectangle;
    frame_state.buffers[0].display.screen.x = (uint16)x;
    frame_state.buffers[1].display.screen.x = (uint16)x;
    frame_state.buffers[0].display.screen.y = (uint16)y;
    frame_state.buffers[1].display.screen.y = (uint16)y;
    if ((sint32)count <= 0)
        return;
    for (index = 0u; (sint32)index < (sint32)menu_objects.count; ++index)
    {
        entry = menu_objects.node + index;
        if ((entry->blink & 0x8000u) && index != menu_nav.cursor_first + 4u)
            continue;
        x = entry->pos[0];
        if ((sint32)(x + entry->size[0]) < 0 || (sint32)x >= 513)
            continue;
        y = entry->pos[1];
        if ((sint32)(y + entry->size[1]) < 0 || (sint32)y >= 241)
            continue;
        base = menu_nav.cursor_first;
        if (index == base || index == base + 1u || index == base + 2u || index == base + 3u || index == base + 4u)
            if (!menu_objects.cursor_visible)
                continue;
        object = entry->desc;
        type = (uint32)(sint32)(sint16)object->type;
        switch (type)
        {
            case 0u:
                data = object->content.text_ref;
                /* Hide the two missing-card warning labels in the main menu */
                if (menu_flow.scr == 0u && (data == 0x800A2B08u || data == 0x800A2C40u))
                    break;
                data = P32(entry->desc->content.text_ref);
                if ((data & 0x7Fu) >= 3u)
                    abort();
                y = entry->pos[1] + (uint32)(sint32)menu_fonts.row[data & 0x7Fu].baseline;
                if (menu_nav.object_ref[menu_nav.sel] == index + 1u && menu_objects.node[menu_nav.cursor_first].phase[1] == 4096u && (sint16)entry->disabled == 0)
                    style = 1u;
                else if ((sint16)entry->disabled == 1)
                    style = 7u;
                else
                    style = P32(entry->desc->content.text_ref + 4u);
                menu_font_set_color(style);
                data = entry->desc->content.text_ref;
                menu_text_draw(P32(data), (sint32)entry->pos[0], (sint32)y, (const char *)psx_addr(P32(data + (game_selection.language << 2) + 8u), 1u));
                break;
            case 1u:
            {
                POLY_FT4 *packet;
                y = entry->pos[1];
                packet = entry->packet.sprite + frame_state.buffer_index;
                setXY4(packet,
                    entry->pos[0], y,
                    entry->pos[0] - 1u + entry->size[0], y,
                    entry->pos[0], y - 1u + entry->size[1],
                    entry->pos[0] - 1u + entry->size[0], y - 1u + entry->size[1]);
                setRGB0(packet, entry->color[0], entry->color[1], entry->color[2]);
                AddPrim(frame_state.current->ot + ((entry->desc->flags & 0x2000u) ? 256u : 0u), packet);
                break;
            }
            case 2u:
                pres_render_model(entry);
                break;
            case 3u:
            {
                POLY_GT4 *packet;
                y = entry->pos[1];
                height = entry->size[1];
                packet = entry->packet.gradient + frame_state.buffer_index;
                for (row = 0u; row < 4u; ++row)
                {
                    for (component = 0u; component < 3u; ++component)
                    {
                        xport_store_u8((uint8 *)&packet->p[row].rgbc + component, object->content.gradient.rgb[row][component]);
                    }
                }
                setXY0(packet, entry->pos[0], y);
                packet->p[1].xy.x = (sint16)(uint16)(entry->pos[0] + entry->size[0] + object->content.gradient.top_offset);
                packet->p[1].xy.y = (sint16)(uint16)y;
                packet->p[2].xy.x = (sint16)(uint16)(entry->pos[0] + object->content.gradient.bottom_offset);
                packet->p[2].xy.y = (sint16)(uint16)(y + height);
                packet->p[3].xy.x = (sint16)(uint16)(entry->pos[0] + entry->size[0]);
                packet->p[3].xy.y = (sint16)(uint16)(y + height);
                AddPrim(frame_state.current->ot, packet);
                break;
            }
            case 4u:
                /* Compound objects are expanded during construction and have no render case */
                break;
            case 5u:
                rectangle.w = object->content.image.width;
                rectangle.x = (sint16)entry->pos[0];
                rectangle.h = object->content.image.height;
                base = frame_state.buffer_index << 8;
                rectangle.y = (sint16)(base + entry->pos[1]);
                source = object->content.image.offset + 20u;
                value = (uint32)(sint32)rectangle.y + (uint32)(sint32)rectangle.h;
                if ((sint32)value < (sint32)base || (sint32)rectangle.y >= (sint32)(base + 240u))
                    break;
                if ((sint32)value >= (sint32)(base + 240u))
                    rectangle.h = (sint16)(base + 240u - (uint32)(sint32)rectangle.y);
                else if ((sint32)rectangle.y < (sint32)base)
                {
                    rectangle.h = (sint16)((uint32)(sint32)rectangle.y + (uint32)(sint32)rectangle.h - base);
                    rectangle.y = (sint16)base;
                    source += ((uint32)(sint32)object->content.image.height - (uint32)(sint32)rectangle.h) << 9;
                }
                if (source > sizeof(paint_palette_tim) ||
                    gpu_load_image_span(&rectangle, (const uint8 *)paint_palette_tim + source, sizeof(paint_palette_tim) - source) < 0)
                    abort();
                break;
            case 6u:
            {
                uint8 *paint_packet;
                base = menu_nav.cursor_first;
                if (menu_objects.node[base].phase[0] != 4096u && menu_objects.node[base].phase[1] != 4096u)
                    break;
                paint_draw_sliders();
                height = entry->size[1];
                y = entry->pos[1];
                for (row = 0u; (sint32)row < (sint32)height; ++row)
                {
                    if (row >= 128u)
                        abort();
                    for (channel = 0u; channel < 2u; ++channel)
                    {
                        for (component = 0u; component < 3u; ++component)
                        {
                            source = paint_gradient.start[channel][component];
                            destination = paint_gradient.end[channel][component];
                            product = (destination - source) * row;
                            color[component] = source + (uint32)((sint32)product / (sint32)height);
                        }
                        for (component = 0u; component < 3u; ++component)
                        {
                            paint_packet = (uint8 *)paint_packets.strip[row * 2u + frame_state.buffer_index];
                            xport_store_u8(paint_packet + 4u + channel * 8u + component, (uint8)color[component]);
                        }
                    }
                    paint_packet = (uint8 *)paint_packets.strip[row * 2u + frame_state.buffer_index];
                    xport_store_le16(paint_packet + 8u, (uint16)entry->pos[0]);
                    xport_store_le16(paint_packet + 10u, (uint16)(y + row));
                    xport_store_le16(paint_packet + 18u, (uint16)(y + row));
                    xport_store_le16(paint_packet + 16u, (uint16)(entry->pos[0] + entry->size[0]));
                    AddPrim(frame_state.current->ot, paint_packet);
                }
                break;
            }
            case 7u:
                /* Original 94604 draws the background at 256,120 */
                menu_wave_draw(256, 120);
                break;
            default:
                break;
        }
    }
}
