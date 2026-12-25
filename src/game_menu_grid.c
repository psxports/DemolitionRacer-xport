#include <stdint.h>

#include "draft_signatures.h"

MENU_GRID menu_grid;

void menu_grid_init(void)
{
    FUNCTION_MARKER(0x80091040u, "PRES.BIN");
    uint32 x, y, index;
    for (x = 0u; (int32_t)x < (int32_t)MENU_GRID_COLS; ++x)
        for (y = 0u; (int32_t)y < (int32_t)MENU_GRID_ROWS; ++y)
            menu_grid.cell[x + y * MENU_GRID_COLS] = 0u;
    for (x = 0u; (int32_t)x < (int32_t)MENU_GRID_TYPES; ++x)
    {
        uint8 *count = menu_grid.remaining + x;
        uint32 value = MENU_GRID_PER_TYPE;
        *count = (uint8)value;
    }
    for (index = 0u; (int32_t)index < (int32_t)(MENU_GRID_COLS * MENU_GRID_ROWS * 2u); ++index)
    {
        POLY_F4 *poly = &menu_grid.quad[index];
        setPolyF4(poly);
        setRGB0(poly, 0x40u, 0x40u, 0x40u);
    }
    for (index = 0u; index < 2u; ++index)
    {
        POLY_F3 *poly0 = &menu_grid.triangle[0][index];
        POLY_F3 *poly1 = &menu_grid.triangle[1][index];
        setPolyF3(poly0);
        setRGB0(poly0, 0x10u, 0xF0u, 0x10u);
        setPolyF3(poly1);
        setRGB0(poly1, 0x10u, 0xF0u, 0x10u);
    }
    menu_grid.reset_word = 0u;
}
