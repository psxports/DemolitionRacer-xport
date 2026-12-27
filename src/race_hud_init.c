#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#include "game.h"
#include "psx_gpu.h"

const HUD_LABELS hud_labels[5] = {
    {"NOT TRANSLATED", "NOT TRANSLATED", "WRONG WAY",          "TIME", "POINTS",    "POSITION", "   CARS ",             "LAP", "FINAL LAP"},
    {"NOT TRANSLATED", "NOT TRANSLATED", "MAUVAISE DIRECTION", "TEMP", "POINTS",    "POSITION", "VOITURES",             "TOU", "DERNIER T"},
    {"NOT TRANSLATED", "NOT TRANSLATED", "CAMINO EQUIVOCADO",  "TIEM", "PUNTUA",    "POSICIyN", "COCHES\000\000",       "VUE", "ULTIMA VU"},
    {"NOT TRANSLATED", "90 SPIN",        "FALSCHE RICHTUNG",   "ZEIT", "PUNKTE",    "POSITION", "FAHRZEUG",             "RUN", "LETZTE RU"},
    {"90 SPIN",        "ROTATION DE 90", "SENSO SBAGLIATO",    "TEMP", "PUNTI\000", "POSIZION", "AUTO\000\000\000\000", "GIR", "GIRO FINA"},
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
    {{170, 48},  {296, 32}, 4},
    {{170, 48},  {296, 32}, 4},
    {{88, 104},  {136, 36}, 3},
    {{88, 104},  {136, 36}, 3},
};

const HUD_LAYOUT *hud_layout;

static const HUD_LAYOUT hud_layouts[3] = {
    {{{236, 152}, {236, 152}}, {{208, 197}, {208, 197}}, {{219, 204}, {219, 204}}, {{229, 210}, {229, 210}}, {{252, 206}, {252, 206}}, {{271, 187}, {271, 187}}, {{274, 22}, {274, 22}}, {{238, 34}, {238, 34}}, {{235, 32}, {235, 32}}, {{130, 22}, {130, 22}}, {{175, 38}, {175, 38}}, {{154, 38}, {154, 38}}, {{147, 30}, {147, 30}}, {{134, 31}, {134, 31}}, {{16, 22}, {16, 22}}, {{63, 38}, {63, 38}}, {{31, 38}, {31, 38}}, {{23, 30}, {23, 30}}, {{21, 31}, {21, 31}}, {{16, 48}, {16, 48}}, {{262, 22}, {262, 22}}, {{295, 34}, {295, 34}}, {{235, 32}, {235, 32}}, {{23, 211}, {23, 211}}, {{20, 157}, {20, 157}}, {{16, 58}, {16, 58}}, {{80, 120}, {80, 120}}},
    {{{276, 72}, {276, 72}},   {{248, 87}, {248, 87}},   {{259, 94}, {259, 94}},   {{269, 100}, {269, 100}}, {{292, 96}, {292, 96}},   {{301, 77}, {301, 77}},   {{284, 28}, {284, 12}}, {{248, 41}, {248, 25}}, {{245, 39}, {245, 23}}, {{50, 24}, {50, 8}},    {{95, 40}, {95, 24}},   {{74, 40}, {74, 24}},   {{67, 32}, {67, 16}},   {{54, 33}, {54, 17}},   {{8, 24}, {8, 8}},    {{55, 40}, {55, 24}}, {{23, 40}, {23, 24}}, {{15, 32}, {15, 16}}, {{13, 33}, {13, 17}}, {{8, 56}, {8, 40}},   {{272, 24}, {272, 8}},  {{305, 36}, {305, 20}}, {{245, 34}, {245, 18}}, {{11, 106}, {11, 106}}, {{8, 52}, {8, 52}},     {{8, 150}, {8, 150}}, {{116, 60}, {116, 60}}},
    {{{116, 152}, {116, 152}}, {{88, 197}, {88, 197}},   {{99, 204}, {99, 204}},   {{109, 210}, {109, 210}}, {{132, 206}, {132, 206}}, {{151, 187}, {151, 187}}, {{129, 18}, {128, 18}}, {{93, 31}, {93, 31}},   {{88, 28}, {88, 28}},   {{40, 18}, {40, 18}},   {{80, 35}, {80, 35}},   {{60, 35}, {60, 35}},   {{55, 27}, {55, 27}},   {{37, 28}, {37, 28}},   {{6, 18}, {6, 18}},   {{46, 35}, {46, 35}}, {{14, 35}, {14, 35}}, {{6, 27}, {6, 27}},   {{1, 28}, {1, 28}},   {{6, 48}, {6, 48}},   {{106, 18}, {106, 18}}, {{139, 30}, {139, 30}}, {{87, 28}, {87, 28}},   {{8, 216}, {8, 216}},   {{5, 162}, {5, 162}},   {{6, 56}, {6, 56}},   {{36, 100}, {36, 100}}},
};

