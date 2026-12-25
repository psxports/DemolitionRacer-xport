#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

const HUD_LABELS hud_labels[5] = {
    {
        "NOT TRANSLATED",
        "NOT TRANSLATED",
        "WRONG WAY",
        "TIME",
        "POINTS",
        "POSITION",
        "   CARS ",
        "LAP",
        "FINAL LAP"
    },
    {
        "NOT TRANSLATED",
        "NOT TRANSLATED",
        "MAUVAISE DIRECTION",
        "TEMP",
        "POINTS",
        "POSITION",
        "VOITURES",
        "TOU",
        "DERNIER T"
    },
    {
        "NOT TRANSLATED",
        "NOT TRANSLATED",
        "CAMINO EQUIVOCADO",
        "TIEM",
        "PUNTUA",
        "POSICIyN",
        "COCHES\000\000",
        "VUE",
        "ULTIMA VU"
    },
    {
        "NOT TRANSLATED",
        "90 SPIN",
        "FALSCHE RICHTUNG",
        "ZEIT",
        "PUNKTE",
        "POSITION",
        "FAHRZEUG",
        "RUN",
        "LETZTE RU"
    },
    {
        "90 SPIN",
        "ROTATION DE 90",
        "SENSO SBAGLIATO",
        "TEMP",
        "PUNTI\000",
        "POSIZION",
        "AUTO\000\000\000\000",
        "GIR",
        "GIRO FINA"
    }
};

HUD_TEXTURES hud_textures;
HUD_TIMER hud_timer;
HUD_PANEL_PACKETS hud_panel_packets;
HUD_SPEED_PACKETS hud_speed_packets;
HUD_STATS_PACKETS hud_stats_packets;
POLY_F4 hud_backdrop[HUD_BG_COUNT];

typedef struct HUD_POPUP_ROUTE
{
    HUD_POINT start;
    HUD_POINT end;
    sint16 step;
} HUD_POPUP_ROUTE;

static const HUD_POPUP_ROUTE hud_popup_routes[5] = {
    {{168, 132}, {294, 46}, 4},
    {{170, 48}, {296, 32}, 4},
    {{170, 48}, {296, 32}, 4},
    {{88, 104}, {136, 36}, 3},
    {{88, 104}, {136, 36}, 3}
};

const HUD_LAYOUT *hud_layout;

static const HUD_LAYOUT hud_layouts[3] = {
    {
        {{236, 152}, {236, 152}},
        {{208, 197}, {208, 197}},
        {{219, 204}, {219, 204}},
        {{229, 210}, {229, 210}},
        {{252, 206}, {252, 206}},
        {{271, 187}, {271, 187}},
        {{274, 22}, {274, 22}},
        {{238, 34}, {238, 34}},
        {{235, 32}, {235, 32}},
        {{130, 22}, {130, 22}},
        {{175, 38}, {175, 38}},
        {{154, 38}, {154, 38}},
        {{147, 30}, {147, 30}},
        {{134, 31}, {134, 31}},
        {{16, 22}, {16, 22}},
        {{63, 38}, {63, 38}},
        {{31, 38}, {31, 38}},
        {{23, 30}, {23, 30}},
        {{21, 31}, {21, 31}},
        {{16, 48}, {16, 48}},
        {{262, 22}, {262, 22}},
        {{295, 34}, {295, 34}},
        {{235, 32}, {235, 32}},
        {{23, 211}, {23, 211}},
        {{20, 157}, {20, 157}},
        {{16, 58}, {16, 58}},
        {{80, 120}, {80, 120}}
    },
    {
        {{276, 72}, {276, 72}},
        {{248, 87}, {248, 87}},
        {{259, 94}, {259, 94}},
        {{269, 100}, {269, 100}},
        {{292, 96}, {292, 96}},
        {{301, 77}, {301, 77}},
        {{284, 28}, {284, 12}},
        {{248, 41}, {248, 25}},
        {{245, 39}, {245, 23}},
        {{50, 24}, {50, 8}},
        {{95, 40}, {95, 24}},
        {{74, 40}, {74, 24}},
        {{67, 32}, {67, 16}},
        {{54, 33}, {54, 17}},
        {{8, 24}, {8, 8}},
        {{55, 40}, {55, 24}},
        {{23, 40}, {23, 24}},
        {{15, 32}, {15, 16}},
        {{13, 33}, {13, 17}},
        {{8, 56}, {8, 40}},
        {{272, 24}, {272, 8}},
        {{305, 36}, {305, 20}},
        {{245, 34}, {245, 18}},
        {{11, 106}, {11, 106}},
        {{8, 52}, {8, 52}},
        {{8, 150}, {8, 150}},
        {{116, 60}, {116, 60}}
    },
    {
        {{116, 152}, {116, 152}},
        {{88, 197}, {88, 197}},
        {{99, 204}, {99, 204}},
        {{109, 210}, {109, 210}},
        {{132, 206}, {132, 206}},
        {{151, 187}, {151, 187}},
        {{129, 18}, {128, 18}},
        {{93, 31}, {93, 31}},
        {{88, 28}, {88, 28}},
        {{40, 18}, {40, 18}},
        {{80, 35}, {80, 35}},
        {{60, 35}, {60, 35}},
        {{55, 27}, {55, 27}},
        {{37, 28}, {37, 28}},
        {{6, 18}, {6, 18}},
        {{46, 35}, {46, 35}},
        {{14, 35}, {14, 35}},
        {{6, 27}, {6, 27}},
        {{1, 28}, {1, 28}},
        {{6, 48}, {6, 48}},
        {{106, 18}, {106, 18}},
        {{139, 30}, {139, 30}},
        {{87, 28}, {87, 28}},
        {{8, 216}, {8, 216}},
        {{5, 162}, {5, 162}},
        {{6, 56}, {6, 56}},
        {{36, 100}, {36, 100}}
    }
};

