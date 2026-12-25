#include "draft_signatures.h"
#include <string.h>
#if defined(AP_WEB)
#include <stdlib.h>
#endif

/* Unverified draft bodies; dependencies remain declarations */
/* TODO: Supply native-buffer adapters without guest stack emulation */
sint32 draft_agent1_missing_draw_mode(sint32 mode);
sint32 draft_agent1_missing_draw_sync(sint32 mode);
sint32 draft_agent1_missing_load_image(const sint16 *rect, uint32 pixels);
sint32 draft_agent1_missing_clear_image(const sint16 *rect, uint32 red, uint32 green, uint32 blue);
uint32 draft_agent1_missing_vsync_callback(uint32 callback);
sint32 draft_agent1_missing_cd_pause(sint32 mode);
sint32 CdReset(sint32 mode);
sint32 draft_agent1_missing_cd_command(uint32 command, const uint8 *parameters, uint8 *result);
sint32 draft_agent1_missing_cd_command_wait(uint32 command, const uint8 *parameters);
sint32 CdControlBPSX(uint8 command, uint8 *parameters, uint8 *result);
sint32 draft_agent1_missing_cd_position_to_sector(const uint8 *position);
void draft_agent1_missing_cd_sector_to_position(uint32 sector, uint8 *position);
sint32 draft_agent1_missing_diagnostic(const char *format, ...);
uint32 draft_agent1_missing_add_primitives(uint32 *ordering_table, uint32 primitive);
uint32 draft_agent1_missing_event_operation(uint32 event);
uint32 draft_agent1_missing_bios_b0_42(uint32 pattern, uint32 directory_entry);





sint32 sub_8001FEF4(void)
{
    return draft_agent1_missing_cd_pause(1);
}







sint32 sub_80023FDC(uint32 index)
{
    uint32 row = 0x80074700u + 4396u * index;
    uint32 count;
    for (count = 0; count < 15u; ++count, row += 292u)
        if ((sint16)r_u16(row) == 0)
            return 0;
    return 1;
}

uint32 sub_8002B6CC(void)
{
    uint32 pixels, page;
    frame_state.buffer_index = 0;
    sub_8004225C("PRES\\CD.TIM", r_u32(0x80065344u), 10240u);
    pixels = r_u32(0x80065344u) + 20u;
    page = r_u32(0x80065218u);
    w_u32(0x80065344u, pixels);
    w_u16(0x800650AAu, (uint16)((page << 8) + 128u));
    draft_agent1_missing_load_image((const sint16 *)psx_addr(0x800650A8u, 8u), pixels);
    draft_agent1_missing_draw_sync(0);
    w_u8(0x80078C5Bu, 9);
    w_u8(0x80078C5Fu, 44);
    w_u8(0x80078C75u, 191);
    w_u8(0x80078C7Du, 191);
    w_u8(0x80078C6Cu, 63);
    w_u8(0x80078C7Cu, 63);
    w_u16(0x80078C62u, 180);
    w_u16(0x80078C6Au, 180);
    w_u8(0x80078C64u, 0);
    w_u8(0x80078C65u, 128);
    w_u8(0x80078C6Du, 128);
    w_u8(0x80078C74u, 0);
    w_u16(0x80078C60u, 256);
    w_u16(0x80078C68u, 319);
    w_u16(0x80078C70u, 256);
    w_u16(0x80078C72u, 243);
    w_u16(0x80078C78u, 319);
    w_u16(0x80078C7Au, 243);
    w_u8(0x80078C5Cu, 128);
    w_u8(0x80078C5Du, 128);
    w_u8(0x80078C5Eu, 128);
    page = r_u32(0x80065218u) << 8;
    w_u16(0x80078C6Eu, (uint16)(((page & 256u) >> 4) | 256u | ((page & 512u) << 2)));
    return draft_agent1_missing_vsync_callback(0x8002B6ACu);
}

sint32 sub_8002B840(void)
{
    sint16 rect[4] = {0, 0, 320, 512};
    draft_agent1_missing_vsync_callback(0);
    return draft_agent1_missing_clear_image(rect, 0, 0, 0);
}








void sub_8003BC14(void)
{
}


uint32 sub_80042E98(uint32 selector)
{
    if (!selector)
        return draft_agent1_missing_event_operation(0xF2000002u);
    if (selector == 1u)
        return draft_agent1_missing_event_operation(0xF2000001u);
    return 1u;
}

uint32 sub_80058548(uint32 pattern, uint32 directory_entry)
{
    /* TODO: Provisional BIOS B0:0x42 ABI needs caller review */
    return draft_agent1_missing_bios_b0_42(pattern, directory_entry);
}
