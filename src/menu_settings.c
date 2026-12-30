#include "game.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void language_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x8009414C, "PRES.BIN");
    uint32 language;
    if (!(pad_inputs[0].pressed & 0x4000))
        return;
    menu_flow.action = 1;
    if (object == LABEL_ENGLISH)
        language = 0;
    else if (object == LABEL_FRENCH)
        language = 1;
    else if (object == LABEL_SPANISH)
        language = 2;
    else if (object == LABEL_GERMAN)
        language = 3;
    else if (object == LABEL_ITALIAN)
        language = 4;
    else
        language = ~0;
    if (language != ~0u)
    {
        game_settings.language = language;
        game_selection.language = language;
    }
    audio_play_menu_sound(0);
    menu_flow.route = 4;
    menu_flow.next_scr = 0;
    menu_session.language_selected = 1;
}

void options_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80094240, "PRES.BIN");
    uint32 buttons = pad_inputs[0].pressed, menu;
    if (buttons & 0x1000)
    {
        menu_flow.action = 3;
        menu_flow.next_scr = 0;
        audio_play_menu_sound(3);
        return;
    }
    if (!(buttons & 0x4008) || menu_flow.anim_phase)
        return;
    menu_flow.action = 1;
    if (object == LABEL_SCREEN)
        menu = 5;
    else if (object == LABEL_AUDIO)
        menu = 6;
    else if (object == LABEL_LOAD_SAVE)
        menu = 19;
    else if (object == LABEL_SETTINGS)
        menu = 8;
    else if (object == LABEL_CONTROLLER)
        menu = 20;
    else if (object == LABEL_HIGH_SCORES)
        menu = 18;
    else
        menu = ~0;
    if (menu != ~0u)
        menu_flow.next_scr = menu;
    audio_play_menu_sound(0);
}

void settings_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x80097494, "PRES.BIN");
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.action = 3;
        menu_flow.next_scr = 2;
    }
    if (pad_inputs[0].pressed & 0x4000)
    {
        audio_play_menu_sound(0);
        if (object == LABEL_CREDITS)
        {
            menu_session.credits_requested = 1;
            menu_flow.anim_phase = 1;
            menu_flow.action = 7;
        }
    }
}

void single_event_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x800991E4, "PRES.BIN");
    if (pad_inputs[0].pressed & 0x1000)
    {
        audio_play_menu_sound(3);
        menu_flow.next_scr = 12;
        menu_flow.action = 3;
    }
    else if (pad_inputs[0].pressed & 0x4008)
    {
        audio_play_menu_sound(0);
        menu_flow.action = 7;
        menu_flow.next_scr = 3;
        audio_play_menu_sound(1);
    }
}

void high_scores_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x8009B278, "PRES.BIN");
    if (records_menu_update())
        menu_flow.next_scr = 2;
}

static uint32 pres_calibration_detect(uint32 port)
{
    uint32 waited = 0;
    if (online_active())
        return pad_inputs[port].type == 0x7000;
    for (;;)
    {
        uint32 state = PadGetStatePSX(port << 4);
        if (state == 6 || waited >= 31)
            break;
        VSync(0);
        ++waited;
    }
    if (waited >= 30)
        return 0;
    return PadInfoMode((sint32)(port << 4), 2, 0) != 0;
}

static PAD_SETTINGS calibration_backup[2];
static sint16 calibration_done;

void controller_menu_init(void)
{
    FUNCTION_MARKER(0x8009B2A8, "PRES.BIN");
    calibration_done = 0;
    pad_settings[0].stage = 0;
    pad_settings[1].stage = 0;
    pad_settings[0].mode_available = (sint16)pres_calibration_detect(0);
    pad_settings[1].mode_available = (sint16)pres_calibration_detect(1);
    calibration_backup[0] = pad_settings[0];
    calibration_backup[1] = pad_settings[1];
}