const HUD_PALETTE hud_palette_defaults = {{0, 0, 16, 1}};
HUD_PALETTE hud_palette;

/* Full GAME A22AC glyph coordinates and proportional widths */
static void hud_glyph_metrics(uint32 *u, uint32 *v, uint32 character, uint32 *width, uint32 proportional)
{
    FUNCTION_MARKER(0x800A22ACu, "GAME.BIN");
    uint32 c = character & 255u;
    if (c >= 98u)
    {
        *u = (c - 97u) << 3;
        *v = 16u;
    }
    else if (c >= 65u)
    {
        *u = (c - 64u) << 3;
        *v = 8u;
    }
    else
    {
        *u = c << 3;
        *v = 0u;
    }
    if (proportional != 0u)
    {
        if (c == 73u)
        {
            *width = 5u;
            *u -= 1u;
        }
        else if (c == 49u || c == 58u)
        {
            *width = 5u;
            *u -= 2u;
        }
        else if (c == 32u)
            *width = 4u;
        else
            *width = 6u;
    }
    else
    {
        *width = 6u;
        if (c == 58u)
            *u -= 2u;
        if (c == 49u)
            *u -= 2u;
    }
}

static uint32 hud_divide(uint32 numerator, uint32 denominator)
{
    if (denominator == 0u || (numerator == 0x80000000u && denominator == 0xFFFFFFFFu))
        abort();
    return (uint32)((int32_t)numerator / (int32_t)denominator);
}

/* Texture coordinates use the original descriptor byte fields */
static void hud_uv(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 left, uint32 right, uint32 top, uint32 bottom)
{
    setUV4(packet, texture->u + left, texture->v + top,
        texture->u + right, texture->v + top,
        texture->u + left, texture->v + bottom,
        texture->u + right, texture->v + bottom);
}

static void hud_xy(POLY_FT4 *packet, uint32 x, uint32 y, uint32 width, uint32 height)
{
    setXY4(packet, x, y, x + width, y, x, y + height, x + width, y + height);
}

static void hud_texture(POLY_FT4 *packet, const TEXTURE_RECORD *texture)
{
    packet->p[1].attr = texture->tpage;
    packet->p[0].attr = texture->clut;
}

static void hud_header(POLY_FT4 *packet)
{
    setPolyFT4(packet);
}

