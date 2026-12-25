#include "draft_signatures.h"
#include <stdio.h>
#include <string.h>

#define R32(a) (*(uint32 *)psx_addr((a), 4))
#define R16(a) (*(uint16 *)psx_addr((a), 2))
#define R8(a) (*(uint8 *)psx_addr((a), 1))

static sint32 results_two_half(uint32 value)
{
    return (sint32)(value + (value >> 31)) >> 1;
}

static const char *results_two_label(uint32 labels[10][5], uint32 index)
{
    return (const char *)psx_addr(labels[index][game_settings.language], 1);
}

static void results_two_center(const char *text, sint32 y)
{
    uint32 index = 0, width = 0;
    /* Native text adapter for the complete 80020A14 glyph lookup */
    while (text[index])
    {
        width += ((const uint8 *)&race_fonts)[5u * sizeof(FONT_METRIC) + (uint8)((uint8)text[index] - 32) + 16u];
        ++index;
    }
    width += index;
    race_text_draw(5, results_two_half(320 - width), y, text);
}

static uint32 results_two_score(uint32 vehicle)
{
    uint32 points = race_result_points(vehicle);
    return points * R32(0x8005A740 + (uint32)race_flow.standings[vehicle].rank * 4);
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

uint32 sub_800272F0(void)
{
    static const uint32 tables[10] = {0x800113C8, 0x80011418, 0x80011498, 0x80011518, 0x8001152C, 0x800111C8, 0x800115C4, 0x8001166C, 0x800116F0, 0x80011774};
    uint32 labels[10][5], prompt[5], index, language, first = 0, second = 0, width, text_address;
    sint32 count;
    char text[64];
    for (index = 0; index < 10; ++index)
        for (language = 0; language < 5; ++language)
            labels[index][language] = R32(tables[index] + language * 4);
    switch (game_selection.mode)
    {
        case 1:
        case 2:
            race_font_set_color(2);
            if (vehicle_damage[0].flags & 1)
            {
                first = 0x07FFFFFF;
                snprintf(text, sizeof(text), "%s : %s", results_two_label(labels, 0), (const char *)psx_addr(0x8006500C, 1));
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
                snprintf(text, sizeof(text), "%s : %s", results_two_label(labels, 1), (const char *)psx_addr(0x8006500C, 1));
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
            snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 0), results_two_label(labels, 4), (sint32)R32(0x80064EC8));
            results_two_center(text, 64);
            snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 1), results_two_label(labels, 4), (sint32)R32(0x80064ECC));
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)R32(0x80064ECC) < (sint32)R32(0x80064EC8) ? 2 : 3));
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
            count = (sint32)race_config.vehicle_count;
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
                snprintf(text, sizeof(text), "%s %s : %s", results_two_label(labels, 0), results_two_label(labels, 4), (const char *)psx_addr(0x8006500C, 1));
            else
            {
                first = results_two_score(0u);
                snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 0), results_two_label(labels, 4), (sint32)first);
            }
            results_two_center(text, 64);
            if (vehicle_damage[1].flags & 1)
                snprintf(text, sizeof(text), "%s %s : %s", results_two_label(labels, 1), results_two_label(labels, 4), (const char *)psx_addr(0x8006500C, 1));
            else
            {
                second = results_two_score(1u);
                snprintf(text, sizeof(text), "%s %s : %d", results_two_label(labels, 1), results_two_label(labels, 4), (sint32)second);
            }
            results_two_center(text, 96);
            strcpy(text, results_two_label(labels, (sint32)second < (sint32)first ? 2 : 3));
            results_two_center(text, 128);
            break;
    }
    for (language = 0; language < 5; ++language)
        prompt[language] = R32(0x80011120 + language * 4);
    race_font_set_color(0);
    width = race_text_measure(5, (const char *)psx_addr(prompt[game_settings.language], 1u));
    text_address = prompt[game_settings.language];
    race_text_draw(5, results_two_half(320 - width), 200, (const char *)psx_addr(text_address, 1));
    race_font_set_color(8);
    race_text_draw(5, (sint32)((uint32)results_two_half(320 - width) + width + 4), 200, (const char *)psx_addr(0x80064F00, 1));
    return (pad_inputs[0].pressed & 0x4000) != 0;
}
