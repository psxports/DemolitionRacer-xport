#include "game.h"

PAD_INPUT pad_inputs[2];
PAD_ACTUATOR pad_actuators[2];
uint8 pad_packet_bytes[2][34];
static uint8 pad_actuator_alignment[6] = {0, 1, 255, 255, 255, 255};

void pads_init(void)
{
    FUNCTION_MARKER(0x8003A448, "SLUS_009.69");
    PadInitDirect(pad_packet_bytes[0], pad_packet_bytes[1]);
    PadStartCom();
}

void pads_set_rumble(uint32 player, uint32 first, uint32 second)
{
    FUNCTION_MARKER(0x8003AAC8, "SLUS_009.69");
    PAD_ACTUATOR *actuator = pad_actuators + player;
    if (first != ~0u)
        actuator->command[0] = (uint8)first;
    if (second != ~0u)
        actuator->command[1] = (uint8)second;
}

uint32 pads_sample(void)
{
    FUNCTION_MARKER(0x8003A578, "SLUS_009.69");
    uint32 player, state, port, buttons, previous, value, mode;
    uint8 *packet;
    PAD_ACTUATOR *actuator;
    for (player = 0; player < 2; ++player)
    {
        packet = online_active() ? online_packet(player) : pad_packet_bytes[player];
        port = online_active() ? 0 : player * 16;
        state = (packet[0] | (uint32)packet[1] << 8) & 0xF0FF;
        pad_inputs[player].type = state;
        if (state == 0x4000 || state == 0x5000 || state == 0x7000)
        {
            actuator = pad_actuators + player;
            mode = online_active() && player != 0 ? 0 : PadGetState((sint32)port);
            mode = mode <= 1 ? 0 : mode == 4 || mode == 5 ? 3 : mode == 6 ? 1 : 2;
            if (mode == 1)
            {
                if (actuator->aligned != 0)
                {
                    /* Preserve the original digital-pad alignment restriction */
                    if (packet[1] >> 4 != 4)
                        PadSetActAlign((sint32)port, pad_actuator_alignment);
                    PadSetAct((sint32)port, actuator->command, 2);
                }
                else if (packet[1] >> 4 != 4 && (uint32)PadSetActAlign((sint32)port, pad_actuator_alignment) != 0)
                    actuator->aligned = 1;
            }
            else
                actuator->aligned = 0;
            if (state != 0x4000)
                pad_inputs[player].steering = packet[6];
            buttons = ~(packet[2] | (uint32)packet[3] << 8);
            previous = pad_inputs[player].previous_buttons;
            pad_inputs[player].pressed = (uint16)(~previous & buttons);
            pad_inputs[player].buttons = (uint16)buttons;
            pad_inputs[player].previous_buttons = buttons;
            if (state != 0x4000)
            {
                if (pad_inputs[player].brake_mask != 0)
                {
                    buttons = pad_inputs[player].buttons;
                    value = (buttons & pad_inputs[player].acceleration_mask) != 0 ? 256 : 0;
                    pad_inputs[player].acceleration = value;
                    value = (buttons & pad_inputs[player].brake_mask) != 0 ? 256 : 0;
                    pad_inputs[player].brake = value;
                }
                else
                {
                    value = packet[5];
                    if (value >= 128)
                    {
                        pad_inputs[player].acceleration = 0;
                        pad_inputs[player].brake = (value - 127) * 2;
                    }
                    else
                    {
                        pad_inputs[player].acceleration = (128 - value) * 2;
                        pad_inputs[player].brake = 0;
                    }
                }
            }
        }
        else if (state == 0x2000)
        {
            pad_inputs[player].steering = packet[4];
            pad_inputs[player].acceleration = packet[5];
            pad_inputs[player].brake = packet[6];
            buttons = ~(packet[2] | (uint32)packet[3] << 8);
            if (pad_inputs[player].acceleration >= 65)
                buttons |= 0x4000;
            if (packet[7] >= 65)
                buttons |= 0x400;
            previous = pad_inputs[player].previous_buttons;
            pad_inputs[player].pressed = (uint16)(~previous & buttons);
            pad_inputs[player].buttons = (uint16)buttons;
            pad_inputs[player].previous_buttons = buttons;
        }
        else
        {
            pad_inputs[player].buttons = 0;
            pad_inputs[player].pressed = 0;
            pad_inputs[player].steering = 0;
            pad_inputs[player].acceleration = 0;
            pad_inputs[player].brake = 0;
        }
    }
    return 0;
}

const RACE_INPUT_STATE race_input_defaults = {
    {
     {16384, 32768, 256, 128, 32, 512, 4096, 8192, 128, 80, 32, 32, 192, 32, 192, 256},
     {16384, 32768, 256, 128, 32, 512, 4096, 8192, 128, 80, 32, 32, 192, 32, 192, 256},
     },
    {0, 0},
    64,
    0,
    0,
    {0, 0},
    {0, 0},
    {0, 0},
};

RACE_INPUT_STATE race_input;
