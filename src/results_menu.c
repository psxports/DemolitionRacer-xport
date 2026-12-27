#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"

static sint32 results_menu_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static void results_menu_center(const char *text, sint32 y)
{
    uint32 width = race_text_measure(5, text);
    race_text_draw(5, results_menu_half(320 - width), y, text);
}

void results_format_place(char *text, size_t capacity, uint32 number, uint32 position)
{
    const char *suffix = NULL;
    switch (game_settings.language)
    {
        case 0:
            suffix = position == 0 ? "ST" : position == 1 ? "ND" : position == 2 ? "RD" : "TH";
            break;
        case 1:
            suffix = position == 0 ? "ER" : "EME";
            break;
        case 2:
        case 4:
            suffix = "l";
            break;
        case 3:
            suffix = ".";
            break;
    }
    snprintf(text, capacity, "%d%s", (sint32)number, suffix ? suffix : "");
}

uint32 results_menu(void)
{
    FUNCTION_MARKER(0x800286BC, "SLUS_009.69");
    uint32 route_idx;
    static const char *const labels[11][5] = {
        {"CONGRATULATIONS!",                           "FELICITATIONS",       "ENHORABUENA",       "BRAVO",               "CONGRATULAZIONI"},
        {"SORRY, YOUR TOTAL SCORE WASN'T GOOD ENOUGH", "FRENCH",              "SPANISH",           "GERMAN",              "ITALIAN"        },
        {"YOU PLACED",                                 "FRENCH",              "SPANISH",           "GERMAN",              "ITALIAN"        },
        {"YOU NEEDED TO FINISH AT LEAST",              "FRENCH",              "SPANISH",           "GERMAN",              "ITALIAN"        },
        {"RACE AGAIN",                                 "FRENCH",              "SPANISH",           "GERMAN",              "ITALIAN"        },
        {"CONTINUE",                                   "CONTINUER",           "CONTINUAR",         "WEITER",              "CONTINUA"       },
        {"REPLAY",                                     "REJOUER",             "REPETICIyN",        "WIEDERHOLUNG",        "REPLAY"         },
        {"RESTART RACE",                               "REDEMARRER COURSE",   "REINICIAR CARRERA", "RENNEN NEU STARTEN",  "RICOMINCIA GARA"},
        {"VIEW RESULTS",                               "AFFICHER RESULTATS",  "VER RESULTADOS",    "ERGEBNISSE ANZEIGEN", "VEDI RISULTATI" },
        {"LOAD/SAVE",                                  "CHARGER/ENREGISTRER", "CARGAR/GUARDAR",    "LADEN/SPEICHERN",     "CARICA/SALVA"   },
        {"QUIT",                                       "QUITTER",             "SALIR",             "BEENDEN",             "ESCI"           },
    };
    static const uint8 ordinary[4] = {5, 7, 6, 8};
    static const uint8 success[4] = {5, 6, 8, 10};
    static const uint8 failure[4] = {4, 6, 8, 10};
    uint32 threshold = 0, count = 4, base = 10, index, position;
    const uint8 *items = ordinary;
    char text[64];
    size_t length;
    if (race_results.reset_menu == 1)
    {
        race_results.menu_choice = 0;
        race_results.reset_menu = 0;
    }
    if (game_selection.mode == 8)
        threshold = 4;
    else if (game_selection.mode == 9)
        threshold = 2;
    if ((sint32)game_selection.mode >= 7 && (sint32)game_selection.mode < 12)
    {
        race_results.qualified = (sint32)threshold >= (sint32)race_results.place;
        if (race_results.qualified == 1)
        {
            route_idx = 1 + (game_selection.mode << 4) + league_session.stage;
            XASSERT(route_idx < sizeof(track_routes));
            if (track_routes[route_idx] == 255)
            {
                menu_session.unlock_notice = game_selection.mode;
                progress_unlock_league(menu_session.unlock_notice);
            }
        }
        if (race_results.qualified == 1)
        {
            race_font_set_color(5);
            results_menu_center(labels[0][game_settings.language], 32);
            items = success;
        }
        else
        {
            race_font_set_color(0);
            results_menu_center(labels[1][game_settings.language], 32);
            items = failure;
        }
        length = (size_t)snprintf(text, sizeof(text), "%s ", labels[2][game_settings.language]);
        position = race_results.place;
        results_format_place(text + length, sizeof(text) - length, position + 1, position);
        results_menu_center(text, 44);
        length = (size_t)snprintf(text, sizeof(text), "%s ", labels[3][game_settings.language]);
        results_format_place(text + length, sizeof(text) - length, threshold | 1, threshold);
        results_menu_center(text, 56);
        count = 4;
        base = 0;
    }
    for (index = 0; index < count; ++index)
    {
        race_font_set_color(race_results.menu_choice == index ? 1 : 2);
        strcpy(text, labels[items[index]][game_settings.language]);
        results_menu_center(text, 85 + (sint32)index * 14);
    }
    if (pad_inputs[0].pressed & 0x40 && race_results.menu_choice < count - 1)
        ++race_results.menu_choice;
    if (pad_inputs[0].pressed & 0x10 && race_results.menu_choice)
        --race_results.menu_choice;
    if (pad_inputs[0].pressed & 0x4000)
    {
        /* Preserve command IDs after removing the league LOAD/SAVE item */
        return base + (uint32)race_results.menu_choice + 1 + (base == 0 && (uint32)race_results.menu_choice >= 3);
    }
    return base;
}
