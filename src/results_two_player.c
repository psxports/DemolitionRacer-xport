#include "game.h"
#include <stdio.h>
#include <string.h>

static sint32 results_two_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static const char *results_two_label(const char *const labels[10][5], uint32 index)
{
    return labels[index][game_settings.language];
}

static void results_two_center(const char *text, sint32 y)
{
    uint32 width = race_text_measure(5, text);
    race_text_draw(5, results_two_half(320 - width), y, text);
}

static uint32 results_two_score(uint32 vehicle)
{
    uint32 points = race_result_points(vehicle);
    return points * results_multiplier[race_flow.standings[vehicle].rank];
}

static void results_two_time(char *text, size_t capacity, const char *player, const char *label, uint32 ticks)
{
    uint32 numerator = ticks * 100;
    sint32 divisor = results_two_half(frame_state.nominal_rate);
    sint32 time;
    if (!divisor)
        xport_mips_break(7);
    if (divisor == -1 && numerator == 0x80000000)
        xport_mips_break(6);
    time = (sint32)numerator / divisor;
    /* Preserve all three original stack-carried time fields */
    snprintf(text, capacity, "%s %s %02d : %02d : %02d", player, label, time / 6000, time % 6000 / 100, time % 6000 % 100);
}

uint32 results_two_player(void)
{
    FUNCTION_MARKER(0x800272F0, "SLUS_009.69");
    static const char *const labels[10][5] = {
        {"PLAYER 1",                 "JOUEUR 1",                    "JUGADOR 1",               "SPIELER 1",                     "GIOCATORE 1"                       },
        {"PLAYER 2",                 "JOUEUR 2",                    "JUGADOR 2",               "SPIELER 2",                     "GIOCATORE 2"                       },
        {"PLAYER 1 WON!",            "VICTOIRE DU JOUEUR 1",        "GANO JUGADOR 1",          "SPIELER 1 HAT GESIEGT!",        "IL GIOCATORE 1 HA VINTO!"          },
        {"PLAYER 2 WON!",            "VICTOIRE DU JOUEUR 2",        "GANO JUGADOR 2",          "SPIELER 2 HAT GESIEGT!",        "IL GIOCATORE 2 HA VINTO!"          },
        {"SCORE",                    "FRENCH",                      "SPANISH",                 "GERMAN",                        "ITALIAN"                           },
        {"TIME",                     "FRENCH",                      "SPANISH",                 "GERMAN",                        "ITALIAN"                           },
        {"COMBINED PLAYER SCORES",   "SCORES JOUEURS COMBINES",     "PUNTUACION JUGADOR",      "SPIELERSCORES KOMBINIERT",      "PUNTEGGI COMBINATI DEL GIOCATORE"  },
        {"COMBINED OPPONENT SCORES", "SCORES ADVERSAIRES COMBINES", "PUNTUACION ADVERSARIOS",  "GEGNERISCHE SCORES KOMBINIERT", "PUNTEGGI COMBINATI DELL'AVVERSARIO"},
        {"PLAYERS WON!",             "VICTOIRE DES JOUEURS",        "GANARON LOS JUGADORES",   "SIEG DER SPIELER!",             "I GIOCATORI HANNO VINTO!"          },
        {"OPPONENTS WON!",           "VICTOIRE DES ADVERSAIRES !",  "GANARON TUS ADVERSARIOS", "SIEG DER GEGNER",               "GLI AVVERSARI HANNO VINTO!"        },
    };
    uint32 index, first = 0, second = 0, width;
    sint32 count;
    char text[64];
    switch (game_selection.mode)
    {
        case 1:
        case 2:
            race_font_set_color(2);
            if (vehicle_damage[0].flags & 1)
            {
                first = 0x07FFFFFF;
                snprintf(text, sizeof(text), "%s : %s", results_two_label(labels, 0), "D.N.F");
            }
            else
            {
                first = race_flow.standings[0].finish_ticks;
                results_two_time(text, sizeof(text), results_two_label(labels, 0), results_two_label(labels, 5), first);
            }
            results_two_center(text, 64);
            if (vehicle_damage[1].flags & 1)
            {
                second = 0x07FFFFFF;
                snprintf(text, sizeof(text), "%s : %s", results_two_label(labels, 1), "D.N.F");
            }
            else
            {
                second = race_flow.standings[1].finish_ticks;
                results_two_time(text, sizeof(text), results_two_label(labels, 1), results_two_label(labels, 5), second);
            }
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)first < (sint32)second ? 2 : 3));
            results_two_center(text, 128);
            break;
        case 3:
            race_font_set_color(2);
            snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 0), results_two_label(labels, 4), (sint32)race_results.first_score);
            results_two_center(text, 64);
            snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 1), results_two_label(labels, 4), (sint32)race_results.second_score);
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)race_results.second_score < (sint32)race_results.first_score ? 2 : 3));
            results_two_center(text, 128);
            break;
        case 4:
            race_font_set_color(2);
            first = race_flow.standings[0].finish_ticks;
            second = race_flow.standings[1].finish_ticks;
            results_two_time(text, sizeof(text), results_two_label(labels, 0), results_two_label(labels, 5), first);
            results_two_center(text, 64);
            results_two_time(text, sizeof(text), results_two_label(labels, 1), results_two_label(labels, 5), second);
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)first < (sint32)second ? 2 : 3));
            results_two_center(text, 128);
            break;
        case 5:
            for (index = 0; index < 2; ++index)
            {
                if (!(vehicle_damage[index].flags & 1))
                    first += results_two_score(index);
            }
            count = race_config.vehicle_count;
            for (index = 2; (sint32)index < count; ++index)
            {
                if (!(vehicle_damage[index].flags & 1))
                    second += results_two_score(index);
            }
            race_font_set_color(2);
            snprintf(text, sizeof(text), "%s: %d", results_two_label(labels, 6), (sint32)first);
            results_two_center(text, 64);
            snprintf(text, sizeof(text), "%s: %d", results_two_label(labels, 7), (sint32)second);
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)second < (sint32)first ? 8 : 9));
            results_two_center(text, 128);
            break;
        case 6:
            race_font_set_color(2);
            if (vehicle_damage[0].flags & 1)
                snprintf(text, sizeof(text), "%s %s : %s", results_two_label(labels, 0), results_two_label(labels, 4), "D.N.F");
            else
            {
                first = results_two_score(0);
                snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 0), results_two_label(labels, 4), (sint32)first);
            }
            results_two_center(text, 64);
            if (vehicle_damage[1].flags & 1)
                snprintf(text, sizeof(text), "%s %s : %s", results_two_label(labels, 1), results_two_label(labels, 4), "D.N.F");
            else
            {
                second = results_two_score(1);
                snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 1), results_two_label(labels, 4), (sint32)second);
            }
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)second < (sint32)first ? 2 : 3));
            results_two_center(text, 128);
            break;
    }
    race_font_set_color(0);
    width = race_text_measure(5, results_press[game_settings.language]);
    race_text_draw(5, results_two_half(320 - width), 200, results_press[game_settings.language]);
    race_font_set_color(8);
    race_text_draw(5, (sint32)(results_two_half(320 - width) + width + 4), 200, "X");
    return (pad_inputs[0].pressed & 0x4000) != 0;
}