static void calibration_refresh_type(uint32 port)
{
    FUNCTION_MARKER(0x8008B9C8, "PRES.BIN");
    const uint32 *type_address = &pad_inputs[port].type;
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 kind = *type_address, detected;
    if ((kind == 0x5000 || kind == 0x7000 || kind == 0x4000 || kind == 0x2000) && kind != cfg->preset_pad_type)
    {
        kind = *type_address;
        cfg->deadzone = ((uint16)4);
        cfg->sensitivity = ((uint16)4);
        cfg->vibration = ((uint16)1);
        cfg->axis_center = ((uint16)128);
        cfg->preset = ((uint16)0);
        cfg->stage = ((uint16)0);
        cfg->axis_min = ((uint16)0);
        cfg->axis_max = ((uint16)255);
        cfg->preset_pad_type = kind;
    }
    kind = *type_address;
    if (kind == cfg->detected_pad_type)
        return;
    cfg->pad_type = kind;
    detected = pres_calibration_detect(port);
    kind = *type_address;
    cfg->mode_available = (sint16)detected;
    cfg->detected_pad_type = kind;
    kind = cfg->pad_type;
    if (kind != 0x2000 && kind != 0x7000 && kind != 0x5000)
        cfg->stage = ((uint16)0);
}

static void calibration_digital_input(uint32 port)
{
    FUNCTION_MARKER(0x8008D274, "PRES.BIN");
    sint32 limit = (sint16)port == 0 ? 2 : 1;
    PAD_SETTINGS *cfg = pad_settings + (sint16)port;
    const uint16 *buttons = &pad_inputs[(sint16)port].pressed;
    if (!cfg->mode_available)
        --limit;
    if (*buttons & 0x10 && cfg->sel_row > 0)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) - 1);
        audio_play_menu_sound(2);
    }
    if (*buttons & 0x40 && cfg->sel_row < limit)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) + 1);
        audio_play_menu_sound(2);
    }
    if (cfg->sel_row < 0)
        cfg->sel_row = ((uint16)0);
    if (cfg->sel_row > limit)
        cfg->sel_row = (sint16)limit;
    if (*buttons & 0x20)
    {
        if (cfg->mode_available == 1)
        {
            if (!cfg->sel_row && cfg->vibration != 1)
            {
                cfg->vibration = (sint16)(((uint16)cfg->vibration) + 1);
                audio_play_menu_sound(2);
            }
            if (cfg->sel_row == 1 && cfg->preset < 4)
            {
                cfg->preset = (sint16)(((uint16)cfg->preset) + 1);
                audio_play_menu_sound(2);
            }
        }
        else if (!cfg->sel_row && cfg->preset < 4)
        {
            cfg->preset = (sint16)(((uint16)cfg->preset) + 1);
            audio_play_menu_sound(2);
        }
    }
    if (*buttons & 0x80)
    {
        if (cfg->mode_available == 1)
        {
            if (!cfg->sel_row && cfg->vibration)
            {
                cfg->vibration = (sint16)(((uint16)cfg->vibration) - 1);
                audio_play_menu_sound(2);
            }
            if (cfg->sel_row == 1 && cfg->preset > 0)
            {
                cfg->preset = (sint16)(((uint16)cfg->preset) - 1);
                audio_play_menu_sound(2);
            }
        }
        else if (!cfg->sel_row && cfg->preset > 0)
        {
            cfg->preset = (sint16)(((uint16)cfg->preset) - 1);
            audio_play_menu_sound(2);
        }
    }
    if (cfg->sel_row == limit && *buttons & 0x4000)
        calibration_done = 1;
}

enum
{
    CAL_DISCONNECTED = 0,
    CAL_CONTROLLER = 1,
    CAL_DEADZONE = 14,
    CAL_SENSITIVITY = 15,
    CAL_CALIBRATE = 16,
    CAL_VIBRATION = 17,
    CAL_CONFIGURATION = 18,
    CAL_OFF = 20,
    CAL_ON = 21,
    CAL_CENTER_STICKS = 22,
    CAL_CENTER_START = 23,
    CAL_MOVE_STICKS = 24,
    CAL_STICK_LIMITS = 25,
    CAL_LIMITS_START = 26,
    CAL_CENTER_WHEEL = 70,
    CAL_WHEEL_START = 71,
    CAL_TWIST_WHEEL = 72,
    CAL_WHEEL_LIMITS = 73,
    CAL_EXIT = 75,
    CAL_WHEEL = 76,
};

