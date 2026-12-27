#include <stdlib.h>

#include "game.h"

REPLAY_STATE replay;

void replay_init(void)
{
    FUNCTION_MARKER(0x8003909C, "SLUS_009.69");
    uint32 index;
    if (game_selection.player_count == 2)
    {
        replay.capacity = 3576;
        replay.channels[0].cursor = 0;
        replay.channels[1].cursor = 3576;
    }
    else
    {
        replay.capacity = 7152;
        replay.channels[0].cursor = 0;
    }
    for (index = 0; index < 2; ++index)
    {
        replay.channels[index].initialized = 0;
        replay.channels[index].remaining = 0;
        replay.channels[index].repeat = 0;
    }
    if (race_flow.attract_active == 1)
        race_flow.replay_active = 1;
    if (race_flow.replay_requested == 1)
    {
        /* Original 80039688 is an empty leaf */
        race_flow.replay_requested = 0;
        race_flow.replay_active = 1;
    }
}

void replay_record(uint32 flags, uint32 player)
{
    FUNCTION_MARKER(0x80039270, "SLUS_009.69");
    REPLAY_CHANNEL *channel;
    uint32 index, count, stream_end;
    XASSERT(player < 2);
    channel = replay.channels + player;
    index = channel->cursor;
    XASSERT(index < REPLAY_WORD_COUNT - 1);
    if (!channel->initialized)
    {
        channel->repeat = 1;
        replay.words[index] = flags | 0x10000;
        replay.words[channel->cursor + 1] = 0xFFFF;
        channel->initialized = 1;
        return;
    }
    stream_end = (sint32)(sint16)replay.capacity;
    if (game_selection.player_count == 2 && player == 1)
        stream_end += stream_end;
    /* Keep the final sentinel inside this player's stream partition */
    if (index >= stream_end - 2)
        return;
    if ((uint32)(uint16)replay.words[index] == flags)
    {
        /* The original tests player zero's repeat counter for both streams */
        if (replay.channels[0].repeat != 15)
        {
            count = channel->repeat + 1;
            channel->repeat = count;
            index = channel->cursor;
            replay.words[index] = ((uint16)replay.words[index]) | count << 16;
            goto save_position;
        }
        channel->cursor = index + 1;
        channel->repeat = 1;
    }
    else
    {
        channel->cursor = index + 1;
        channel->repeat = 1;
    }
    index = channel->cursor;
    replay.words[index] = flags | 0x10000;
    replay.words[channel->cursor + 1] = 0xFFFF;
save_position:
    channel->end_position.bits[0] = vehicle_position[player].x;
    channel->end_position.bits[1] = vehicle_position[player].y;
    channel->end_position.bits[2] = vehicle_position[player].z;
}

uint32 replay_read(uint32 player)
{
    FUNCTION_MARKER(0x80039484, "SLUS_009.69");
    REPLAY_CHANNEL *channel;
    uint32 record, flags, next_index, next;
    XASSERT(player < 2);
    channel = replay.channels + player;
    XASSERT(channel->cursor <= REPLAY_WORD_COUNT);
    /* Preserve the adjacent renderer clip word at the end of the stream */
    record = channel->cursor < REPLAY_WORD_COUNT ? replay.words[channel->cursor] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | (uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16);
    if (!channel->initialized)
    {
        channel->remaining = (uint16)(record >> 16);
        channel->initialized += 1u;
    }
    if (!channel->remaining)
    {
        channel->cursor += 1;
        XASSERT(channel->cursor <= REPLAY_WORD_COUNT);
        record = channel->cursor < REPLAY_WORD_COUNT ? replay.words[channel->cursor] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | (uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16);
        channel->remaining = (uint16)(record >> 16);
    }
    flags = record & 0xFFFF;
    if (record == 0xFFFF)
        race_flow.finish_state = 1;
    else
        channel->remaining -= 1;
    if (!channel->remaining)
    {
        next_index = channel->cursor + 1;
        XASSERT(next_index <= REPLAY_WORD_COUNT);
        next = next_index < REPLAY_WORD_COUNT ? replay.words[next_index] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | (uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16);
        if (next == 0xFFFF)
        {
            if (channel->end_position.bits[0] == (uint32)vehicle_position[player].x && channel->end_position.bits[1] == (uint32)vehicle_position[player].y && channel->end_position.bits[2] == (uint32)vehicle_position[player].z)
            {
                race_flow.finish_state = 1;
            }
            else
                race_flow.finish_state = 1;
        }
    }
    return (uint32)(sint16)flags;
}
