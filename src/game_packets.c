#include <stdlib.h>

#include "draft_signatures.h"
#include "psx_gpu.h"

SCENE_PACKET_ARENA scene_packets;

static uint32 scene_packet_pool[2][0x16000 / 4];

uint32 scene_packets_init(uint32 bytes)
{
    FUNCTION_MARKER(0x80042710u, "SLUS_009.69");
    if (bytes != 0xE000u && bytes != 0x16000u)
        abort();
    if (!gpu_register_packet_range(scene_packet_pool, sizeof(scene_packet_pool)))
        abort();
    scene_packets.bank[0] = (uint8 *)scene_packet_pool[0];
    scene_packets.bank[1] = (uint8 *)scene_packet_pool[1];
    scene_packets.capacity = bytes;
    scene_packets.peak = 0u;
    return gpu_packet_link((uintptr_t)scene_packets.bank[1]);
}

uint32 scene_packets_begin(void)
{
    FUNCTION_MARKER(0x80042754u, "SLUS_009.69");
    uint8 *bank = scene_packets.bank[frame_state.buffer_index];
    scene_packets.reserved = 0u;
    scene_packets.remaining = scene_packets.capacity;
    scene_packets.cursor = bank;
    return gpu_packet_link((uintptr_t)bank);
}

uint32 scene_packets_track_usage(void)
{
    FUNCTION_MARKER(0x80042784u, "SLUS_009.69");
    uint32 maximum = scene_packets.peak;
    uint32 used = (uint32)((uintptr_t)scene_packets.cursor - (uintptr_t)scene_packets.bank[frame_state.buffer_index]);
    uint32 result = maximum < used;
    scene_packets.last_used = used;
    if (result)
        maximum = used;
    scene_packets.peak = maximum;
    return result;
}
