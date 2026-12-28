#include <stdlib.h>
#include <string.h>

#include "game.h"

HUD_POPUPS hud_popups;

static const char *const hud_popup_messages[14][5] = {
    {"90 SPIN",          "ROTATION DE 90",   "GIRO DE 90",     "90-DREHUNG",        "ROTAZIONE 90"    },
    {"HALF SPIN",        "DEMI-TOUR",        "GIRO DE 180",    "HALBE DREHUNG",     "MEZZA ROTAZIONE" },
    {"270 SPIN",         "ROTATION DE 270",  "GIRO DE 270",    "270-DREHUNG",       "ROTAZIONE 270"   },
    {"360 SPIN",         "ROTATION DE 360",  "GIRO DE 360",    "360-DREHUNG",       "ROTAZIONE 360"   },
    {"WALL",             "MUR",              "MURO",           "MAUER",             "MURO"            },
    {"HIT",              "TOUCHE",           "GETROFFEN",      "GERAMMT",           "COLPITO"         },
    {"HIT",              "TOUCHE",           "GETROFFEN",      "GERAMMT",           "COLPITO"         },
    {"HIT",              "TOUCHE",           "GETROFFEN",      "GERAMMT",           "COLPITO"         },
    {"HIT",              "TOUCHE",           "GETROFFEN",      "GERAMMT",           "COLPITO"         },
    {"KNOCK OFF PART",   "NOT TRANSLATED",   "NOT TRANSLATED", "NOT TRANSLATED",    "NOT TRANSLATED"  },
    {"START FIRE",       "",                 "",               "",                  ""                },
    {"KILL CAR",         "ELIMINER VOITURE", "DESTRUIR COCHE", "WAGEN ELIMINIEREN", "ELIMINA MACCHINA"},
    {"DEATH FROM ABOVE", "MORT GRATUITE",    "MUERTE SUBITA",  "WILLKuRLICHER TOD", "MORTE DALL'ALTO" },
    {"BONUS",            "BONUS",            "BONUS",          "BONUS",             "BONUS"           },
};

static void hud_panel_link(POLY_FT4 *packet)
{
    AddPrim(frame_state.current->ot + 1, packet);
}

static void hud_panel_digit(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 digit, uint32 step, uint32 width, uint32 height)
{
    uint32 u = texture->u + digit * step, v = texture->v;
    setUV4(packet, u, v, u + width, v, u, v + height, u + width, v + height);
}

void hud_draw_position(uint32 vehicle, uint32 port, uint32 flag)
{
    FUNCTION_MARKER(0x800A315C, "GAME.BIN");
    uint32 count = race_config.vehicle_count, rank, buffer = frame_state.buffer_index, i;
    if (!flag)
    {
        count -= race_flow.retired_count;
        rank = race_flow.standings[vehicle].rank + 1;
    }
    else
        rank = count - race_flow.retired_count;
    for (i = 0; i < 8; ++i)
    {
        hud_panel_link(hud_panel_packets.position_label + buffer + i * 2);
    }
    for (i = 0; i < 2; ++i)
    {
        uint32 quotient = (sint32)count / 10, digit = count - quotient * 10;
        const TEXTURE_RECORD *texture = hud_textures.numbers;
        POLY_FT4 *packet = hud_panel_packets.vehicle_count + buffer + i * 2;
        hud_panel_digit(packet, texture, digit, 8, 7, texture->h);
        hud_panel_link(packet);
        count = quotient;
    }
    for (i = 0; i < 2; ++i)
    {
        uint32 quotient = (sint32)rank / 10, digit = rank - quotient * 10;
        const TEXTURE_RECORD *texture = hud_textures.bignum;
        POLY_FT4 *packet = hud_panel_packets.rank + buffer + i * 2;
        hud_panel_digit(packet, texture, digit, 12, 12, 16);
        hud_panel_link(packet);
        rank = quotient;
    }
    hud_panel_link(hud_panel_packets.count_separator + buffer);
    AddPrim(frame_state.current->ot + 1, hud_backdrop + HUD_BG_RANK + buffer);
}

