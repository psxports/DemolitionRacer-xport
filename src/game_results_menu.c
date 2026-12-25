#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"

#define R32(a) (*(uint32 *)psx_addr((a), 4))
#define R16(a) (*(uint16 *)psx_addr((a), 2))
#define R8(a) (*(uint8 *)psx_addr((a), 1))

static sint32 results_menu_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static void results_menu_center(const char *text, sint32 y)
{
    uint32 width = 0, index = 0;
    /* Adapt complete 80020A14 measurement to a native text pointer */
    while (text[index])
    {
        width += ((const uint8 *)&race_fonts)[5u * sizeof(FONT_METRIC) + (uint8)((uint8)text[index] - 32) + 16u];
        ++index;
    }
    width += index;
    race_text_draw(5, results_menu_half(320 - width), y, text);
}

static void results_menu_ordinal(char *text, size_t capacity, uint32 number, uint32 position, uint32 language)
{
    uint32 suffix = 0;
    snprintf(text, capacity, "%d", (sint32)number);
    switch (language)
    {
        case 0:
            suffix = position == 0 ? 0x80064F08 : position == 1 ? 0x80064F0C : position == 2 ? 0x80064F10 : 0x80064F14;
            break;
        case 1:
            suffix = position == 0 ? 0x80064F18 : 0x80064F1C;
            break;
        case 2:
        case 4:
            suffix = 0x80064F20;
            break;
        case 3:
            suffix = 0x80064F24;
            break;
    }
    if (suffix)
        strcat(text, (const char *)psx_addr(suffix, 1));
}

uint32 sub_800286BC(void)
{
    uint32 route_idx;
    static const uint32 tables[11] = {0x800117FC, 0x8001183C, 0x8001185C, 0x80011890, 0x800118B0, 0x80011178, 0x800118E0, 0x80011950, 0x800119BC, 0x80011A20, 0x80011A34};
    static const uint8 ordinary[4] = {5, 7, 6, 8};
    static const uint8 success[4] = {5, 6, 8, 10};
    static const uint8 failure[4] = {4, 6, 8, 10};
    uint32 labels[11][5], table, language, threshold = 0, count = 4, base = 10, index, mode, position;
    const uint8 *items = ordinary;
    char text[64];
    size_t length;
    for (table = 0; table < 11; ++table)
        for (language = 0; language < 5; ++language)
            labels[table][language] = R32(tables[table] + language * 4);
    if (R32(0x80064ED8) == 1)
    {
        R8(0x80065028) = 0;
        R32(0x80064ED8) = 0;
    }
    mode = game_selection.mode;
    if (mode == 8)
        threshold = 4;
    else if (mode == 9)
        threshold = 2;
    if ((sint32)mode >= 7 && (sint32)mode < 12)
    {
        R32(0x80064ED4) = (sint32)threshold >= (sint32)R32(0x80064ED0);
        if (R32(0x80064ED4) == 1)
        {
            route_idx = 1u + (game_selection.mode << 4) + league_session.stage;
            if (route_idx >= sizeof(track_routes))
                abort();
            if (track_routes[route_idx] == 255)
            {
                mode = game_selection.mode;
                R32(0x80064BE0) = mode;
                progress_unlock_league(mode);
            }
        }
        if (R32(0x80064ED4) == 1)
        {
            race_font_set_color(5);
            position = labels[0][game_settings.language];
            {
                uint32 width = race_text_measure(5, (const char *)psx_addr(position, 1u));
                race_text_draw(5, results_menu_half(320 - width), 32, (const char *)psx_addr(labels[0][game_settings.language], 1));
            }
            items = success;
        }
        else
        {
            race_font_set_color(0);
            position = labels[1][game_settings.language];
            {
                uint32 width = race_text_measure(5, (const char *)psx_addr(position, 1u));
                race_text_draw(5, results_menu_half(320 - width), 32, (const char *)psx_addr(labels[1][game_settings.language], 1));
            }
            items = failure;
        }
        length = (size_t)snprintf(text, sizeof(text), "%s ", (const char *)psx_addr(labels[2][game_settings.language], 1));
        position = R32(0x80064ED0);
        results_menu_ordinal(text + length, sizeof(text) - length, position + 1, position, game_settings.language);
        results_menu_center(text, 44);
        length = (size_t)snprintf(text, sizeof(text), "%s ", (const char *)psx_addr(labels[3][game_settings.language], 1));
        results_menu_ordinal(text + length, sizeof(text) - length, threshold | 1, threshold, game_settings.language);
        results_menu_center(text, 56);
        count = 4;
        base = 0;
    }
    for (index = 0; index < count; ++index)
    {
        race_font_set_color(R8(0x80065028) == index ? 1 : 2);
        strcpy(text, (const char *)psx_addr(labels[items[index]][game_settings.language], 1));
        results_menu_center(text, 85 + (sint32)index * 14);
    }
    if ((pad_inputs[0].pressed & 0x40) && R8(0x80065028) < count - 1)
        ++R8(0x80065028);
    if ((pad_inputs[0].pressed & 0x10) && R8(0x80065028))
        --R8(0x80065028);
    if (pad_inputs[0].pressed & 0x4000)
    {
        /* Preserve command IDs after removing the league LOAD/SAVE item */
        index = R8(0x80065028);
        return base + index + 1 + (base == 0 && index >= 3);
    }
    return base;
}
