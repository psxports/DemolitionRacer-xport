#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"

HUD_POPUPS hud_popups;

static const char *const hud_popup_messages[14][5] = {
    {"90 SPIN", "ROTATION DE 90", "GIRO DE 90", "90-DREHUNG", "ROTAZIONE 90"},
    {"HALF SPIN", "DEMI-TOUR", "GIRO DE 180", "HALBE DREHUNG", "MEZZA ROTAZIONE"},
    {"270 SPIN", "ROTATION DE 270", "GIRO DE 270", "270-DREHUNG", "ROTAZIONE 270"},
    {"360 SPIN", "ROTATION DE 360", "GIRO DE 360", "360-DREHUNG", "ROTAZIONE 360"},
    {"WALL", "MUR", "MURO", "MAUER", "MURO"},
    {"HIT", "TOUCHE", "GETROFFEN", "GERAMMT", "COLPITO"},
    {"HIT", "TOUCHE", "GETROFFEN", "GERAMMT", "COLPITO"},
    {"HIT", "TOUCHE", "GETROFFEN", "GERAMMT", "COLPITO"},
    {"HIT", "TOUCHE", "GETROFFEN", "GERAMMT", "COLPITO"},
    {"KNOCK OFF PART", "NOT TRANSLATED", "NOT TRANSLATED", "NOT TRANSLATED", "NOT TRANSLATED"},
    {"START FIRE", "", "", "", ""},
    {"KILL CAR", "ELIMINER VOITURE", "DESTRUIR COCHE", "WAGEN ELIMINIEREN", "ELIMINA MACCHINA"},
    {"DEATH FROM ABOVE", "MORT GRATUITE", "MUERTE SUBITA", "WILLKuRLICHER TOD", "MORTE DALL'ALTO"},
    {"BONUS", "BONUS", "BONUS", "BONUS", "BONUS"}
};

static void hud_panel_link(POLY_FT4 *packet)
{
    AddPrim(frame_state.current->ot + 1u, packet);
}

static void hud_panel_digit(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 digit, uint32 step, uint32 width, uint32 height)
{
    uint32 u = texture->u + digit * step, v = texture->v;
    setUV4(packet, u, v, u + width, v, u, v + height, u + width, v + height);
}

void hud_draw_position(uint32 vehicle, uint32 port, uint32 flag)
{
    FUNCTION_MARKER(0x800A315Cu, "GAME.BIN");
    uint32 count = race_config.vehicle_count, rank, buffer = frame_state.buffer_index, i;
    if (!flag)
    {
        count -= r_u32(0x80064A34u);
        rank = race_flow.standings[vehicle].rank + 1u;
    }
    else
        rank = count - r_u32(0x80064A34u);
    for (i = 0u; i < 8u; ++i)
        hud_panel_link(hud_panel_packets.position_label + buffer + i * 2u);
    for (i = 0u; i < 2u; ++i)
    {
        uint32 quotient = (uint32)((sint32)count / 10), digit = count - quotient * 10u;
        const TEXTURE_RECORD *texture = hud_textures.numbers;
        POLY_FT4 *packet = hud_panel_packets.vehicle_count + buffer + i * 2u;
        hud_panel_digit(packet, texture, digit, 8u, 7u, texture->h);
        hud_panel_link(packet);
        count = quotient;
    }
    for (i = 0u; i < 2u; ++i)
    {
        uint32 quotient = (uint32)((sint32)rank / 10), digit = rank - quotient * 10u;
        const TEXTURE_RECORD *texture = hud_textures.bignum;
        POLY_FT4 *packet = hud_panel_packets.rank + buffer + i * 2u;
        hud_panel_digit(packet, texture, digit, 12u, 12u, 16u);
        hud_panel_link(packet);
        rank = quotient;
    }
    hud_panel_link(hud_panel_packets.count_separator + buffer);
    AddPrim(frame_state.current->ot + 1u, hud_backdrop + HUD_BG_RANK + buffer);
}




static const char *hud_panel_message(sint32 kind)
{
    if ((uint32)kind >= 14u || game_settings.language >= 5u)
        abort();
    return hud_popup_messages[kind][game_settings.language];
}

