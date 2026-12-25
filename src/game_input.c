#include <string.h>

#include "draft_signatures.h"

PAD_INPUT pad_inputs[2];
PAD_ACTUATOR pad_actuators[2];
uint8 pad_packet_bytes[2][34];
static uint8 pad_actuator_alignment[6] = {0, 1, 255, 255, 255, 255};

uint32 pads_init(void)
{
    FUNCTION_MARKER(0x8003A448u, "SLUS_009.69");
    PadInitDirect(pad_packet_bytes[0], pad_packet_bytes[1]);
    PadStartCom();
    memset(pad_actuators, 0, sizeof(pad_actuators));
    /* Retain the legacy return token until the movie/card init chain is retired */
    return 0x800654F8u;
}

uint32 pads_set_rumble(uint32 player, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8003AAC8u, "SLUS_009.69");
    PAD_ACTUATOR *actuator = pad_actuators + player;
    if (first != ~0u)
        actuator->command[0] = (uint8)first;
    if (second != ~0u)
        actuator->command[1] = (uint8)second;
    return ~0u;
}

uint32 pads_sample(void)
{
    FUNCTION_MARKER(0x8003A578u, "SLUS_009.69");
    uint32 player, state, port, buttons, previous, value, mode;
    uint8 *packet;
    PAD_ACTUATOR *actuator;
    for (player = 0u; player < 2u; ++player)
    {
        packet = pad_packet_bytes[player];
        port = player * 16u;
        state = ((uint32)packet[0] | ((uint32)packet[1] << 8)) & 0xF0FFu;
        pad_inputs[player].type = state;
        if (state == 0x4000u || state == 0x5000u || state == 0x7000u)
        {
            actuator = pad_actuators + player;
            mode = (uint32)PadGetState((sint32)port);
            mode = mode <= 1u ? 0u : mode == 4u || mode == 5u ? 3u : mode == 6u ? 1u : 2u;
            if (mode == 1u)
            {
                if (actuator->aligned != 0u)
                {
                    /* Preserve the original digital-pad alignment restriction */
                    if ((packet[1] >> 4) != 4u)
                        PadSetActAlign((sint32)port, pad_actuator_alignment);
                    PadSetAct((sint32)port, actuator->command, 2);
                }
                else if ((packet[1] >> 4) != 4u && (uint32)PadSetActAlign((sint32)port, pad_actuator_alignment) != 0u)
                    actuator->aligned = 1u;
            }
            else
                actuator->aligned = 0u;
            if (state != 0x4000u)
                pad_inputs[player].steering = packet[6];
            buttons = ~(uint32)((uint32)packet[2] | ((uint32)packet[3] << 8));
            previous = pad_inputs[player].previous_buttons;
            pad_inputs[player].pressed = (uint16)(~previous & buttons);
            pad_inputs[player].buttons = (uint16)buttons;
            pad_inputs[player].previous_buttons = buttons;
            if (state != 0x4000u)
            {
                mode = pad_inputs[player].brake_mask;
                if (mode != 0u)
                {
                    buttons = pad_inputs[player].buttons;
                    value = (buttons & pad_inputs[player].acceleration_mask) != 0u ? 256u : 0u;
                    pad_inputs[player].acceleration = value;
                    value = (buttons & pad_inputs[player].brake_mask) != 0u ? 256u : 0u;
                    pad_inputs[player].brake = value;
                }
                else
                {
                    value = packet[5];
                    if (value >= 128u)
                    {
                        pad_inputs[player].acceleration = 0u;
                        pad_inputs[player].brake = (value - 127u) * 2u;
                    }
                    else
                    {
                        pad_inputs[player].acceleration = (128u - value) * 2u;
                        pad_inputs[player].brake = 0u;
                    }
                }
            }
        }
        else if (state == 0x2000u)
        {
            pad_inputs[player].steering = packet[4];
            pad_inputs[player].acceleration = packet[5];
            pad_inputs[player].brake = packet[6];
            buttons = ~(uint32)((uint32)packet[2] | ((uint32)packet[3] << 8));
            if (pad_inputs[player].acceleration >= 65u)
                buttons |= 0x4000u;
            if (packet[7] >= 65u)
                buttons |= 0x400u;
            previous = pad_inputs[player].previous_buttons;
            pad_inputs[player].pressed = (uint16)(~previous & buttons);
            pad_inputs[player].buttons = (uint16)buttons;
            pad_inputs[player].previous_buttons = buttons;
        }
        else
        {
            pad_inputs[player].buttons = 0u;
            pad_inputs[player].pressed = 0u;
            pad_inputs[player].steering = 0u;
            pad_inputs[player].acceleration = 0u;
            pad_inputs[player].brake = 0u;
            pad_inputs[player].inactive_reset_word = 0u;
        }
    }
    return 0u;
}