static void hud_rgb(void *packet, uint32 red, uint32 green, uint32 blue)
{
    setRGB0(packet, red, green, blue);
}



static void hud_glyph(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 character, uint32 *x, uint32 y, uint32 flags, uint32 yellow)
{
    uint32 u, v, width;
    hud_header(packet);
    hud_glyph_metrics(&u, &v, character, &width, 1u);
    hud_uv(packet, texture, u, u + width, v, v + 8u);
    *x += width;
    hud_xy(packet, *x, y, width, 8u);
    if (yellow != 0u)
        hud_rgb(packet, 128u, 128u, 0u);
    hud_texture(packet, texture);
    packet->rgbc.code = (uint8)((packet->rgbc.code & 0xFCu) | flags);
}

/* Full original GAME 9FB80 initialization before the two display-buffer loops */
static void hud_initial_state(void)
{
    const HUD_LAYOUT *layout;
    uint32 state = race_config.last_local_player, mode, first, last;
    HUD_POPUP_PATH *destination;
    const HUD_POPUP_ROUTE *source;
    const TEXTURE_RECORD *car_tex;
    if (state != 0u)
        layout = race_config.split_vertical == 0u ? hud_layouts + 1u : hud_layouts + 2u;
    else
        layout = hud_layouts;
    hud_layout = layout;
    hud_wrong_way.count[1] = 0u;
    hud_wrong_way.count[0] = 0u;
    hud_lap_flash.count[1] = 0u;
    hud_lap_flash.count[0] = 0u;
    hud_lap_flash.ticks[1] = 0u;
    hud_lap_flash.ticks[0] = 0u;
    hud_start.phase = 127u;
    w_u32(0x800C0B10u, 0u);
    w_u32(0x800C0B14u, 0u);
    hud_start.released = 0u;
    hud_start.done = 0u;
    hud_start.start_tick = 0u;
    hud_health_flash_tick = 0u;
    w_u32(0x800BEEB4u, 0u);
    race_clock.elapsed = 0u;
    hud_textures.numbers = texture_lookup("Numbers");
    hud_textures.small2 = texture_lookup("Small2");
    hud_textures.bignum = texture_lookup("bignum");
    hud_textures.nums = texture_lookup("nums");
    hud_textures.speed_unit = texture_lookup(race_options.metric_speed != 0u ? "Kph" : "Mph");
    hud_textures.gear = texture_lookup("GEAR");
    hud_textures.dial = texture_lookup("newdial");
    hud_textures.pad = texture_lookup("pad");
    car_tex = texture_lookup("CAR");
    mode = race_config.split_vertical;
    state = race_config.last_local_player;
    first = state * (mode * 2u + 1u);
    last = state * (mode * 2u + 2u);
    hud_textures.car = car_tex;
    if (first >= 5u || last >= 5u || (last >= first && last - first >= 2u))
        abort();
    destination = hud_popups.path;
    source = hud_popup_routes + first;
    if ((int32_t)last >= (int32_t)first)
    {
        do
        {
            uint32 rise, run;
            destination->start.x = source->start.x;
            destination->start.y = source->start.y;
            destination->end.x = source->end.x;
            destination->end.y = source->end.y;
            destination->step = source->step;
            rise = (uint32)(sint32)destination->end.y - (uint32)(sint32)destination->start.y;
            run = (uint32)(sint32)destination->end.x - (uint32)(sint32)destination->start.x;
            destination->slope = hud_divide(rise << 12, run);
            ++first;
            ++source;
            ++destination;
        } while ((int32_t)last >= (int32_t)first);
    }
}

/* Rectangle texture spans retain the original low-halfword narrowing */
static void hud_quad(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 x, uint32 y, uint32 width, uint32 height, uint32 left, uint32 right, uint32 bottom, uint32 flags)
{
    hud_header(packet);
    hud_uv(packet, texture, left, right, 0u, bottom);
    hud_xy(packet, x, y, width, height);
    hud_texture(packet, texture);
    packet->rgbc.code = (uint8)((packet->rgbc.code & 0xFCu) | flags);
}

