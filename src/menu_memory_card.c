#include <stdlib.h>

#include "game.h"
#include "psx_gpu.h"

static void card_menu_availability(void)
{
    uint32 first = menu_nav.grp[0], disabled = card_dialog.ready != 1;
    menu_objects.node[first].disabled = disabled;
    menu_objects.node[(first + 1)].disabled = disabled;
}

static void card_menu_indicators(sint32 flags)
{
    menu_object_apply_flags(flags, menu_objects.node + (menu_nav.grp[1] + 1));
    menu_object_apply_flags(flags, menu_objects.node + (menu_nav.grp[1] + 2));
}

void card_menu_init(void)
{
    FUNCTION_MARKER(0x8009AE08, "PRES.BIN");
    uint32 i;
    const TEXTURE_RECORD *texture;
    card_dialog.race_font = 0;
    card_dialog.width = 512;
    texture = texture_lookup("cross");
    card_dialog.icon = texture;
    {
        sint32 registered = gpu_register_packet_range(card_dialog.cross, sizeof(card_dialog.cross));
        XASSERT(registered);
    }
    for (i = 0; i < 2; ++i)
    {
        POLY_FT4 *packet = &card_dialog.cross[i];
        uint32 u = texture->u, v = texture->v;
        uint32 width = texture->w, height = texture->h;
        setPolyFT4(packet);
        setSemiTrans(packet, 1);
        setUV4(packet, u, v, u + width - 1u, v, u, v + height - 1u, u + width - 1u, v + height - 1u);
        setRGB0(packet, 128u, 128u, 128u);
        packet->p[1].attr = texture->tpage;
        packet->p[0].attr = texture->clut;
    }
    card_dialog.state = 0;
    card_menu_availability();
    card_menu_indicators(16);
}

void card_menu_update(MENU_LABEL_ID object)
{
    card_dialog_update();
    card_menu_availability();
    if (card_dialog.state == 5)
    {
        menu_session.input_enabled = 1;
        card_menu_indicators(512);
    }
    else
        menu_session.input_enabled = 0;
    if (pad_inputs[0].pressed & 0x1000 || !(pad_inputs[0].pressed & 0x4008) || menu_flow.anim_phase)
        return;
    audio_play_menu_sound(0);
    if (card_dialog.ready == 1)
    {
        if (object == LABEL_SAVE)
            card_dialog.state = 12;
        if (object == LABEL_LOAD)
            card_dialog.state = 6;
    }
    if (object == LABEL_EXIT)
        menu_flow.next_scr = 2;
}