static const char *const calibration_labels[77][5] = {
    {"NO CONTROLLER PRESENT",      "AUCUN CONTRwLEUR DETECTE",    "NO HAY NINGxN MANDO PRESENTE",         "KEIN JOYSTICK VORHANDEN",  "NESSUN CONTROLLER PRESENTE" },
    {"CONTROLLER",                 "CONTRwLEUR",                  "MANDOS",                               "JOYSTICK",                 "CONTROLLER"                 },
    {"ACCELERATE",                 "ACCELERER",                   "ACELERAR",                             "BESCHLEUNIGEN",            "ACCELERATORE"               },
    {"BRAKE",                      "FREINER",                     "FRENAR",                               "BREMSEN",                  "FRENO"                      },
    {"STEER LEFT",                 "BRAQUER A GAUCHE",            "GIRAR A LA IZQUIERDA",                 "LINKS LENKEN",             "STERZO A SINISTRA"          },
    {"STEER RIGHT",                "BRAQUER A DROITE",            "GIRAR A LA DERECHA",                   "RECHTS LENKEN",            "STERZO A DESTRA"            },
    {"HAND BRAKE",                 "FREIN A MAIN",                "FRENO DE MANO",                        "HANDBREMSE",               "FRENO A MANO"               },
    {"REAR VIEW",                  "RETROVISEUR",                 "VISTA POSTERIOR",                      "RuCKSPIEGEL",              "VISUALE POSTERIORE"         },
    {"HORN",                       "KLAXON",                      "CLAXON",                               "HUPE",                     "CLACSON"                    },
    {"CAMERA",                     "CAMERA",                      "C\301MARA",                            "KAMERA",                   "TELECAMERA"                 },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"DEADZONE",                   "ZONE FATALE",                 "ZONA MUERTA",                          "TOTER WINKEL",             "ZONA MORTA"                 },
    {"SENSITIVITY",                "SENSIBILITE",                 "SENSIBILIDAD",                         "EMPFINDLICHKEIT",          "SENSIBILITz"                },
    {"CALIBRATE",                  "CALIBRER",                    "CALIBRAR",                             "KALIBRIEREN",              "CALIBRAZIONE"               },
    {"VIBRATION",                  "VIBRATION",                   "VIBRACIyN",                            "VIBRATION",                "VIBRAZIONE"                 },
    {"CONFIGURATION",              "CONFIGURATION",               "CONFIGURACIyN",                        "KONFIGURATION",            "CONFIGURAZIONE"             },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"OFF",                        "DESACTIVER",                  "OFF",                                  "AUS",                      "OFF"                        },
    {"ON",                         "ACTIVER",                     "ON",                                   "AN",                       "ON"                         },
    {"CENTER ANALOG CONTROLLERS",  "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"AND PRESS START",            "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"MOVE ANALOG STICKS",         "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"TO THEIR EXTREMES",          "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"AND PRESS START",            "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"$",                          "$",                           "$",                                    "$",                        "$"                          },
    {"&",                          "%",                           "%",                                    "%",                        "%"                          },
    {"^",                          "^",                           "^",                                    "^",                        "^"                          },
    {"%",                          "&",                           "&",                                    "&",                        "&"                          },
    {"L1",                         "L1",                          "L1",                                   "L1",                       "L1"                         },
    {"L2",                         "L2",                          "L2",                                   "L2",                       "L2"                         },
    {"R1",                         "R1",                          "R1",                                   "R1",                       "R1"                         },
    {"R2",                         "R2",                          "R2",                                   "R2",                       "R2"                         },
    {"UP",                         "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"DOWN",                       "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"LEFT",                       "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"RIGHT",                      "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"LEFT STICK UP",              "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"LEFT STICK DOWN",            "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"LEFT STICK LEFT",            "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"LEFT STICK RIGHT",           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"A",                          "A",                           "A",                                    "A",                        "A"                          },
    {"B",                          "B",                           "B",                                    "B",                        "B"                          },
    {"R PEDAL / I",                "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"L PEDAL / II",               "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"L",                          "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"R",                          "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"STEER LEFT",                 "BRAQUER A GAUCHE",            "GIRAR A LA IZQUIERDA",                 "LINKS LENKEN",             "STERZO A SINISTRA"          },
    {"STEER RIGHT",                "BRAQUER A DROITE",            "GIRAR A LA DERECHA",                   "RECHTS LENKEN",            "STERZO A DESTRA"            },
    {"PEDDLE LEFT",                "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"PEDDLE RIGHT",               "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"STEER LEFT",                 "BRAQUER A GAUCHE",            "GIRAR A LA IZQUIERDA",                 "LINKS LENKEN",             "STERZO A SINISTRA"          },
    {"STEER RIGHT",                "BRAQUER A DROITE",            "GIRAR A LA DERECHA",                   "RECHTS LENKEN",            "STERZO A DESTRA"            },
    {"RIGHT STICK UP",             "STICK DROIT VERS LE HAUT",    "PALANCA DERECHA HACIA ARRIBA",         "RECHTER STICK HINAUF",     "LEVETTA DESTRA SU"          },
    {"RIGHT STICK DOWN",           "STICK DROIT VERS LE BAS",     "PALANCA DERECHA HACIA ABAJO",          "RECHTER STICK HINUNTER",   "LEVETTA DESTRA GIU"         },
    {"RIGHT STICK LEFT",           "STICK GAUCHE VERS LA GAUCHE", "PALANCA IZQUIERDA HACIA LA IZQUIERDA", "LINKER STICK NACH LINKS",  "LEVETTA SINISTRA A SINISTRA"},
    {"RIGHT STICK RIGHT",          "STICK GAUCHE VERS LA DROITE", "PALANCA IZQUIERDA HACIA LA DERECHA",   "LINKER STICK NACH RECHTS", "LEVETTA SINISTRA A DESTRA"  },
    {"A",                          "A",                           "A",                                    "A",                        "A"                          },
    {"B",                          "B",                           "B",                                    "B",                        "B"                          },
    {"R",                          "R",                           "R",                                    "R",                        "R"                          },
    {"GEAR UP",                    "PASSER VITESSE SUPERIEURE",   "AUMENTAR LA VELOCIDAD",                "HOCHSCHALTEN",             "MARCIA SUPERIORE"           },
    {"GEAR DOWN",                  "RETROGRADER",                 "REDUCIR LA VELOCIDAD",                 "RUNTERSCHALTEN",           "MARCIA INFERIORE"           },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"CENTER MAD CATZ/NEGCON",     "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"AND PRESS START",            "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"TWIST MAD CATZ/NEGCON TO",   "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"ITS LIMITS AND PRESS START", "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"",                           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
    {"EXIT",                       "QUITTER",                     "SALIR",                                "BEENDEN",                  "ESCI"                       },
    {"MAD CATZ/NEG CON",           "FRENCH",                      "SPANISH",                              "GERMAN",                   "ITALIAN"                    },
};

static const char *pres_calibration_label(sint32 index)
{
    return index < 0 ? "ERROR TEXT" : calibration_labels[index][game_settings.language];
}

static sint32 pres_calibration_width(const char *text)
{
    uint32 width = 0, index;
    for (index = 0; (sint32)index < (sint32)strlen(text); ++index)
    {
        width += ((const uint8 *)&menu_fonts)[16u + ((uint8)text[index] - 32 & 255)];
    }
    return (sint16)width;
}

static void pres_calibration_text_columns(uint32 first, uint32 second)
{
    menu_font.tab_stop = second;
    menu_font.second_column = first;
}

static void pres_calibration_digital_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 row = 0, x = port * 224 + 40;
    char text[128];
    menu_font_set_color(0);
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 0);
        menu_text_draw(0, x, row * 10 + 48, pres_calibration_label(CAL_VIBRATION));
        ++row;
    }
    menu_font_set_color(cfg->sel_row == row);
    menu_text_draw(0, x, row * 10 + 48, pres_calibration_label(CAL_CONFIGURATION));
    ++row;
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == row);
        menu_text_draw(0, x, row * 10 + 48, pres_calibration_label(CAL_EXIT));
        ++row;
    }
    row = 0;
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 0);
        menu_text_draw(0, (sint32)(port * 224 + 220), 48, pres_calibration_label(CAL_OFF + cfg->vibration));
        ++row;
    }
    menu_font_set_color(cfg->sel_row == row);
    snprintf(text, sizeof(text), "%d", cfg->preset + 1);
    menu_text_draw(0, (sint32)(port * 224 + 220), row * 10 + 48, text);
    menu_font_set_color(2);
}