/* Full original GAME 9FB80 two-buffer HUD packet construction */
uint32 hud_init(void)
{
    FUNCTION_MARKER(0x8009FB80u, "GAME.BIN");
    uint32 buffer, i, j;
    POLY_FT4 *packet;
    const TEXTURE_RECORD *texture;
    const HUD_LAYOUT *layout;
    uint32 x, y, count, color, mode;
    const uint8 *string;
    hud_initial_state();
    if (sizeof(POLY_FT4) != 40u || sizeof(POLY_F4) != 24u || sizeof(POLY_F3) != 20u || !gpu_register_packet_range(hud_start.go, sizeof(hud_start.go)) ||
        !gpu_register_packet_range(hud_start.light, sizeof(hud_start.light)) ||
        !gpu_register_packet_range(&hud_popups.packet, sizeof(hud_popups.packet)) ||
        !gpu_register_packet_range(&hud_timer, sizeof(hud_timer)) ||
        !gpu_register_packet_range(hud_backdrop, sizeof(hud_backdrop)) ||
        !gpu_register_packet_range(&hud_stats_packets, sizeof(hud_stats_packets)) ||
        !gpu_register_packet_range(&hud_panel_packets, sizeof(hud_panel_packets)) ||
        !gpu_register_packet_range(&hud_speed_packets, sizeof(hud_speed_packets)))
        abort();
    for (buffer = 0u; buffer < 2u; ++buffer)
    {
        layout = hud_layout;
        for (i = 0u; i < 2u; ++i)
        {
            POLY_F3 *needle = hud_speed_packets.needle + buffer + i * 2u;
            needle->rgbc.code = 0x20u;
            setlen(needle, 4u);
            hud_rgb(needle, 255u, 255u, 0u);
            needle->rgbc.code = (uint8)(needle->rgbc.code & 0xFDu);
            needle = hud_speed_packets.shadow + buffer + i * 2u;
            needle->rgbc.code = 0x20u;
            setlen(needle, 4u);
            hud_rgb(needle, 1u, 1u, 1u);
            needle->rgbc.code = (uint8)(needle->rgbc.code & 0xFDu);
        }
        texture = hud_textures.numbers;
        x = (uint32)(sint32)layout->speed[buffer].x;
        y = (uint32)(sint32)layout->speed[buffer].y;
        for (i = 0u; i < 3u; ++i)
            hud_quad(hud_speed_packets.digit + buffer + i * 2u, texture, x + (2u - i) * 9u, y, 8u, texture->h, 0u, 18u, texture->h + 255u, 3u);
        texture = hud_textures.speed_unit;
        hud_quad(hud_speed_packets.unit + buffer, texture, (uint32)(sint32)layout->speed_unit[buffer].x, (uint32)(sint32)layout->speed_unit[buffer].y, texture->w + 65535u, texture->h + 65535u, 0u, texture->w + 255u, texture->h + 255u, 3u);
        texture = hud_textures.gear;
        hud_quad(hud_speed_packets.gear + buffer, texture, (uint32)(sint32)layout->gear[buffer].x, (uint32)(sint32)layout->gear[buffer].y, 12u, texture->h, 0u, 12u, texture->h, 1u);
        texture = hud_textures.dial;
        hud_quad(hud_speed_packets.dial + buffer, texture, (uint32)(sint32)layout->dial[buffer].x, (uint32)(sint32)layout->dial[buffer].y, texture->w, texture->h, 0u, texture->w, texture->h, 3u);
        texture = hud_textures.pad;
        hud_quad(hud_speed_packets.pad + buffer, texture, (uint32)(sint32)layout->pad[buffer].x, (uint32)(sint32)layout->pad[buffer].y, texture->w, texture->h, 0u, texture->w, texture->h, 3u);
        texture = hud_textures.numbers;
        x = (uint32)(sint32)layout->vehicle_count[buffer].x;
        y = (uint32)(sint32)layout->vehicle_count[buffer].y;
        for (i = 0u; i < 2u; ++i)
            hud_quad(hud_panel_packets.vehicle_count + buffer + i * 2u, texture, x - i * 8u, y, 8u, 8u, 0u, 18u, texture->h + 255u, 1u);
        texture = hud_textures.numbers;
        x = (uint32)(sint32)layout->lap_limit[buffer].x;
        y = (uint32)(sint32)layout->lap_limit[buffer].y;
        mode = race_config.lap_count * 8u;
        packet = hud_panel_packets.lap_limit + buffer;
        hud_quad(packet, texture, x, y, 8u, 8u, mode, mode + 7u, texture->h + 255u, 0u);
        hud_rgb(packet, 128u, 128u, 128u);
        x = (uint32)(sint32)layout->time[buffer].x;
        y = (uint32)(sint32)layout->time[buffer].y;
        for (i = 0u; i < 8u; ++i)
        {
            POLY_FT4 *timer = hud_timer.digit + buffer + i * 2u;
            uint32 dx = x + i * 8u, bottom = texture->h + 255u;
            setPolyFT4(timer);
            setUV4(timer, texture->u, texture->v, texture->u + 18u, texture->v,
                texture->u, texture->v + bottom, texture->u + 18u, texture->v + bottom);
            setXY4(timer, dx, y, dx + 8u, y, dx, y + 8u, dx + 8u, y + 8u);
            timer->p[1].attr = texture->tpage;
            timer->p[0].attr = texture->clut;
            timer->rgbc.code = (uint8)((timer->rgbc.code & 0xFCu) | 1u);
        }
        x = (uint32)(sint32)layout->points[buffer].x;
        y = (uint32)(sint32)layout->points[buffer].y;
        for (i = 0u; i < 6u; ++i)
            hud_quad(hud_panel_packets.points + buffer + i * 2u, texture, x - i * 8u, y, 8u, 8u, 0u, 18u, texture->h + 255u, 1u);
        x = (uint32)(sint32)layout->rank[buffer].x;
        y = (uint32)(sint32)layout->rank[buffer].y;
        for (i = 0u; i < 2u; ++i)
        {
            texture = texture_lookup("bignum");
            hud_textures.bignum = texture;
            hud_quad(hud_panel_packets.rank + buffer + i * 2u, texture, x - i * 11u, y, 13u, 16u, 0u, 11u, texture->h + 255u, 1u);
        }
        texture = hud_textures.nums;
        color = texture->clut;
        hud_palette.rect.x = (sint16)(uint16)((color & 63u) << 4);
        hud_palette.rect.y = (sint16)(uint16)((int32_t)(color << 16) >> 22);
        StoreImage(&hud_palette.rect, hud_palette.normal.word);
        for (i = 0u; i < 6u; ++i)
        {
            POLY_FT4 *popup = hud_popups.packet.digit + buffer + i * 2u;
            setPolyFT4(popup);
            popup->p[0].attr = (uint16)color;
            popup->p[1].attr = texture->tpage;
            popup->rgbc.code = (uint8)((popup->rgbc.code | 1u) & 0xFDu);
        }
        {
            POLY_FT4 *popup = hud_popups.packet.icon + buffer;
            popup->rgbc.code = 0x2Du;
            setlen(popup, 9u);
            setRGB0(popup, 192u, 192u, 192u);
        }
        for (i = 0u; i < 20u; ++i)
        {
            POLY_FT4 *popup = hud_popups.packet.glyph + buffer * 20u + i;
            setPolyFT4(popup);
            texture = hud_textures.small2;
            popup->p[1].attr = texture->tpage;
            popup->p[0].attr = texture->clut;
            popup->rgbc.code = (uint8)((popup->rgbc.code | 1u) & 0xFDu);
            setRGB0(popup, 128u, 128u, 128u);
        }
        texture = hud_textures.bignum;
        packet = hud_panel_packets.lap + buffer;
        hud_quad(packet, texture, (uint32)(sint32)layout->lap[buffer].x, (uint32)(sint32)layout->lap[buffer].y, 13u, 16u, 12u, 23u, texture->h + 255u, 0u);
        hud_rgb(packet, 128u, 128u, 128u);
        texture = hud_textures.small2;
        for (j = 0u; j < 8u; ++j)
            for (i = 0u; i < 5u; ++i)
            {
                POLY_FT4 *stats = hud_stats_packets.lap_times + buffer * 5u + j * 10u + i;
                setPolyFT4(stats);
                stats->p[1].attr = texture->tpage;
                stats->p[0].attr = texture->clut;
                stats->rgbc.code = (uint8)((stats->rgbc.code | 1u) & 0xFDu);
            }
        for (i = 0u; i < 4u; ++i)
        {
            POLY_FT4 *stats = hud_stats_packets.health_text + buffer + i * 2u;
            setPolyFT4(stats);
            stats->p[1].attr = texture->tpage;
            stats->p[0].attr = texture->clut;
            stats->rgbc.code = (uint8)((stats->rgbc.code | 1u) & 0xFDu);
        }
        x = (uint32)(sint32)layout->message[buffer].x;
        y = (uint32)(sint32)layout->message[buffer].y;
        if (game_settings.language >= 5u)
            abort();
        string = (const uint8 *)hud_labels[game_settings.language].message;
        count = (uint32)strlen((const char *)string);
        if (count > 14u)
            abort();
        if ((int32_t)count > 0)
            for (i = 0u; i < count; ++i)
                hud_glyph(hud_panel_packets.message + buffer + i * 2u, texture, string[i], &x, y, 0u, 1u);
        x = (uint32)(sint32)layout->time_label[buffer].x;
        y = (uint32)(sint32)layout->time_label[buffer].y;
        string = hud_labels[game_settings.language].time;
        for (i = 0u; i < 4u; ++i)
        {
            POLY_FT4 *timer = hud_timer.label + buffer + i * 2u;
            uint32 character = string[i], u, v, width;
            setPolyFT4(timer);
            hud_glyph_metrics(&u, &v, character, &width, 1u);
            setUV4(timer, texture->u + u, texture->v + v,
                texture->u + u + width, texture->v + v,
                texture->u + u, texture->v + v + 8u,
                texture->u + u + width, texture->v + v + 8u);
            x += width;
            setXY4(timer, x, y, x + width, y, x, y + 8u, x + width, y + 8u);
            timer->p[1].attr = texture->tpage;
            timer->p[0].attr = texture->clut;
            timer->rgbc.code = (uint8)((timer->rgbc.code & 0xFCu) | 1u);
        }
        x = (uint32)(sint32)layout->count_separator[buffer].x;
        y = (uint32)(sint32)layout->count_separator[buffer].y;
        hud_glyph(hud_panel_packets.count_separator + buffer, texture, 47u, &x, y, 1u, 0u);
        x = (uint32)(sint32)layout->lap_separator[buffer].x;
        y = (uint32)(sint32)layout->lap_separator[buffer].y;
        hud_glyph(hud_panel_packets.lap_separator + buffer, texture, 47u, &x, y, 0u, 0u);
        hud_rgb(hud_panel_packets.lap_separator + buffer, 128u, 128u, 128u);
        x = (uint32)(sint32)layout->points_label[buffer].x;
        y = (uint32)(sint32)layout->points_label[buffer].y;
        string = hud_labels[game_settings.language].points;
        for (i = 0u; i < 6u; ++i)
            hud_glyph(hud_panel_packets.points_label + buffer + i * 2u, texture, string[i], &x, y, 1u, 0u);
        x = (uint32)(sint32)layout->position_label[buffer].x;
        y = (uint32)(sint32)layout->position_label[buffer].y;
        mode = game_selection.mode;
        string = (mode - 3u) < 2u ? hud_labels[game_settings.language].cars : hud_labels[game_settings.language].position;
        for (i = 0u; i < 8u; ++i)
            hud_glyph(hud_panel_packets.position_label + buffer + i * 2u, texture, string[i], &x, y, 1u, 0u);
        x = (uint32)(sint32)layout->lap_label[buffer].x;
        y = (uint32)(sint32)layout->lap_label[buffer].y;
        string = hud_labels[game_settings.language].lap;
        for (i = 0u; i < 3u; ++i)
            hud_glyph(hud_panel_packets.lap_label + buffer + i * 2u, texture, string[i], &x, y, 1u, 0u);
        x = (uint32)(sint32)layout->final_lap_label[buffer].x;
        y = (uint32)(sint32)layout->final_lap_label[buffer].y;
        string = hud_labels[game_settings.language].final_lap;
        for (i = 0u; i < 9u; ++i)
        {
            packet = hud_panel_packets.final_lap_label + buffer + i * 2u;
            hud_glyph(packet, texture, string[i], &x, y, 0u, 0u);
            hud_rgb(packet, 128u, 128u, 128u);
        }
        for (i = 0u; i < 4u; ++i)
        {
            const HUD_POINT *background[4] = {layout->lap_bg, layout->time_bg, layout->points_bg, layout->rank_bg};
            static const uint32 widths[4] = {36u, 70u, 70u, 50u};
            static const uint32 heights[4] = {16u, 11u, 11u, 16u};
            POLY_F4 *background_packet = hud_backdrop + buffer + i * 2u;
            background_packet->rgbc.code = 0x28u;
            setlen(background_packet, 5u);
            setRGB0(background_packet, 10u, 10u, 10u);
            setSemiTrans(background_packet, 1);
            x = (uint32)(sint32)background[i][buffer].x;
            y = (uint32)(sint32)background[i][buffer].y;
            setXY4(background_packet, x, y, x + widths[i], y,
                x, y + heights[i], x + widths[i], y + heights[i]);
        }
        texture = hud_textures.car;
        for (i = 0u; i < 3u; ++i)
        {
            POLY_FT4 *stats = hud_stats_packets.health + buffer + i * 2u;
            uint32 right, lower;
            setPolyFT4(stats);
            right = texture->w + 255u;
            lower = texture->h + 255u;
            setUV4(stats, texture->u, texture->v, texture->u + right, texture->v,
                texture->u, texture->v + lower, texture->u + right, texture->v + lower);
            setRGB0(stats, 128u, i == 0u ? 128u : 0u, i == 0u ? 128u : 0u);
            stats->p[1].attr = texture->tpage;
            stats->p[0].attr = texture->clut;
            stats->rgbc.code = (uint8)((stats->rgbc.code & 0xFEu) | 2u);
        }
    }
    texture = texture_lookup("Go");
    hud_textures.go = texture;
    for (i = 0u; i < 4u; ++i)
    {
        POLY_FT4 *start_packet = hud_start.go + i;
        setPolyFT4(start_packet);
        setUV4(start_packet, texture->u, texture->v,
            (uint8)(texture->u + texture->w + 255u), texture->v,
            texture->u, (uint8)(texture->v + texture->h + 255u),
            (uint8)(texture->u + texture->w + 255u), (uint8)(texture->v + texture->h + 255u));
        start_packet->p[1].attr = texture->tpage;
        start_packet->p[0].attr = texture->clut;
        start_packet->rgbc.code = (uint8)((start_packet->rgbc.code | 1u) & 0xFDu);
    }
    texture = texture_lookup("Lighton");
    hud_textures.lighton = texture;
    for (i = 0u; i < 24u; ++i)
    {
        POLY_FT4 *start_packet = hud_start.light + i;
        setPolyFT4(start_packet);
        setUV4(start_packet, texture->u, texture->v,
            (uint8)(texture->u + texture->w), texture->v,
            texture->u, (uint8)(texture->v + texture->h),
            (uint8)(texture->u + texture->w), (uint8)(texture->v + texture->h));
        start_packet->p[1].attr = texture->tpage;
        start_packet->p[0].attr = texture->clut;
        start_packet->rgbc.code = (uint8)((start_packet->rgbc.code & 0xFEu) | 2u);
    }
    for (i = 0u; i < 3u; ++i)
        for (j = 0u; j < 4u; ++j)
            setRGB0(hud_start.light + i + j * 6u, 240u, 50u, 50u);
    for (i = 3u; i < 6u; ++i)
        for (j = 0u; j < 4u; ++j)
            setRGB0(hud_start.light + i + j * 6u, 20u, 130u, 20u);
    for (i = 0u; i < 16u; ++i)
        hud_palette.filtered.color[i] = (uint16)(hud_palette.normal.color[i] & 0x83FFu);
    for (i = 0u; i < 5u; ++i)
        hud_start.phase_ticks[i] = (uint16)((i + 1u) * 25u);
    return 0u;
}