void hud_draw_popup(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A4D28u, "GAME.BIN");
    RACE_STANDING *standing = &race_flow.standings[vehicle];
    sint32 value = standing->pending_points, kind = standing->popup_kind;
    HUD_POPUP_STATE *state;
    const HUD_POPUP_PATH *layout;
    uint32 i;
    if (!value)
        return;
    if (port >= 2u || frame_state.buffer_index >= 2u)
        abort();
    state = hud_popups.state + port;
    layout = hud_popups.path + port;
    if (kind >= 0)
    {
        standing->popup_kind = -1;
        LoadImagePSX(&hud_palette.rect, kind == 13 ? hud_palette.filtered.word : hud_palette.normal.word);
        state->kind = (uint8)kind;
    }
    else
        kind = state->kind;
    if (state->serial != standing->score_tick)
    {
        state->x = (uint32)(sint32)(sint16)layout->start.x;
        state->y = (uint32)(sint32)(sint16)layout->start.y;
        state->serial = standing->score_tick;
        if (value < 0)
        {
            static const char pickup_icons[4][8] = {"shedsm", "reprsm", "", "damgsm"};
            uint32 icon = (uint32)(-6 - value);
            const TEXTURE_RECORD *texture;
            XASSERT(icon < 4u);
            if (icon >= 4u)
                abort();
            texture = texture_lookup(pickup_icons[icon]);
            for (i = 0u; (sint32)i < (sint32)(2u - race_config.last_local_player); ++i)
            {
                POLY_FT4 *packet;
                if (i + port >= 2u)
                    abort();
                packet = hud_popups.packet.icon + i + port;
                packet->p[0].attr = texture->clut;
                packet->p[1].attr = texture->tpage;
                {
                    uint32 u = texture->u, v = texture->v;
                    setUV4(packet, u, v, u + 48u, v, u, v + 48u, u + 48u, v + 48u);
                }
                packet->rgbc.code = (uint8)((packet->rgbc.code | 1u) & 253u);
            }
        }
        else if (kind >= 0)
        {
            const char *text = hud_panel_message(kind);
            uint32 length = (uint32)strlen(text);
            for (i = 0u; (sint32)i < (sint32)length; ++i)
            {
                uint32 character = (uint8)text[length - 1u - i], u, v, width;
                const TEXTURE_RECORD *texture = hud_textures.small2;
                POLY_FT4 *packet;
                if (character >= 98u)
                {
                    u = (character - 97u) * 8u;
                    v = 16u;
                }
                else if (character >= 65u)
                {
                    u = (character - 64u) * 8u;
                    v = 8u;
                }
                else
                {
                    u = character * 8u;
                    v = 0u;
                }
                if (character == 73u)
                {
                    width = 5u;
                    --u;
                }
                else if (character == 49u || character == 58u)
                {
                    width = 5u;
                    u -= 2u;
                }
                else
                    width = character == 32u ? 4u : 6u;
                packet = hud_popups.packet.glyph + port * 20u + i;
                packet->p[0].uv.u = (uint8)(texture->u + u);
                packet->p[0].uv.v = (uint8)(texture->v + v);
                packet->p[1].uv.u = (uint8)(texture->u + u + width);
                packet->p[1].uv.v = (uint8)(texture->v + v);
                packet->p[2].uv.u = (uint8)(texture->u + u);
                packet->p[2].uv.v = (uint8)(texture->v + v + 8u);
                packet->p[3].uv.u = (uint8)(texture->u + u + width);
                packet->p[3].uv.v = (uint8)(texture->v + v + 8u);
                if (!race_config.last_local_player)
                {
                    POLY_FT4 *mirror = hud_popups.packet.glyph + 20u + i;
                    mirror->p[0].uv.u = (uint8)(texture->u + u);
                    mirror->p[0].uv.v = (uint8)(texture->v + v);
                    mirror->p[1].uv.u = (uint8)(texture->u + u + width);
                    mirror->p[1].uv.v = (uint8)(texture->v + v);
                    mirror->p[2].uv.u = (uint8)(texture->u + u);
                    mirror->p[2].uv.v = (uint8)(texture->v + v + 8u);
                    mirror->p[3].uv.u = (uint8)(texture->u + u + width);
                    mirror->p[3].uv.v = (uint8)(texture->v + v + 8u);
                }
            }
        }
    }
    if ((sint32)state->x < (sint16)layout->end.x)
    {
        uint32 x = state->x + (uint32)(sint32)(sint16)layout->step;
        state->x = x;
        if ((sint16)layout->end.x < (sint32)x)
            state->x = (uint32)(sint32)(sint16)layout->end.x;
    }
    if ((sint16)layout->end.y < (sint32)state->y)
    {
        uint32 product = layout->slope * (state->x - (uint32)(sint32)(sint16)layout->start.x);
        sint32 y = (sint32)((uint32)((sint32)product / 4096) + (uint32)(sint32)(sint16)layout->start.y);
        state->y = (uint32)y;
        if (y < (sint16)layout->end.y)
            state->y = (uint32)(sint32)(sint16)layout->end.y;
    }
    if (value < 0)
    {
        POLY_FT4 *packet = hud_popups.packet.icon + frame_state.buffer_index;
        {
            uint32 x = state->x - 26u, y = state->y + 2u;
            setXY4(packet, x, y, x + 48u, y, x, y + 48u, x + 48u, y + 48u);
        }
        AddPrim(frame_state.current->ot + 1u, packet);
        return;
    }
    else
    {
        uint32 base = port ? 3u : 0u, spacing = 0u, number = (uint32)value;
        for (i = base; i < base + 3u; ++i)
        {
            uint32 quotient = (uint32)((sint32)number / 10), digit = number - quotient * 10u;
            POLY_FT4 *packet;
            const TEXTURE_RECORD *texture;
            number = quotient;
            if (i != base)
                spacing += !digit ? 22u : (digit == 1u || digit == 3u || digit == 5u) ? 17u : 20u;
            if ((i == base + 2u && value < 100) || (i == base + 1u && value < 10))
                break;
            packet = hud_popups.packet.digit + frame_state.buffer_index + i * 2u;
            {
                uint32 x = state->x - spacing, y = state->y;
                setXY4(packet, x, y, x + 25u, y, x, y + 28u, x + 25u, y + 28u);
            }
            texture = hud_textures.nums;
            {
                uint32 u = texture->u + digit * 25u, v = texture->v;
                setUV4(packet, u, v, u + 24u, v, u, v + 28u, u + 24u, v + 28u);
            }
            AddPrim(frame_state.current->ot + 1u, packet);
        }
    }
    {
        uint32 spacing = 0u;
        for (i = 0u; i < (uint32)strlen(hud_panel_message(kind)); ++i)
        {
            POLY_FT4 *packet = hud_popups.packet.glyph + frame_state.buffer_index * 20u + i;
            uint32 width = (uint32)packet->p[1].uv.u - (uint32)packet->p[0].uv.u;
            spacing += width;
            {
                uint32 x = state->x - spacing + 18u, y = state->y + 27u;
                setXY4(packet, x, y, x + width, y, x, y + 8u, x + width, y + 8u);
            }
            AddPrim(frame_state.current->ot + 1u, packet);
        }
    }
}

void hud_draw_points(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A5864u, "GAME.BIN");
    uint32 number = (uint32)(sint32)race_flow.standings[vehicle].points, buffer = frame_state.buffer_index, i;
    for (i = 0u; i < 6u; ++i)
        hud_panel_link(hud_panel_packets.points_label + buffer + i * 2u);
    for (i = 0u; i < 6u; ++i)
    {
        uint32 quotient = (uint32)((sint32)number / 10), digit = number - quotient * 10u;
        const TEXTURE_RECORD *texture = hud_textures.numbers;
        POLY_FT4 *packet = hud_panel_packets.points + buffer + i * 2u;
        hud_panel_digit(packet, texture, digit, 8u, 7u, texture->h);
        hud_panel_link(packet);
        number = quotient;
    }
    AddPrim(frame_state.current->ot + 1u, hud_backdrop + HUD_BG_POINTS + buffer);
    hud_draw_popup(vehicle, port);
}
