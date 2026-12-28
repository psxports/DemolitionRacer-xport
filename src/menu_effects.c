#include <stdlib.h>
#include <stdint.h>

#include "game.h"
#include "psx_gpu.h"

MENU_WAVE menu_wave;

static uint32 menu_wave_quotient(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (numerator != 0x80000000 || denominator != 0xFFFFFFFF));
    return (uint32)((sint32)numerator / (sint32)denominator);
}

void menu_wave_init(void)
{
    FUNCTION_MARKER(0x80094394, "PRES.BIN");
    uint32 index, u, v, bank, column, row;
    const TEXTURE_RECORD *texture;
    POLY_GT4 *packet;
    {
        sint32 registered = gpu_register_packet_range(&menu_wave, sizeof(menu_wave));
        XASSERT(registered);
    }
    texture = texture_lookup("ftest");
    u = texture->u;
    v = texture->v;
    for (bank = 0; bank < 2; ++bank)
    {
        for (index = 0; index < 30; ++index)
        {
            packet = &menu_wave.packet[bank][index];
            packet->p[1].attr = texture->tpage;
            setPolyGT4(packet);
            packet->p[0].attr = texture->clut;
        }
        for (row = 0; row < 5; ++row)
        {
            for (column = 0; column < 6; ++column)
            {
                uint32 left = u + column * 256 / 6;
                uint32 right = u + (column + 1) * 256 / 6 - 1;
                uint32 top = v + row * 24;
                uint32 bottom = top + 23;
                packet = &menu_wave.packet[bank][column * 5 + row];
                setUV4(packet, (uint8)left, (uint8)top, (uint8)right, (uint8)top, (uint8)left, (uint8)bottom, (uint8)right, (uint8)bottom);
            }
        }
    }
}

void menu_wave_draw(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x80094604, "PRES.BIN");
    uint16 grid_x[6][7], grid_y[6][7];
    uint8 shades[2][6][7];
    uint32 column;
    uint32 row;
    POLY_GT4 *packet = menu_wave.packet[frame_state.buffer_index];
    menu_wave.phase += 1;
    hd_flag((float)x, (float)y, menu_wave.phase);
    for (column = 0; column < 7; ++column)
    {
        for (row = 0; row < 6; ++row)
        {
            uint32 wave = rsin((sint32)(menu_wave.phase * 72 + column * 768 + row * 768));
            uint32 divisor;
            uint32 numerator;
            uint32 brightness;
            if ((sint32)wave < 0)
                wave += 63;
            wave = (sint32)wave >> 6;
            divisor = wave + 1280;
            numerator = rcos((sint32)(menu_wave.phase * 80 + column * 512 + row * 1024));
            numerator += (column * 2 - 6) * 28000;
            grid_x[row][column] = (uint16)(menu_wave_quotient(numerator, divisor) + x);
            numerator = rcos((sint32)(menu_wave.phase * 96 + column * 768 + row * 384));
            numerator += 0xFFFEC780 + row * 32000;
            grid_y[row][column] = (uint16)(menu_wave_quotient(numerator, divisor) + 120);
            brightness = 80 - wave & 255;
            shades[1][row][column] = (uint8)brightness;
            shades[0][row][column] = (uint8)(brightness >> 1);
        }
    }
    for (column = 0; column < 6; ++column)
    {
        for (row = 0; row < 5; ++row)
        {
            uint32 parity = column + row & 1;
            uint32 vertex;
            uint8 colors[4];
            packet->p[0].xy.x = (sint16)grid_x[row][column];
            packet->p[0].xy.y = (sint16)grid_y[row][column];
            packet->p[1].xy.x = (sint16)grid_x[row][column + 1];
            packet->p[1].xy.y = (sint16)grid_y[row][column + 1];
            packet->p[2].xy.x = (sint16)grid_x[row + 1][column];
            packet->p[2].xy.y = (sint16)grid_y[row + 1][column];
            packet->p[3].xy.x = (sint16)grid_x[row + 1][column + 1];
            packet->p[3].xy.y = (sint16)grid_y[row + 1][column + 1];
            colors[0] = (uint8)(80 + shades[parity][row][column]);
            colors[1] = (uint8)(80 + shades[parity][row][column + 1]);
            colors[2] = (uint8)(80 + shades[parity][row + 1][column]);
            colors[3] = (uint8)(80 + shades[parity][row + 1][column + 1]);
            for (vertex = 0; vertex < 4; ++vertex)
            {
                packet->p[vertex].rgbc.r = colors[vertex];
                packet->p[vertex].rgbc.g = colors[vertex];
                packet->p[vertex].rgbc.b = colors[vertex];
            }
            AddPrim(frame_state.current->ot + 200, packet);
            ++packet;
        }
    }
    AddPrim(frame_state.current->ot + 200, menu_wave.tail[frame_state.buffer_index]);
}

MENU_GRID menu_grid;

void menu_grid_init(void)
{
    FUNCTION_MARKER(0x80091040, "PRES.BIN");
    uint32 x, y, index;
    for (x = 0; (sint32)x < MENU_GRID_COLS; ++x)
    {
        for (y = 0; (sint32)y < MENU_GRID_ROWS; ++y)
        {
            menu_grid.cell[x + y * MENU_GRID_COLS] = 0;
        }
    }
    for (x = 0; (sint32)x < MENU_GRID_TYPES; ++x)
    {
        uint8 *count = menu_grid.remaining + x;
        *count = (uint8)MENU_GRID_PER_TYPE;
    }
    for (index = 0; (sint32)index < (sint32)(MENU_GRID_COLS * MENU_GRID_ROWS * 2u); ++index)
    {
        POLY_F4 *poly = &menu_grid.quad[index];
        setPolyF4(poly);
        setRGB0(poly, 0x40u, 0x40u, 0x40u);
    }
    for (index = 0; index < 2; ++index)
    {
        POLY_F3 *poly0 = &menu_grid.triangle[0][index];
        POLY_F3 *poly1 = &menu_grid.triangle[1][index];
        setPolyF3(poly0);
        setRGB0(poly0, 0x10u, 0xF0u, 0x10u);
        setPolyF3(poly1);
        setRGB0(poly1, 0x10u, 0xF0u, 0x10u);
    }
}
