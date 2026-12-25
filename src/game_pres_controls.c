#include "draft_signatures.h"


const TEXTURE_RECORD *controls_icon_tex;

static void controls_availability(void)
{
    uint32 first = menu_nav.grp[0], disabled = r_u32(0x80064E5Cu) != 1u;
    menu_objects.node[first].disabled = disabled;
    menu_objects.node[(first+1u)].disabled = disabled;
}

static void controls_indicators(sint32 flags)
{
    uint32 first = menu_nav.grp[1];
    menu_object_apply_flags(flags, menu_objects.node + (first + 1u));
    menu_object_apply_flags(flags, menu_objects.node + (menu_nav.grp[1] + 2u));
}

void controls_menu_init(void)
{
    FUNCTION_MARKER(0x8009AE08u, "PRES.BIN");
    uint32 i;
    const TEXTURE_RECORD *texture;
    w_u32(0x80064E60u, 0u);
    w_u32(0x80064E58u, 512u);
    texture = texture_lookup("cross");
    controls_icon_tex = texture;
    for (i = 0; i < 2u; ++i)
    {
        uint32 p = 0x80074590u + i * 40u;
        uint32 u = texture->u, v = texture->v;
        uint32 width = texture->w, height = texture->h;
        w_u8(p + 3u, 9u);
        w_u8(p + 7u, 0x2eu);
        w_u8(p + 12u, u);
        w_u8(p + 13u, v);
        w_u8(p + 20u, u + width - 1u);
        w_u8(p + 21u, v);
        w_u8(p + 28u, u);
        w_u8(p + 29u, v + height - 1u);
        w_u8(p + 36u, u + width - 1u);
        w_u8(p + 37u, v + height - 1u);
        w_u8(p + 4u, 128u);
        w_u8(p + 5u, 128u);
        w_u8(p + 6u, 128u);
        w_u16(p + 22u, texture->tpage);
        w_u16(p + 14u, texture->clut);
    }
    w_u32(0x80064E68u, 0u);
    controls_availability();
    controls_indicators(16);
}

void pres_8009B094(uint32 object)
{
    uint32 buttons;
    sub_80021DB8();
    controls_availability();
    if (r_u32(0x80064E68u) == 5u)
    {
        w_u32(0x80064BECu, 1u);
        controls_indicators(512);
    }
    else
        w_u32(0x80064BECu, 0u);
    buttons = pad_inputs[0].pressed;
    if ((buttons & 0x1000u) || !(buttons & 0x4008u) || menu_flow.anim_phase)
        return;
    sub_8001D01C(0u);
    if (r_u32(0x80064E5Cu) == 1u)
    {
        if (object == 0x800A958Cu)
            w_u32(0x80064E68u, 12u);
        if (object == 0x800A95ECu)
            w_u32(0x80064E68u, 6u);
    }
    if (object == 0x800A9644u)
        menu_flow.next_scr = 2u;
}