static void pres_calibration_digital(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    char text[128];
    calibration_digital_input(port);
    pres_calibration_digital_labels(port);
    pres_calibration_text_columns(0, port * 224 + 116);
    XASSERT(cfg->preset >= 0 && cfg->preset < 5);
    for (index = 0; index < 8; ++index)
    {
        sint32 length = (sint16)snprintf(text, sizeof(text), "\r");
        sint32 mapped;
        snprintf(text + length, sizeof(text) - (size_t)length, "%s", pres_calibration_label((sint32)index + 2));
        menu_text_draw(0, (sint32)(port * 224 + 40), (sint32)(index * 9 + 108), text);
        mapped = pad_digital_keys[index][cfg->preset] - 140;
        menu_text_draw(0, (sint32)(port * 224 + 124), (sint32)(index * 9 + 108), pres_calibration_label(mapped));
    }
}

static void pres_calibration_center(uint32 port, sint32 y, const char *text)
{
    sint32 remaining = 256 - pres_calibration_width(text);
    menu_text_draw(0, (sint32)(port * 256) + ((remaining + (sint32)((uint32)remaining >> 31)) >> 1), y, text);
}

static void pres_calibration_analog_input(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    const uint16 *buttons = &pad_inputs[port].pressed;
    sint32 limit = port == 0 ? 4 : 3;
    if (*buttons & 0x10 && cfg->sel_row > 0)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) - 1);
        audio_play_menu_sound(2);
    }
    if (*buttons & 0x40 && cfg->sel_row < limit)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) + 1);
        audio_play_menu_sound(2);
    }
    if (cfg->sel_row < 0)
        cfg->sel_row = ((uint16)0);
    if (cfg->sel_row > limit)
        cfg->sel_row = ((uint16)limit);
    if (*buttons & 0x20)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone < 8)
                {
                    cfg->deadzone = (sint16)(((uint16)cfg->deadzone) + 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 1:
                if (cfg->sensitivity < 8)
                {
                    cfg->sensitivity = (sint16)(((uint16)cfg->sensitivity) + 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 2:
                if (cfg->mode_available == 1 && cfg->vibration != 1)
                {
                    cfg->vibration = (sint16)(((uint16)cfg->vibration) + 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 3:
                if (cfg->preset < 4)
                {
                    audio_play_menu_sound(2);
                    cfg->preset = (sint16)(((uint16)cfg->preset) + 1);
                }
                break;
        }
    }
    if (*buttons & 0x80)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone > 0)
                {
                    cfg->deadzone = (sint16)(((uint16)cfg->deadzone) - 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 1:
                if (cfg->sensitivity > 0)
                {
                    cfg->sensitivity = (sint16)(((uint16)cfg->sensitivity) - 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 2:
                if (cfg->mode_available == 1 && cfg->vibration)
                {
                    cfg->vibration = (sint16)(((uint16)cfg->vibration) - 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 3:
                if (cfg->preset > 0)
                {
                    cfg->preset = (sint16)(((uint16)cfg->preset) - 1);
                    audio_play_menu_sound(2);
                }
                break;
        }
    }
    if (!cfg->mode_available && cfg->sel_row == 2 && *buttons & 0x4000)
        cfg->stage = ((uint16)1);
    if (cfg->sel_row == limit && *buttons & 0x4000)
        calibration_done = 1;
}

static void pres_calibration_analog_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 x = port * 224 + 40, right = port * 224 + 220;
    char text[128];
    menu_font_set_color(cfg->sel_row == 0);
    menu_text_draw(0, x, 48, pres_calibration_label(CAL_DEADZONE));
    menu_font_set_color(cfg->sel_row == 1);
    menu_text_draw(0, x, 58, pres_calibration_label(CAL_SENSITIVITY));
    menu_font_set_color(cfg->sel_row == 2);
    menu_text_draw(0, x, 68, pres_calibration_label(cfg->mode_available == 0 ? CAL_CALIBRATE : CAL_VIBRATION));
    menu_font_set_color(cfg->sel_row == 3);
    menu_text_draw(0, x, 78, pres_calibration_label(CAL_CONFIGURATION));
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == 4);
        menu_text_draw(0, x, 88, pres_calibration_label(CAL_EXIT));
    }
    menu_font_set_color(cfg->sel_row == 0);
    snprintf(text, sizeof(text), "%d", cfg->deadzone + 1);
    menu_text_draw(0, right, 48, text);
    menu_font_set_color(cfg->sel_row == 1);
    snprintf(text, sizeof(text), "%d", cfg->sensitivity + 1);
    menu_text_draw(0, right, 58, text);
    if (cfg->mode_available == 1)
    {
        menu_font_set_color(cfg->sel_row == 2);
        menu_text_draw(0, right, 68, pres_calibration_label(CAL_OFF + cfg->vibration));
    }
    menu_font_set_color(cfg->sel_row == 3);
    snprintf(text, sizeof(text), "%d", cfg->preset + 1);
    menu_text_draw(0, right, 78, text);
    menu_font_set_color(0);
}

static void pres_calibration_analog(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    const uint32 *axis = &pad_inputs[port].steering;
    sint32 x = port * 224 + 40, center;
    char text[128];
    if (cfg->stage == 0)
    {
        pres_calibration_analog_input(port);
        pres_calibration_analog_labels(port);
        pres_calibration_text_columns(0, port * 224 + 116);
        XASSERT(cfg->preset >= 0 && cfg->preset < 5);
        for (index = 0; index < 8; ++index)
        {
            sint32 length = (sint16)snprintf(text, sizeof(text), "\r");
            sint32 mapped;
            snprintf(text + length, sizeof(text) - (size_t)length, "%s", pres_calibration_label((sint32)index + 2));
            menu_text_draw(0, x, (sint32)(index * 9 + 108), text);
            mapped = (sint16)pad_analog_keys[index][cfg->preset] - 140;
            menu_text_draw(0, x + 84, (sint32)(index * 9 + 108), pres_calibration_label(mapped));
        }
    }
    else if (cfg->stage == 1)
    {
        menu_text_draw(0, x, 48, pres_calibration_label(CAL_CENTER_STICKS));
        menu_text_draw(0, x, 58, pres_calibration_label(CAL_CENTER_START));
        if (pad_inputs[port].pressed & 8)
        {
            cfg->stage = ((uint16)2);
            cfg->axis_center = (sint16)(*axis);
            center = cfg->axis_center;
            if (center < 48)
                center = 48;
            else if (center > 208)
                center = 208;
            cfg->axis_center = (sint16)center;
            cfg->axis_max = (sint16)(((uint16)cfg->axis_center) + 32);
            cfg->axis_min = (sint16)(((uint16)cfg->axis_center) - 32);
        }
    }
    else if (cfg->stage == 2)
    {
        menu_text_draw(0, x, 48, pres_calibration_label(CAL_MOVE_STICKS));
        menu_text_draw(0, x, 58, pres_calibration_label(CAL_STICK_LIMITS));
        menu_text_draw(0, x, 68, pres_calibration_label(CAL_LIMITS_START));
        if (cfg->axis_max < (sint32)*axis)
            cfg->axis_max = (sint16)(*axis);
        if ((sint32)*axis < cfg->axis_min)
            cfg->axis_min = (sint16)(*axis);
        if (pad_inputs[port].pressed & 8)
            cfg->stage = ((uint16)0);
    }
}

static void pres_calibration_steering_input(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    const uint16 *buttons = &pad_inputs[port].pressed;
    sint32 limit = port == 0 ? 4 : 3;
    if (*buttons & 0x10 && cfg->sel_row > 0)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) - 1);
        audio_play_menu_sound(2);
    }
    if (*buttons & 0x40 && cfg->sel_row < limit)
    {
        cfg->sel_row = (sint16)(((uint16)cfg->sel_row) + 1);
        audio_play_menu_sound(2);
    }
    if (cfg->sel_row < 0)
        cfg->sel_row = ((uint16)0);
    if (cfg->sel_row > limit)
        cfg->sel_row = ((uint16)limit);
    if (*buttons & 0x20)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone < 8)
                {
                    cfg->deadzone = (sint16)(((uint16)cfg->deadzone) + 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 1:
                if (cfg->sensitivity < 8)
                {
                    cfg->sensitivity = (sint16)(((uint16)cfg->sensitivity) + 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 3:
                if (cfg->preset < 4)
                {
                    cfg->preset = (sint16)(((uint16)cfg->preset) + 1);
                    audio_play_menu_sound(2);
                }
                break;
        }
    }
    if (*buttons & 0x80)
    {
        switch (cfg->sel_row)
        {
            case 0:
                if (cfg->deadzone > 0)
                {
                    cfg->deadzone = (sint16)(((uint16)cfg->deadzone) - 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 1:
                if (cfg->sensitivity > 0)
                {
                    cfg->sensitivity = (sint16)(((uint16)cfg->sensitivity) - 1);
                    audio_play_menu_sound(2);
                }
                break;
            case 3:
                if (cfg->preset > 0)
                {
                    cfg->preset = (sint16)(((uint16)cfg->preset) - 1);
                    audio_play_menu_sound(2);
                }
                break;
        }
    }
    if (cfg->sel_row == 2 && *buttons & 0x4000)
        cfg->stage = ((uint16)1);
    if (cfg->sel_row == limit && *buttons & 0x4000)
        calibration_done = 1;
}

static void pres_calibration_steering_labels(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    sint32 x = port * 224 + 40, right = port * 224 + 220;
    char text[128];
    menu_font_set_color(cfg->sel_row == 0);
    menu_text_draw(0, x, 48, pres_calibration_label(CAL_DEADZONE));
    menu_font_set_color(cfg->sel_row == 1);
    menu_text_draw(0, x, 58, pres_calibration_label(CAL_SENSITIVITY));
    menu_font_set_color(cfg->sel_row == 2);
    menu_text_draw(0, x, 68, pres_calibration_label(CAL_CALIBRATE));
    menu_font_set_color(cfg->sel_row == 3);
    menu_text_draw(0, x, 78, pres_calibration_label(CAL_CONFIGURATION));
    if (!port)
    {
        menu_font_set_color(cfg->sel_row == 4);
        menu_text_draw(0, x, 88, pres_calibration_label(CAL_EXIT));
    }
    menu_font_set_color(cfg->sel_row == 0);
    snprintf(text, sizeof(text), "%d", cfg->deadzone + 1);
    menu_text_draw(0, right, 48, text);
    menu_font_set_color(cfg->sel_row == 1);
    snprintf(text, sizeof(text), "%d", cfg->sensitivity + 1);
    menu_text_draw(0, right, 58, text);
    menu_font_set_color(cfg->sel_row == 3);
    snprintf(text, sizeof(text), "%d", cfg->preset + 1);
    menu_text_draw(0, right, 78, text);
    menu_font_set_color(0);
}

static void pres_calibration_steering(uint32 port)
{
    PAD_SETTINGS *cfg = pad_settings + port;
    uint32 index;
    const uint32 *axis = &pad_inputs[port].steering;
    sint32 x = port * 224 + 40, center;
    char text[128];
    if (cfg->stage == 0)
    {
        pres_calibration_steering_input(port);
        pres_calibration_steering_labels(port);
        pres_calibration_text_columns(0, port * 224 + 116);
        XASSERT(cfg->preset >= 0 && cfg->preset < 5);
        for (index = 0; index < 8; ++index)
        {
            sint32 length = (sint16)snprintf(text, sizeof(text), "\r");
            sint32 mapped;
            snprintf(text + length, sizeof(text) - (size_t)length, "%s", pres_calibration_label((sint32)index + 2));
            menu_text_draw(0, x, (sint32)(index * 9 + 108), text);
            mapped = (sint16)pad_steering_keys[index][cfg->preset] - 140;
            menu_text_draw(0, x + 84, (sint32)(index * 9 + 108), pres_calibration_label(mapped));
        }
    }
    else if (cfg->stage == 1)
    {
        menu_text_draw(0, x, 48, pres_calibration_label(CAL_CENTER_WHEEL));
        menu_text_draw(0, x, 58, pres_calibration_label(CAL_WHEEL_START));
        if (pad_inputs[port].pressed & 8)
        {
            cfg->stage = ((uint16)2);
            cfg->axis_center = (sint16)(*axis);
            center = cfg->axis_center;
            if (center < 48)
                center = 48;
            else if (center > 208)
                center = 208;
            cfg->axis_center = (sint16)center;
            cfg->axis_max = (sint16)(((uint16)cfg->axis_center) + 32);
            cfg->axis_min = (sint16)(((uint16)cfg->axis_center) - 32);
        }
    }
    else if (cfg->stage == 2)
    {
        menu_text_draw(0, x, 48, pres_calibration_label(CAL_TWIST_WHEEL));
        menu_text_draw(0, x, 58, pres_calibration_label(CAL_WHEEL_LIMITS));
        if (cfg->axis_max < (sint32)*axis)
            cfg->axis_max = (sint16)(*axis);
        if ((sint32)*axis < cfg->axis_min)
            cfg->axis_min = (sint16)(*axis);
        if (pad_inputs[port].pressed & 8)
            cfg->stage = ((uint16)0);
    }
}

static void pres_calibration_render(void)
{
    uint32 port;
    char text[128];
    for (port = 0; port < 2; ++port)
    {
        sint32 length;
        uint32 kind;
        menu_font_set_color(3);
        length = (sint16)snprintf(text, sizeof(text), "%s", pres_calibration_label(CAL_CONTROLLER));
        snprintf(text + length, sizeof(text) - (size_t)length, " %d", (sint32)port + 1);
        pres_calibration_center(port, 16, text);
        kind = pad_inputs[port].type;
        if (kind == 0x5000 || kind == 0x7000)
            pres_calibration_analog(port);
        else if (kind == 0x4000)
            pres_calibration_digital(port);
        else if (kind == 0x2000)
        {
            pres_calibration_steering(port);
            snprintf(text, sizeof(text), "%s", pres_calibration_label(CAL_WHEEL));
            pres_calibration_center(port, 28, text);
        }
        else
        {
            snprintf(text, sizeof(text), "%s", pres_calibration_label(CAL_DISCONNECTED));
            pres_calibration_center(port, 28, text);
        }
    }
}

static uint32 pres_calibration_update(void)
{
    calibration_refresh_type(0);
    calibration_refresh_type(1);
    pres_calibration_render();
    pad_calibrated_type[0] = pad_inputs[0].type;
    pad_calibrated_type[1] = pad_inputs[1].type;
    if (calibration_done == 1)
        audio_play_menu_sound(2);
    return calibration_done;
}

void controller_menu_input(MENU_LABEL_ID object)
{
    FUNCTION_MARKER(0x8009B2C8, "PRES.BIN");
    if (pres_calibration_update())
        menu_flow.next_scr = 2;
    pad_vibration[0] = pad_settings[0].vibration;
    pad_vibration[1] = pad_settings[1].vibration;
}
