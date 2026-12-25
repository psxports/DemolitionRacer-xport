#include <stdlib.h>

#include "draft_signatures.h"

REPLAY_STATE replay;

sint32 replay_init(void)
{
    FUNCTION_MARKER(0x8003909Cu, "SLUS_009.69");
    uint32 index;
    replay.reset_words[0] = 0u;
    replay.reset_words[1] = 0u;
    replay.setup_reset = 0u;
    if (game_selection.player_count == 2u)
    {
        replay.capacity = 3576u;
        replay.channels[0].cursor = 0u;
        replay.channels[1].cursor = 3576u;
    }
    else
    {
        replay.capacity = 7152u;
        replay.channels[0].cursor = 0u;
    }
    for (index = 0u; index < 2u; ++index)
    {
        replay.channels[index].initialized = 0u;
        replay.channels[index].remaining = 0u;
        replay.channels[index].repeat = 0u;
    }
    if (race_flow.attract_active == 1u)
        race_flow.replay_active = 1u;
    if (race_flow.replay_requested == 1u)
    {
        /* Original 80039688 is an empty leaf */
        race_flow.replay_requested = 0u;
        race_flow.replay_active = 1u;
    }
    return draft_agent1_missing_diagnostic((const char *)psx_addr(0x80011FF4u, 1u), 2044);
}

void replay_record(uint32 flags, uint32 player)
{
    FUNCTION_MARKER(0x80039270u, "SLUS_009.69");
    REPLAY_CHANNEL *channel;
    uint32 index, count, object, stream_end;
    if (player >= 2u)
    {
        xport_message_error("Demolition Racer: replay", "Invalid replay channel");
        abort();
    }
    channel = replay.channels + player;
    index = channel->cursor;
    if (index >= REPLAY_WORD_COUNT - 1u)
    {
        xport_message_error("Demolition Racer: replay", "Replay cursor exceeds its recording buffer");
        abort();
    }
    if (!channel->initialized)
    {
        channel->repeat = 1u;
        replay.words[index] = flags | 0x10000u;
        replay.words[channel->cursor + 1u] = 0xFFFFu;
        channel->initialized = 1u;
        return;
    }
    stream_end = (uint32)(sint32)(sint16)replay.capacity;
    if (game_selection.player_count == 2u && player == 1u)
        stream_end += stream_end;
    /* Keep the final sentinel inside this player's stream partition */
    if (index >= stream_end - 2u)
        return;
    if ((uint32)(uint16)replay.words[index] == flags)
    {
        /* The original tests player zero's repeat counter for both streams */
        if (replay.channels[0].repeat != 15u)
        {
            count = channel->repeat + 1u;
            channel->repeat = count;
            index = channel->cursor;
            replay.words[index] = (uint32)(uint16)replay.words[index] | (count << 16);
            goto save_position;
        }
        channel->cursor = index + 1u;
        channel->repeat = 1u;
    }
    else
    {
        channel->cursor = index + 1u;
        channel->repeat = 1u;
    }
    index = channel->cursor;
    replay.words[index] = flags | 0x10000u;
    replay.words[channel->cursor + 1u] = 0xFFFFu;
save_position:
    object = 0x80066D14u + player * 952u;
    channel->end_position[0] = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0];
    channel->end_position[1] = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1];
    channel->end_position[2] = (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2];
}

uint32 replay_read(uint32 player)
{
    FUNCTION_MARKER(0x80039484u, "SLUS_009.69");
    REPLAY_CHANNEL *channel;
    uint32 record, flags, object, next_index, next;
    if (player >= 2u)
    {
        xport_message_error("Demolition Racer: replay", "Invalid replay channel");
        abort();
    }
    channel = replay.channels + player;
    if (channel->cursor > REPLAY_WORD_COUNT)
    {
        xport_message_error("Demolition Racer: replay", "Replay cursor exceeds its playback buffer");
        abort();
    }
    /* Preserve the adjacent renderer clip word at the end of the stream */
    record = channel->cursor < REPLAY_WORD_COUNT ? replay.words[channel->cursor] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | ((uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16));
    if (!channel->initialized)
    {
        channel->remaining = (uint16)(record >> 16);
        channel->initialized += 1u;
    }
    if (!channel->remaining)
    {
        channel->cursor += 1u;
        if (channel->cursor > REPLAY_WORD_COUNT)
        {
            xport_message_error("Demolition Racer: replay", "Replay cursor exceeds its playback buffer");
            abort();
        }
        record = channel->cursor < REPLAY_WORD_COUNT ? replay.words[channel->cursor] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | ((uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16));
        channel->remaining = (uint16)(record >> 16);
    }
    flags = record & 0xFFFFu;
    if (record == 0xFFFFu)
        race_flow.finish_state = 1u;
    else
        channel->remaining -= 1u;
    if (!channel->remaining)
    {
        next_index = channel->cursor + 1u;
        if (next_index > REPLAY_WORD_COUNT)
        {
            xport_message_error("Demolition Racer: replay", "Replay lookahead exceeds its playback buffer");
            abort();
        }
        next = next_index < REPLAY_WORD_COUNT ? replay.words[next_index] : ((uint32)(uint16)frame_state.buffers[0].draw.clip.x | ((uint32)(uint16)frame_state.buffers[0].draw.clip.y << 16));
        if (next == 0xFFFFu)
        {
            object = 0x80066D14u + player * 952u;
            if (channel->end_position[0] == (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][0] && channel->end_position[1] == (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][1] && channel->end_position[2] == (uint32)vehicle_position[((object - 0x80066D14u) / 952u)][2])
            {
                race_flow.finish_state = 1u;
                draft_agent1_missing_diagnostic("%s", (const char *)psx_addr(0x8001201Cu, 1u));
            }
            else
                race_flow.finish_state = 1u;
        }
    }
    return (uint32)(sint32)(sint16)flags;
}