const HUD_PALETTE hud_palette_defaults = {
    {0, 0, 16, 1}
};
HUD_PALETTE hud_palette;

/* Full GAME A22AC glyph coordinates and proportional widths */
static void hud_glyph_metrics(uint32 *u, uint32 *v, uint32 character, uint32 *width, uint32 proportional)
{
    FUNCTION_MARKER(0x800A22AC, "GAME.BIN");
    uint32 c = character & 255;
    if (c >= 98)
    {
        *u = (c - 97) << 3;
        *v = 16;
    }
    else if (c >= 65)
    {
        *u = (c - 64) << 3;
        *v = 8;
    }
    else
    {
        *u = c << 3;
        *v = 0;
    }
    if (proportional != 0)
    {
        if (c == 73)
        {
            *width = 5;
            *u -= 1;
        }
        else if (c == 49 || c == 58)
        {
            *width = 5;
            *u -= 2;
        }
        else if (c == 32)
            *width = 4;
        else
            *width = 6;
    }
    else
    {
        *width = 6;
        if (c == 58)
            *u -= 2;
        if (c == 49)
            *u -= 2;
    }
}

static uint32 hud_divide(uint32 numerator, uint32 denominator)
{
    XASSERT(denominator && (numerator != 0x80000000 || denominator != 0xFFFFFFFF));
    return (uint32)((sint32)numerator / (sint32)denominator);
}

/* Texture coordinates use the original descriptor byte fields */
static void hud_uv(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 left, uint32 right, uint32 top, uint32 bottom)
{
    setUV4(packet, texture->u + left, texture->v + top, texture->u + right, texture->v + top, texture->u + left, texture->v + bottom, texture->u + right, texture->v + bottom);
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
    hud_glyph_metrics(&u, &v, character, &width, 1);
    hud_uv(packet, texture, u, u + width, v, v + 8);
    *x += width;
    hud_xy(packet, *x, y, width, 8);
    if (yellow != 0)
        hud_rgb(packet, 128, 128, 0);
    hud_texture(packet, texture);
    packet->rgbc.code = (uint8)(packet->rgbc.code & 0xFC | flags);
}

/* Full original GAME 9FB80 initialization before the two display-buffer loops */
static void hud_initial_state(void)
{
    const HUD_LAYOUT *layout;
    uint32 state = race_config.last_local_player, first, last;
    HUD_POPUP_PATH *destination;
    const HUD_POPUP_ROUTE *source;
    const TEXTURE_RECORD *car_tex;
    if (state != 0)
        layout = race_config.split_vertical == 0 ? hud_layouts + 1 : hud_layouts + 2;
    else
        layout = hud_layouts;
    hud_layout = layout;
    hud_wrong_way.count[1] = 0;
    hud_wrong_way.count[0] = 0;
    hud_lap_flash.count[1] = 0;
    hud_lap_flash.count[0] = 0;
    hud_lap_flash.ticks[1] = 0;
    hud_lap_flash.ticks[0] = 0;
    hud_start.phase = 127;
    hud_start.released = 0;
    hud_start.done = 0;
    hud_start.start_tick = 0;
    hud_health_flash_tick = 0;
    race_clock.elapsed = 0;
    hud_textures.numbers = texture_lookup("Numbers");
    hud_textures.small2 = texture_lookup("Small2");
    hud_textures.bignum = texture_lookup("bignum");
    hud_textures.nums = texture_lookup("nums");
    hud_textures.speed_unit = texture_lookup(race_options.metric_speed != 0 ? "Kph" : "Mph");
    hud_textures.gear = texture_lookup("GEAR");
    hud_textures.dial = texture_lookup("newdial");
    hud_textures.pad = texture_lookup("pad");
    car_tex = texture_lookup("CAR");
    state = race_config.last_local_player;
    first = state * (race_config.split_vertical * 2 + 1);
    last = state * (race_config.split_vertical * 2 + 2);
    hud_textures.car = car_tex;
    XASSERT(first < 5 && last < 5 && (last < first || last - first < 2));
    destination = hud_popups.path;
    source = hud_popup_routes + first;
    if ((sint32)last >= (sint32)first)
    {
        do
        {
            destination->start.x = source->start.x;
            destination->start.y = source->start.y;
            destination->end.x = source->end.x;
            destination->end.y = source->end.y;
            destination->step = source->step;
            destination->slope = hud_divide((destination->end.y - (uint32)destination->start.y) << 12, destination->end.x - destination->start.x);
            ++first;
            ++source;
            ++destination;
        } while ((sint32)last >= (sint32)first);
    }
}