static const char *hud_panel_message(sint32 kind)
{
    XASSERT((uint32)kind < 14 && game_settings.language < 5);
    return hud_popup_messages[kind][game_settings.language];
}

static void hud_draw_popup(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A4D28, "GAME.BIN");
    RACE_STANDING *standing = &race_flow.standings[vehicle];
    sint32 value = standing->pending_points, kind = standing->popup_kind;
    HUD_POPUP_STATE *state;
    const HUD_POPUP_PATH *layout;
    uint32 i;
    if (!value)
        return;
    XASSERT(port < 2 && frame_state.buffer_index < 2);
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
        state->x = layout->start.x;
        state->y = layout->start.y;
        state->serial = standing->score_tick;
        if (value < 0)
        {
            static const char pickup_icons[4][8] = {"shedsm", "reprsm", "", "damgsm"};
            uint32 icon = -6 - value;
            const TEXTURE_RECORD *texture;
            XASSERT(icon < 4u);
            XASSERT(icon < 4);
            texture = texture_lookup(pickup_icons[icon]);
            for (i = 0; (sint32)i < (sint32)(2 - race_config.last_local_player); ++i)
            {
                POLY_FT4 *packet;
                XASSERT(i + port < 2);
                packet = hud_popups.packet.icon + i + port;
                packet->p[0].attr = texture->clut;
                packet->p[1].attr = texture->tpage;
                {
                    uint32 u = texture->u, v = texture->v;
                    setUV4(packet, u, v, u + 48u, v, u, v + 48u, u + 48u, v + 48u);
                }
                packet->rgbc.code = (uint8)((packet->rgbc.code | 1) & 253);
            }
        }
        else if (kind >= 0)
        {
            const char *text = hud_panel_message(kind);
            uint32 length = (uint32)strlen(text);
            for (i = 0; (sint32)i < (sint32)length; ++i)
            {
                uint32 character = (uint8)text[length - 1 - i], u, v, width;
                const TEXTURE_RECORD *texture = hud_textures.small2;
                POLY_FT4 *packet;
                if (character >= 98)
                {
                    u = (character - 97) * 8;
                    v = 16;
                }
                else if (character >= 65)
                {
                    u = (character - 64) * 8;
                    v = 8;
                }
                else
                {
                    u = character * 8;
                    v = 0;
                }
                if (character == 73)
                {
                    width = 5;
                    --u;
                }
                else if (character == 49 || character == 58)
                {
                    width = 5;
                    u -= 2;
                }
                else
                    width = character == 32 ? 4 : 6;
                packet = hud_popups.packet.glyph + port * 20 + i;
                packet->p[0].uv.u = (uint8)(texture->u + u);
                packet->p[0].uv.v = (uint8)(texture->v + v);
                packet->p[1].uv.u = (uint8)(texture->u + u + width);
                packet->p[1].uv.v = (uint8)(texture->v + v);
                packet->p[2].uv.u = (uint8)(texture->u + u);
                packet->p[2].uv.v = (uint8)(texture->v + v + 8);
                packet->p[3].uv.u = (uint8)(texture->u + u + width);
                packet->p[3].uv.v = (uint8)(texture->v + v + 8);
                if (!race_config.last_local_player)
                {
                    POLY_FT4 *mirror = hud_popups.packet.glyph + 20 + i;
                    mirror->p[0].uv.u = (uint8)(texture->u + u);
                    mirror->p[0].uv.v = (uint8)(texture->v + v);
                    mirror->p[1].uv.u = (uint8)(texture->u + u + width);
                    mirror->p[1].uv.v = (uint8)(texture->v + v);
                    mirror->p[2].uv.u = (uint8)(texture->u + u);
                    mirror->p[2].uv.v = (uint8)(texture->v + v + 8);
                    mirror->p[3].uv.u = (uint8)(texture->u + u + width);
                    mirror->p[3].uv.v = (uint8)(texture->v + v + 8);
                }
            }
        }
    }
    if ((sint32)state->x < (sint16)layout->end.x)
    {
        uint32 x = state->x + layout->step;
        state->x = x;
        if ((sint16)layout->end.x < (sint32)x)
            state->x = layout->end.x;
    }
    if ((sint16)layout->end.y < (sint32)state->y)
    {
        sint32 y = (uint32)((sint32)(layout->slope * (state->x - ((sint16)layout->start.x))) / 4096) + (uint32)layout->start.y;
        state->y = y;
        if (y < layout->end.y)
            state->y = layout->end.y;
    }
    float path_y = layout->start.y + (float)(sint32)layout->slope * ((float)state->x - layout->start.x) / 4096.f;
    hd_popup(state->serial, (float)state->x, path_y < layout->end.y ? layout->end.y : path_y, (float)state->y);
    if (value < 0)
    {
        POLY_FT4 *packet = hud_popups.packet.icon + frame_state.buffer_index;
        {
            uint32 x = state->x - 26, y = state->y + 2;
            setXY4(packet, x, y, x + 48u, y, x, y + 48u, x + 48u, y + 48u);
        }
        AddPrim(frame_state.current->ot + 1, packet);
        return;
    }
    else
    {
        uint32 base = port ? 3 : 0, spacing = 0, number = value;
        for (i = base; i < base + 3; ++i)
        {
            uint32 quotient = (sint32)number / 10, digit = number - quotient * 10;
            POLY_FT4 *packet;
            const TEXTURE_RECORD *texture;
            number = quotient;
            if (i != base)
                spacing += !digit ? 22 : (digit == 1 || digit == 3 || digit == 5) ? 17 : 20;
            if (i == base + 2 && value < 100 || i == base + 1 && value < 10)
                break;
            packet = hud_popups.packet.digit + frame_state.buffer_index + i * 2;
            {
                uint32 x = state->x - spacing, y = state->y;
                setXY4(packet, x, y, x + 25u, y, x, y + 28u, x + 25u, y + 28u);
            }
            texture = hud_textures.nums;
            {
                uint32 u = texture->u + digit * 25, v = texture->v;
                setUV4(packet, u, v, u + 24u, v, u, v + 28u, u + 24u, v + 28u);
            }
            AddPrim(frame_state.current->ot + 1, packet);
        }
    }
    {
        uint32 spacing = 0;
        for (i = 0; i < (uint32)strlen(hud_panel_message(kind)); ++i)
        {
            POLY_FT4 *packet = hud_popups.packet.glyph + frame_state.buffer_index * 20 + i;
            uint32 width = packet->p[1].uv.u - packet->p[0].uv.u;
            spacing += width;
            {
                uint32 x = state->x - spacing + 18, y = state->y + 27;
                setXY4(packet, x, y, x + width, y, x, y + 8u, x + width, y + 8u);
            }
            AddPrim(frame_state.current->ot + 1, packet);
        }
    }
}

void hud_draw_points(uint32 vehicle, uint32 port)
{
    FUNCTION_MARKER(0x800A5864, "GAME.BIN");
    uint32 number = race_flow.standings[vehicle].points, buffer = frame_state.buffer_index, i;
    for (i = 0; i < 6; ++i)
    {
        hud_panel_link(hud_panel_packets.points_label + buffer + i * 2);
    }
    for (i = 0; i < 6; ++i)
    {
        uint32 quotient = (sint32)number / 10, digit = number - quotient * 10;
        const TEXTURE_RECORD *texture = hud_textures.numbers;
        POLY_FT4 *packet = hud_panel_packets.points + buffer + i * 2;
        hud_panel_digit(packet, texture, digit, 8, 7, texture->h);
        hud_panel_link(packet);
        number = quotient;
    }
    AddPrim(frame_state.current->ot + 1, hud_backdrop + HUD_BG_POINTS + buffer);
    hud_draw_popup(vehicle, port);
}
