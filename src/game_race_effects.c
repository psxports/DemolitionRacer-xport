#include "draft_signatures.h"
#include <string.h>

const VEHICLE_EFFECT_MOUNTS vehicle_effect_mounts[8] = {
    {
        {0, 160, 400, 0},
        {{-140, 60, 370, 0}, {100, 120, 0, 0}, {-180, 60, -400, 0}, {220, 40, 560, 0}, {180, 40, -550, 0}},
        {840, 792}
    },
    {
        {0, 150, 380, 0},
        {{-140, 60, 370, 0}, {100, 220, 0, 0}, {-180, 175, -340, 0}, {220, 40, 500, 0}, {200, 130, -500, 0}},
        {720, 704}
    },
    {
        {0, 170, 425, 0},
        {{-160, 100, 425, 0}, {100, 200, 0, 0}, {-180, 60, -450, 0}, {220, 50, 560, 0}, {180, 40, -650, 0}},
        {336, 576}
    },
    {
        {0, 75, 450, 0},
        {{-140, 20, 370, 0}, {100, 120, 0, 0}, {-180, 60, -400, 0}, {220, 0, 500, 0}, {180, 40, -550, 0}},
        {896, 688}
    },
    {
        {0, 160, 440, 0},
        {{-140, 100, 370, 0}, {100, 200, 0, 0}, {-180, 80, -460, 0}, {220, 40, 560, 0}, {180, 70, -550, 0}},
        {320, 680}
    },
    {
        {0, 140, 500, 0},
        {{-140, 60, 370, 0}, {0, 200, 0, 0}, {-180, 60, -400, 0}, {170, 40, 560, 0}, {180, 60, -550, 0}},
        {592, 328}
    },
    {
        {0, 130, 500, 0},
        {{-140, 60, 370, 0}, {100, 230, 0, 0}, {-50, 200, -370, 0}, {110, 40, 560, 0}, {120, 230, -620, 0}},
        {512, 720}
    },
    {
        {0, 80, 700, 0},
        {{-140, 250, 370, 0}, {100, 250, 0, 0}, {-180, 250, -400, 0}, {0, 10, 700, 0}, {180, 250, -650, 0}},
        {0, 0}
    },
};