/* Rectangle texture spans retain the original low-halfword narrowing */
static void hud_quad(POLY_FT4 *packet, const TEXTURE_RECORD *texture, uint32 x, uint32 y, uint32 width, uint32 height, uint32 left, uint32 right, uint32 bottom, uint32 flags)
{
    hud_header(packet);
    hud_uv(packet, texture, left, right, 0, bottom);
    hud_xy(packet, x, y, width, height);
    hud_texture(packet, texture);
    packet->rgbc.code = (uint8)(packet->rgbc.code & 0xFC | flags);
}

/* Full original GAME 9FB80 two-buffer HUD packet construction */
uint32 hud_init(void)
{
    FUNCTION_MARKER(0x8009FB80, "GAME.BIN");
    uint32 buffer, i, j;
    POLY_FT4 *packet;
    const TEXTURE_RECORD *texture;
    const HUD_LAYOUT *layout;
    uint32 x, y, count, color, mode;
    const uint8 *string;
    hud_initial_state();
    {
        sint32 registered = sizeof(POLY_FT4) == 40u && sizeof(POLY_F4) == 24u && sizeof(POLY_F3) == 20u && gpu_register_packet_range(hud_start.go, sizeof(hud_start.go)) && gpu_register_packet_range(hud_start.light, sizeof(hud_start.light)) && gpu_register_packet_range(&hud_popups.packet, sizeof(hud_popups.packet)) && gpu_register_packet_range(&hud_timer, sizeof(hud_timer)) && gpu_register_packet_range(hud_backdrop, sizeof(hud_backdrop)) && gpu_register_packet_range(&hud_stats_packets, sizeof(hud_stats_packets)) && gpu_register_packet_range(&hud_panel_packets, sizeof(hud_panel_packets)) && gpu_register_packet_range(&hud_speed_packets, sizeof(hud_speed_packets));
        XASSERT(registered);
    }
    for (buffer = 0; buffer < 2; ++buffer)
    {
        layout = hud_layout;
        for (i = 0; i < 2; ++i)
        {
            POLY_F3 *needle = hud_speed_packets.needle + buffer + i * 2;
            needle->rgbc.code = 0x20;
            setlen(needle, 4u);
            hud_rgb(needle, 255, 255, 0);
            needle->rgbc.code = (uint8)(needle->rgbc.code & 0xFD);
            needle = hud_speed_packets.shadow + buffer + i * 2;
            needle->rgbc.code = 0x20;
            setlen(needle, 4u);
            hud_rgb(needle, 1, 1, 1);
            needle->rgbc.code = (uint8)(needle->rgbc.code & 0xFD);
        }
        texture = hud_textures.numbers;
        x = layout->speed[buffer].x;
        y = layout->speed[buffer].y;
        for (i = 0; i < 3; ++i)
        {
            hud_quad(hud_speed_packets.digit + buffer + i * 2, texture, x + (2 - i) * 9, y, 8, texture->h, 0, 18, texture->h + 255, 3);
        }
        texture = hud_textures.speed_unit;
        hud_quad(hud_speed_packets.unit + buffer, texture, layout->speed_unit[buffer].x, layout->speed_unit[buffer].y, texture->w + 65535, texture->h + 65535, 0, texture->w + 255, texture->h + 255, 3);
        texture = hud_textures.gear;
        hud_quad(hud_speed_packets.gear + buffer, texture, layout->gear[buffer].x, layout->gear[buffer].y, 12, texture->h, 0, 12, texture->h, 1);
        texture = hud_textures.dial;
        hud_quad(hud_speed_packets.dial + buffer, texture, layout->dial[buffer].x, layout->dial[buffer].y, texture->w, texture->h, 0, texture->w, texture->h, 3);
        texture = hud_textures.pad;
        hud_quad(hud_speed_packets.pad + buffer, texture, layout->pad[buffer].x, layout->pad[buffer].y, texture->w, texture->h, 0, texture->w, texture->h, 3);
        texture = hud_textures.numbers;
        x = layout->vehicle_count[buffer].x;
        y = layout->vehicle_count[buffer].y;
        for (i = 0; i < 2; ++i)
        {
            hud_quad(hud_panel_packets.vehicle_count + buffer + i * 2, texture, x - i * 8, y, 8, 8, 0, 18, texture->h + 255, 1);
        }
        texture = hud_textures.numbers;
        x = layout->lap_limit[buffer].x;
        mode = race_config.lap_count * 8;
        packet = hud_panel_packets.lap_limit + buffer;
        hud_quad(packet, texture, x, layout->lap_limit[buffer].y, 8, 8, mode, mode + 7, texture->h + 255, 0);
        hud_rgb(packet, 128, 128, 128);
        x = layout->time[buffer].x;
        y = layout->time[buffer].y;
        for (i = 0; i < 8; ++i)
        {
            POLY_FT4 *timer = hud_timer.digit + buffer + i * 2;
            uint32 dx = x + i * 8, bottom = texture->h + 255;
            setPolyFT4(timer);
            setUV4(timer, texture->u, texture->v, texture->u + 18u, texture->v, texture->u, texture->v + bottom, texture->u + 18u, texture->v + bottom);
            setXY4(timer, dx, y, dx + 8u, y, dx, y + 8u, dx + 8u, y + 8u);
            timer->p[1].attr = texture->tpage;
            timer->p[0].attr = texture->clut;
            timer->rgbc.code = (uint8)(timer->rgbc.code & 0xFC | 1);
        }
        x = layout->points[buffer].x;
        y = layout->points[buffer].y;
        for (i = 0; i < 6; ++i)
        {
            hud_quad(hud_panel_packets.points + buffer + i * 2, texture, x - i * 8, y, 8, 8, 0, 18, texture->h + 255, 1);
        }
        x = layout->rank[buffer].x;
        y = layout->rank[buffer].y;
        for (i = 0; i < 2; ++i)
        {
            texture = texture_lookup("bignum");
            hud_textures.bignum = texture;
            hud_quad(hud_panel_packets.rank + buffer + i * 2, texture, x - i * 11, y, 13, 16, 0, 11, texture->h + 255, 1);
        }
        texture = hud_textures.nums;
        color = texture->clut;
        hud_palette.rect.x = ((uint16)((color & 63) << 4));
        hud_palette.rect.y = (sint16)((sint32)(color << 16) >> 22);
        StoreImage(&hud_palette.rect, hud_palette.normal.word);
        for (i = 0; i < 6; ++i)
        {
            POLY_FT4 *popup = hud_popups.packet.digit + buffer + i * 2;
            setPolyFT4(popup);
            popup->p[0].attr = (uint16)color;
            popup->p[1].attr = texture->tpage;
            popup->rgbc.code = (uint8)((popup->rgbc.code | 1) & 0xFD);
        }
        {
            POLY_FT4 *popup = hud_popups.packet.icon + buffer;
            popup->rgbc.code = 0x2D;
            setlen(popup, 9u);
            setRGB0(popup, 192u, 192u, 192u);
        }
        for (i = 0; i < 20; ++i)
        {
            POLY_FT4 *popup = hud_popups.packet.glyph + buffer * 20 + i;
            setPolyFT4(popup);
            texture = hud_textures.small2;
            popup->p[1].attr = texture->tpage;
            popup->p[0].attr = texture->clut;
            popup->rgbc.code = (uint8)((popup->rgbc.code | 1) & 0xFD);
            setRGB0(popup, 128u, 128u, 128u);
        }
        texture = hud_textures.bignum;
        packet = hud_panel_packets.lap + buffer;
        hud_quad(packet, texture, layout->lap[buffer].x, layout->lap[buffer].y, 13, 16, 12, 23, texture->h + 255, 0);
        hud_rgb(packet, 128, 128, 128);
        texture = hud_textures.small2;
        for (j = 0; j < 8; ++j)
        {
            for (i = 0; i < 5; ++i)
            {
                POLY_FT4 *stats = hud_stats_packets.lap_times + buffer * 5 + j * 10 + i;
                setPolyFT4(stats);
                stats->p[1].attr = texture->tpage;
                stats->p[0].attr = texture->clut;
                stats->rgbc.code = (uint8)((stats->rgbc.code | 1) & 0xFD);
            }
        }
        for (i = 0; i < 4; ++i)
        {
            POLY_FT4 *stats = hud_stats_packets.health_text + buffer + i * 2;
            setPolyFT4(stats);
            stats->p[1].attr = texture->tpage;
            stats->p[0].attr = texture->clut;
            stats->rgbc.code = (uint8)((stats->rgbc.code | 1) & 0xFD);
        }
        x = layout->message[buffer].x;
        y = layout->message[buffer].y;
        XASSERT(game_settings.language < 5);
        string = (const uint8 *)hud_labels[game_settings.language].message;
        count = (uint32)strlen((const char *)string);
        XASSERT(count <= 14);
        if ((sint32)count > 0)
            for (i = 0; i < count; ++i)
            {
                hud_glyph(hud_panel_packets.message + buffer + i * 2, texture, string[i], &x, y, 0, 1);
            }
        x = layout->time_label[buffer].x;
        y = layout->time_label[buffer].y;
        string = hud_labels[game_settings.language].time;
        for (i = 0; i < 4; ++i)
        {
            POLY_FT4 *timer = hud_timer.label + buffer + i * 2;
            uint32 character = string[i], u, v, width;
            setPolyFT4(timer);
            hud_glyph_metrics(&u, &v, character, &width, 1);
            setUV4(timer, texture->u + u, texture->v + v, texture->u + u + width, texture->v + v, texture->u + u, texture->v + v + 8u, texture->u + u + width, texture->v + v + 8u);
            x += width;
            setXY4(timer, x, y, x + width, y, x, y + 8u, x + width, y + 8u);
            timer->p[1].attr = texture->tpage;
            timer->p[0].attr = texture->clut;
            timer->rgbc.code = (uint8)(timer->rgbc.code & 0xFC | 1);
        }
        x = layout->count_separator[buffer].x;
        hud_glyph(hud_panel_packets.count_separator + buffer, texture, 47, &x, layout->count_separator[buffer].y, 1, 0);
        x = layout->lap_separator[buffer].x;
        hud_glyph(hud_panel_packets.lap_separator + buffer, texture, 47, &x, layout->lap_separator[buffer].y, 0, 0);
        hud_rgb(hud_panel_packets.lap_separator + buffer, 128, 128, 128);
        x = layout->points_label[buffer].x;
        y = layout->points_label[buffer].y;
        string = hud_labels[game_settings.language].points;
        for (i = 0; i < 6; ++i)
        {
            hud_glyph(hud_panel_packets.points_label + buffer + i * 2, texture, string[i], &x, y, 1, 0);
        }
        x = layout->position_label[buffer].x;
        y = layout->position_label[buffer].y;
        mode = game_selection.mode;
        string = mode - 3 < 2 ? hud_labels[game_settings.language].cars : hud_labels[game_settings.language].position;
        for (i = 0; i < 8; ++i)
        {
            hud_glyph(hud_panel_packets.position_label + buffer + i * 2, texture, string[i], &x, y, 1, 0);
        }
        x = layout->lap_label[buffer].x;
        y = layout->lap_label[buffer].y;
        string = hud_labels[game_settings.language].lap;
        for (i = 0; i < 3; ++i)
        {
            hud_glyph(hud_panel_packets.lap_label + buffer + i * 2, texture, string[i], &x, y, 1, 0);
        }
        x = layout->final_lap_label[buffer].x;
        y = layout->final_lap_label[buffer].y;
        string = hud_labels[game_settings.language].final_lap;
        for (i = 0; i < 9; ++i)
        {
            packet = hud_panel_packets.final_lap_label + buffer + i * 2;
            hud_glyph(packet, texture, string[i], &x, y, 0, 0);
            hud_rgb(packet, 128, 128, 128);
        }
        for (i = 0; i < 4; ++i)
        {
            const HUD_POINT *background[4] = {layout->lap_bg, layout->time_bg, layout->points_bg, layout->rank_bg};
            static const uint32 widths[4] = {36, 70, 70, 50};
            static const uint32 heights[4] = {16, 11, 11, 16};
            POLY_F4 *background_packet = hud_backdrop + buffer + i * 2;
            background_packet->rgbc.code = 0x28;
            setlen(background_packet, 5u);
            setRGB0(background_packet, 10u, 10u, 10u);
            setSemiTrans(background_packet, 1);
            x = background[i][buffer].x;
            y = background[i][buffer].y;
            setXY4(background_packet, x, y, x + widths[i], y, x, y + heights[i], x + widths[i], y + heights[i]);
        }
        texture = hud_textures.car;
        for (i = 0; i < 3; ++i)
        {
            POLY_FT4 *stats = hud_stats_packets.health + buffer + i * 2;
            uint32 right, lower;
            setPolyFT4(stats);
            right = texture->w + 255;
            lower = texture->h + 255;
            setUV4(stats, texture->u, texture->v, texture->u + right, texture->v, texture->u, texture->v + lower, texture->u + right, texture->v + lower);
            setRGB0(stats, 128u, i == 0u ? 128u : 0u, i == 0u ? 128u : 0u);
            stats->p[1].attr = texture->tpage;
            stats->p[0].attr = texture->clut;
            stats->rgbc.code = (uint8)(stats->rgbc.code & 0xFE | 2);
        }
    }
    texture = texture_lookup("Go");
    hud_textures.go = texture;
    for (i = 0; i < 4; ++i)
    {
        POLY_FT4 *start_packet = hud_start.go + i;
        setPolyFT4(start_packet);
        setUV4(start_packet, texture->u, texture->v, (uint8)(texture->u + texture->w + 255u), texture->v, texture->u, (uint8)(texture->v + texture->h + 255u), (uint8)(texture->u + texture->w + 255u), (uint8)(texture->v + texture->h + 255u));
        start_packet->p[1].attr = texture->tpage;
        start_packet->p[0].attr = texture->clut;
        start_packet->rgbc.code = (uint8)((start_packet->rgbc.code | 1) & 0xFD);
    }
    texture = texture_lookup("Lighton");
    hud_textures.lighton = texture;
    for (i = 0; i < 24; ++i)
    {
        POLY_FT4 *start_packet = hud_start.light + i;
        setPolyFT4(start_packet);
        setUV4(start_packet, texture->u, texture->v, (uint8)(texture->u + texture->w), texture->v, texture->u, (uint8)(texture->v + texture->h), (uint8)(texture->u + texture->w), (uint8)(texture->v + texture->h));
        start_packet->p[1].attr = texture->tpage;
        start_packet->p[0].attr = texture->clut;
        start_packet->rgbc.code = (uint8)(start_packet->rgbc.code & 0xFE | 2);
    }
    for (i = 0; i < 3; ++i)
        for (j = 0; j < 4; ++j)
            setRGB0(hud_start.light + i + j * 6u, 240u, 50u, 50u);
    for (i = 3; i < 6; ++i)
        for (j = 0; j < 4; ++j)
            setRGB0(hud_start.light + i + j * 6u, 20u, 130u, 20u);
    for (i = 0; i < 16; ++i)
    {
        hud_palette.filtered.color[i] = (uint16)(hud_palette.normal.color[i] & 0x83FF);
    }
    for (i = 0; i < 5; ++i)
    {
        hud_start.phase_ticks[i] = (uint16)((i + 1) * 25);
    }
    return 0;
}
