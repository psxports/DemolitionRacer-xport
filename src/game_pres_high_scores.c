#include "draft_signatures.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern void menu_font_set_color(uint32 style);
extern void menu_text_draw(uint32 font, sint32 x, sint32 y, const char *text);



uint32 records_menu_update(void)
{
    FUNCTION_MARKER(0x8009017Cu, "PRES.BIN");
    static const uint32 titles[5] = {0x800A1CEC, 0x800A1CF8, 0x800A1D00, 0x800A1D08, 0x800A1D1C};
    static const uint32 title_bytes[5] = {11, 6, 8, 18, 8};
    HIGH_SCORE *const tables[5] = {high_scores.demolition, high_scores.chase, high_scores.chicken, high_scores.last_man_standing, high_scores.suicide};
    static const uint32 counts[5] = {10, 10, 10, 3, 3};
    uint32 selection = r_u32(0x800A1CE0), row, y = 64, title_record, index, count;
    HIGH_SCORE *record;
    uint32 time, minutes, seconds, denominator;
    uint8 title[18];
    char text[72];
    if (selection >= 5)
    {
        xport_message_error("Demolition Racer: records", "Invalid record category");
        abort();
    }
    if (selection < 5)
    {
        title_record = r_u32(0x800A980C);
        memcpy(title, psx_addr(titles[selection], title_bytes[selection]), title_bytes[selection]);
        for (index = 0; index < title_bytes[selection]; ++index)
            w_u8(title_record + 14 + index, title[index]);
    }
    record = tables[selection];
    count = counts[selection];
    for (row = 0; (sint32)row < (sint32)count; ++row, y += 12)
    {
        menu_font_set_color(2);
        menu_text_draw(0, 64, (sint32)y, (const char *)psx_addr(r_u32(0x800A1D98 + record->track * 4), 1u));
        selection = r_u32(0x800A1CE0);
        if (selection == 0 || selection == 3)
            snprintf(text, sizeof(text), "%d", (sint32)record->points);
        else
        {
            time = record->ticks * 100;
            denominator = frame_state.nominal_rate;
            denominator = (uint32)((sint32)(denominator + (denominator >> 31)) >> 1);
            if (!denominator || (time == 0x80000000 && denominator == 0xFFFFFFFF))
                abort();
            time = (uint32)((sint32)time / (sint32)denominator);
            minutes = (uint32)((sint32)time / 6000);
            time -= minutes * 6000;
            seconds = (uint32)((sint32)time / 100);
            time -= seconds * 100;
            /* The third field is the fifth argument in the original call */
            snprintf(text, sizeof(text), "%02d : %02d : %02d", (sint32)minutes, (sint32)seconds, (sint32)time);
        }
        menu_text_draw(0, 256, (sint32)y, text);
        snprintf(text, sizeof(text), "%s", record->name);
        menu_text_draw(0, 370, (sint32)y, text);
        ++record;
    }
    if ((pad_inputs[0].pressed & 0x20) && r_u32(0x800A1CE0) < 4)
    {
        sub_8001D01C(2);
        w_u32(0x800A1CE0, r_u32(0x800A1CE0) + 1);
    }
    if ((pad_inputs[0].pressed & 0x80) && (sint32)r_u32(0x800A1CE0) > 0)
    {
        sub_8001D01C(2);
        w_u32(0x800A1CE0, r_u32(0x800A1CE0) - 1);
    }
    if (!(pad_inputs[0].pressed & 0x5000))
        return 0;
    sub_8001D01C(0);
    return 1;
}