static const EFFECT_FRAMES effect_defaults = {
    {
        {"FIRE01", {128, 128, 128, 0}, {0, 0, 0}, 3, 1, 32, 64, {0, 0, 0}, 1, NULL},
        {"FIRE02", {128, 128, 128, 0}, {0, 0, 0}, 3, 2, 32, 64, {0, 0, 0}, 1, NULL},
        {"FIRE03", {128, 128, 128, 0}, {0, 0, 0}, 3, 3, 32, 64, {0, 0, 0}, 1, NULL},
        {"FIRE04", {128, 128, 128, 0}, {0, 0, 0}, 3, 0, 32, 64, {0, 0, 0}, 1, NULL},
    },
    {
        {"SMOKE01", {64, 64, 64, 0}, {254, 254, 254}, 255, 0, 32, 32, {20, 20, 64}, 2, NULL},
    },
    {
        {"SMOKE01", {128, 128, 128, 0}, {252, 252, 252}, 255, 0, 48, 48, {32, 32, 64}, 2, NULL},
    },
    {
        {"SMOKE01", {128, 128, 128, 0}, {0, 0, 224}, 4, 1, 32, 32, {32, 32, -128}, 1, NULL},
        {"SMOKE01", {128, 128, 0, 0}, {0, 224, 0}, 4, 2, 48, 48, {32, 32, -128}, 1, NULL},
        {"SMOKE01", {128, 0, 0, 0}, {224, 0, 0}, 255, 0, 64, 64, {32, 32, -128}, 1, NULL},
    },
    {
        {"METAL1A", {80, 80, 80, 0}, {0, 0, 0}, 2, 1, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1B", {80, 80, 80, 0}, {0, 0, 0}, 2, 2, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1C", {80, 80, 80, 0}, {0, 0, 0}, 2, 3, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1D", {80, 80, 80, 0}, {0, 0, 0}, 2, 4, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1E", {80, 80, 80, 0}, {0, 0, 0}, 2, 5, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1F", {80, 80, 80, 0}, {0, 0, 0}, 2, 6, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1G", {80, 80, 80, 0}, {0, 0, 0}, 2, 7, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL1H", {80, 80, 80, 0}, {0, 0, 0}, 2, 0, 10, 10, {0, 0, 0}, 0, NULL},
    },
    {
        {"METAL2A", {80, 80, 80, 0}, {0, 0, 0}, 2, 1, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2B", {80, 80, 80, 0}, {0, 0, 0}, 2, 2, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2C", {80, 80, 80, 0}, {0, 0, 0}, 2, 3, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2D", {80, 80, 80, 0}, {0, 0, 0}, 2, 4, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2E", {80, 80, 80, 0}, {0, 0, 0}, 2, 5, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2F", {80, 80, 80, 0}, {0, 0, 0}, 2, 6, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2G", {80, 80, 80, 0}, {0, 0, 0}, 2, 7, 10, 10, {0, 0, 0}, 0, NULL},
        {"METAL2H", {80, 80, 80, 0}, {0, 0, 0}, 2, 0, 10, 10, {0, 0, 0}, 0, NULL},
    },
    {
        {"MUDDA", {128, 80, 32, 0}, {0, 0, 0}, 255, 0, 32, 32, {8, 8, 0}, 0, NULL},
        {"GRAVA", {80, 110, 48, 0}, {0, 0, 0}, 32, 0, 32, 32, {0, 0, 0}, 0, NULL},
        {"SMOKE01", {64, 64, 64, 0}, {254, 254, 254}, 255, 0, 32, 32, {24, 24, 0}, 1, NULL},
        {"WATRA", {64, 64, 72, 0}, {0, 0, 0}, 255, 0, 32, 32, {0, 0, 0}, 0, NULL},
        {"DUSTA", {48, 40, 32, 0}, {0, 0, 0}, 255, 0, 32, 32, {8, 8, 0}, 0, NULL},
        {"DUSTA", {64, 48, 32, 0}, {0, 0, 0}, 255, 0, 32, 32, {8, 8, 0}, 0, NULL},
        {"SMOKE01", {64, 64, 64, 0}, {253, 253, 253}, 20, 0, 32, 32, {0, 0, -127}, 1, NULL},
        {"SMOKE01", {128, 128, 128, 0}, {0, 0, 0}, 20, 0, 32, 32, {0, 0, 0}, 0, NULL},
        {"GRAVA", {128, 128, 128, 0}, {0, 0, 0}, 32, 0, 32, 32, {0, 0, 0}, 0, NULL},
    },
    {
        {"EXPLODE1", {128, 128, 128, 0}, {252, 250, 248}, 3, 1, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE2", {116, 112, 96, 0}, {252, 250, 248}, 3, 2, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE3", {104, 96, 64, 0}, {252, 250, 248}, 3, 3, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE4", {92, 80, 32, 0}, {252, 250, 248}, 3, 4, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE5", {80, 64, 0, 0}, {252, 250, 0}, 3, 5, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE6", {68, 48, 0, 0}, {252, 250, 0}, 3, 6, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE7", {54, 32, 128, 0}, {252, 250, 0}, 3, 7, 168, 168, {0, 0, 120}, 1, NULL},
        {"EXPLODE8", {32, 0, 128, 0}, {252, 0, 0}, 3, 0, 168, 168, {0, 0, 120}, 1, NULL},
    },
    {
        {"SMOKE01", {150, 150, 150, 0}, {254, 254, 254}, 32, 0, 128, 128, {0, 0, -127}, 2, NULL},
    },
    {
        {"BRAKE", {0, 0, 0, 0}, {0, 0, 0}, 0, 0, 24, 24, {0, 0, 0}, 1, NULL},
    },
    {
        {"SMOKE01", {32, 32, 32, 0}, {0, 0, 0}, 60, 0, 64, 64, {32, 32, -127}, 1, NULL},
    },
};

void effects_reset(void)
{
    memset(&race_effects, 0, sizeof(race_effects));
    race_effects.frames = effect_defaults;
}

void effect_prepare_packets(const RACE_EFFECT *effect)
{
    FUNCTION_MARKER(0x800A7FA8u, "GAME.BIN");
    EFFECT_FRAME *frame = &effect->frames[effect->frame_index];
    const TEXTURE_RECORD *texture;
    uint32 bank, u, v, right, bottom;
    /* all original frame generation fields stay zero */
    if (race_effects.generation != 0u)
        frame->texture = texture_lookup(frame->name);
    texture = frame->texture;
    u = texture->u;
    v = texture->v;
    right = u + texture->w - 1u;
    bottom = v + texture->h - 1u;
    for (bank = 0; bank < 2u; ++bank)
    {
        POLY_FT4 *packet = &effect->packets[bank];
        setPolyFT4(packet);
        setSemiTrans(packet, 1);
        setRGB0(packet, effect->color[0], effect->color[1], effect->color[2]);
        setUV4(packet, u, v, right, v, u, bottom, right, bottom);
        packet->p[0].attr = texture->clut;
        packet->p[1].attr = (uint16)((texture->tpage & 0xFF9Fu) | ((frame->blend & 3u) << 5));
    }
}

RACE_EFFECT *effect_spawn_timed(const uint32 position[3], const uint16 velocity[3], const uint16 acceleration[3], EFFECT_CALLBACK callback, uint16 interval, uint16 lifetime)
{
    FUNCTION_MARKER(0x800A83FCu, "GAME.BIN");
    RACE_EFFECT *node = effect_acquire(4u, lifetime);
    uint32 i;
    if (!node)
        return NULL;
    TIMED_EFFECT *timer = &node->detail.timer;
    for (i = 0; i < 3u; ++i)
    {
        timer->position[i] = position[i];
        timer->velocity[i] = velocity[i];
        timer->acceleration[i] = acceleration[i];
    }
    timer->callback = callback;
    timer->interval = interval;
    timer->remaining = interval;
    return node;
}

void effect_init_sprite(RACE_EFFECT *node, EFFECT_FRAME *frames, const SVECTOR *velocity, const SVECTOR *acceleration)
{
    uint32 component;
    node->velocity[0] = (uint16)velocity->vx;
    node->velocity[1] = (uint16)velocity->vy;
    node->velocity[2] = (uint16)velocity->vz;
    node->acceleration[0] = (uint16)acceleration->vx;
    node->acceleration[1] = (uint16)acceleration->vy;
    node->acceleration[2] = (uint16)acceleration->vz;
    node->frame_index = 0;
    node->frames = frames;
    node->dimensions_angle[0] = (uint16)(frames->width << 4);
    node->dimensions_angle[1] = (uint16)(frames->height << 4);
    node->dimensions_angle[2] = 0;
    node->ticks = frames->ticks;
    for (component = 0; component < 4u; ++component)
    {
        node->color[component] = frames->color[component];
    }
    effect_prepare_packets(node);
}

RACE_EFFECT *effect_spawn_sprite(EFFECT_FRAME *frames, const VECTOR *position, const SVECTOR *velocity, const SVECTOR *acceleration, uint16 lifetime)
{
    FUNCTION_MARKER(0x800A8848u, "GAME.BIN");
    RACE_EFFECT *node = effect_acquire(1u, lifetime);
    if (!node)
        return NULL;
    node->position[0] = (uint32)position->vx;
    node->position[1] = (uint32)position->vy;
    node->position[2] = (uint32)position->vz;
    effect_init_sprite(node, frames, velocity, acceleration);
    return node;
}

void vehicle_effects_init(void)
{
    FUNCTION_MARKER(0x800AE510u, "GAME.BIN");
    const SVECTOR zero = {0};
    uint32 i, j;
    const uint8 *data;
    const VEHICLE_EFFECT_MOUNTS *mounts = &vehicle_effect_mounts[race_config.primary_vehicle];
    /* TODO: Original initial positions are undefined; native initialization uses zero */
    VECTOR positions[2] = {{0}, {0}};
    w_u8(0x800C6AA8u, 0u);
    for (i = 0; i < 20u; ++i)
    {
        w_u32(0x800C6AACu + i * 4u, (uint32)randPSX());
    }
    for (i = 0; (sint32)i < (sint32)race_config.vehicle_count; ++i)
    {
        if (race_flow.control_kind[i] != 2u)
        {
            race_effects.lights[i][0] = effect_spawn_sprite(race_effects.frames.brake, &positions[0], &zero, &zero, 0u);
            race_effects.lights[i][1] = effect_spawn_sprite(race_effects.frames.brake, &positions[1], &zero, &zero, 0u);
        }
    }
    for (i = 0; i < 16u; ++i)
    {
        race_effects.damage_stage[15u - i] = 0;
    }
    data = vehicle_models[0].current.data;
    data += ((const MODEL_HEADER *)data)->vertices_offset;
    for (i = 0; i < 3u; ++i)
    {
        race_effects.light_origin[0][i] = xport_load_le16(data + mounts->light_offset[0] + i * 2u);
    }
    for (i = 0; i < 3u; ++i)
    {
        race_effects.light_origin[1][i] = xport_load_le16(data + mounts->light_offset[1] + i * 2u);
    }
    race_effects.last_collision_tick = 0u;
    for (i = 0; i < 4u; ++i)
    {
        const EFFECT_FRAME *source = i & 1u ? race_effects.frames.metal_one : race_effects.frames.metal_two;
        uint32 value = i * 40u, speed = 5u - i;
        if (value < 10u)
            value = 10u;
        else if (value > 160u)
            value = 160u;
        for (j = 0; j < 8u; ++j)
        {
            EFFECT_FRAME *target = &race_effects.debris[i][j];
            *target = source[j];
            target->width = 16u;
            target->height = 16u;
            target->ticks = (uint8)speed;
            target->step[2] = (sint8)value;
        }
    }
}
