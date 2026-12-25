#include <stdint.h>
#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

sint32 draft_agent3_missing_800437EC(uint32 angle);
sint32 draft_agent3_missing_8004388C(uint32 angle);

MENU_WAVE menu_wave;

static uint32 menu_wave_quotient(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u || (numerator == 0x80000000u && denominator == 0xFFFFFFFFu))
        abort();
    return (uint32)((int32_t)numerator / (int32_t)denominator);
}

void menu_wave_init(void)
{
    FUNCTION_MARKER(0x80094394u, "PRES.BIN");
    uint32 index, size, u, v, bank, column, row;
    const TEXTURE_RECORD *texture;
    uint8 *packet;
    if (!gpu_register_packet_range(&menu_wave, sizeof(menu_wave)))
        abort();
    for (index = 0u; index < 4u; ++index)
    {
        size = r_u32(0x800A3FE0u + index * 4u) * r_u32(0x800A3FF0u + index * 4u);
        w_u32(0x800AD798u + index * 4u, resource_heap_alloc_guest(size << 1));
    }
    texture = texture_lookup("ftest");
    u = texture->u;
    v = texture->v;
    for (bank = 0u; bank < 2u; ++bank)
    {
        for (index = 0u; index < 30u; ++index)
        {
            packet = (uint8 *)&menu_wave.packet[bank][index];
            xport_store_le16(packet + 26u, texture->tpage);
            xport_store_u8(packet + 3u, 12u);
            xport_store_u8(packet + 7u, 60u);
            xport_store_le16(packet + 14u, texture->clut);
        }
        for (row = 0u; row < 5u; ++row)
        {
            for (column = 0u; column < 6u; ++column)
            {
                uint32 left = u + column * 256u / 6u;
                uint32 right = u + (column + 1u) * 256u / 6u - 1u;
                uint32 top = v + row * 24u;
                uint32 bottom = top + 23u;
                packet = (uint8 *)&menu_wave.packet[bank][column * 5u + row];
                xport_store_u8(packet + 12u, (uint8)left);
                xport_store_u8(packet + 13u, (uint8)top);
                xport_store_u8(packet + 24u, (uint8)right);
                xport_store_u8(packet + 25u, (uint8)top);
                xport_store_u8(packet + 36u, (uint8)left);
                xport_store_u8(packet + 37u, (uint8)bottom);
                xport_store_u8(packet + 48u, (uint8)right);
                xport_store_u8(packet + 49u, (uint8)bottom);
            }
        }
    }
}

void menu_wave_draw(sint32 x, sint32 y)
{
    FUNCTION_MARKER(0x80094604u, "PRES.BIN");
    uint8 *frame_ot = NULL;
    uint16 grid_x[6][7], grid_y[6][7];
    uint8 shades[2][6][7];
    uint32 column;
    uint32 row;
    uint8 *packet = (uint8 *)&menu_wave.packet[frame_state.buffer_index];
    menu_wave.phase += 1u;
    for (column = 0u; column < 7u; ++column)
    {
        for (row = 0u; row < 6u; ++row)
        {
            uint32 wave = (uint32)draft_agent3_missing_8004388C(menu_wave.phase * 72u + column * 768u + row * 768u);
            uint32 divisor;
            uint32 numerator;
            uint32 brightness;
            if ((int32_t)wave < 0)
                wave += 63u;
            wave = (uint32)((int32_t)wave >> 6);
            divisor = wave + 1280u;
            numerator = (uint32)draft_agent3_missing_800437EC(menu_wave.phase * 80u + column * 512u + row * 1024u);
            numerator += (column * 2u - 6u) * 28000u;
            grid_x[row][column] = (uint16)(menu_wave_quotient(numerator, divisor) + (uint32)x);
            numerator = (uint32)draft_agent3_missing_800437EC(menu_wave.phase * 96u + column * 768u + row * 384u);
            numerator += 0xFFFEC780u + row * 32000u;
            grid_y[row][column] = (uint16)(menu_wave_quotient(numerator, divisor) + 120u);
            brightness = (80u - wave) & 255u;
            shades[1][row][column] = (uint8)brightness;
            shades[0][row][column] = (uint8)(brightness >> 1);
        }
    }
    for (column = 0u; column < 6u; ++column)
    {
        for (row = 0u; row < 5u; ++row)
        {
            uint32 parity = (column + row) & 1u;
            uint32 vertex;
            uint32 component;
            uint8 colors[4];
            xport_store_le16(packet + 8u, grid_x[row][column]);
            xport_store_le16(packet + 10u, grid_y[row][column]);
            xport_store_le16(packet + 20u, grid_x[row][column + 1u]);
            xport_store_le16(packet + 22u, grid_y[row][column + 1u]);
            xport_store_le16(packet + 32u, grid_x[row + 1u][column]);
            xport_store_le16(packet + 34u, grid_y[row + 1u][column]);
            xport_store_le16(packet + 44u, grid_x[row + 1u][column + 1u]);
            xport_store_le16(packet + 46u, grid_y[row + 1u][column + 1u]);
            colors[0] = (uint8)(80u + shades[parity][row][column]);
            colors[1] = (uint8)(80u + shades[parity][row][column + 1u]);
            colors[2] = (uint8)(80u + shades[parity][row + 1u][column]);
            colors[3] = (uint8)(80u + shades[parity][row + 1u][column + 1u]);
            for (vertex = 0u; vertex < 4u; ++vertex)
                for (component = 0u; component < 3u; ++component)
                    xport_store_u8(packet + 4u + vertex * 12u + component, colors[vertex]);
            frame_ot = (uint8 *)frame_state.current->ot;
            AddPrim((uint32 *)frame_ot + 200u, packet);
            packet += 52u;
        }
    }
    AddPrim((uint32 *)frame_ot + 200u, menu_wave.tail[frame_state.buffer_index]);
}
