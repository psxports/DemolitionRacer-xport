#include "draft_signatures.h"
uint32 sub_80043450(uint32 x, uint32 z);

/* signed overflow indexes the halfwords at SLUS_009.69 0x80060040..0x800601BF */
static const sint16 negative_root_coefficients[192] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    125, 91, 28032, 21688, -16688, 0, 0, -17792, 22528, 21248, 1238, 819,
    1008, 551, 884, 495, 820, 437, 0, 0, 0, 0, 0, 0,
    0, 0, 436, 310, 184, 92, -32768, -32768, 0, 0, 51, 37,
    28912, 20392, -17184, 17424, -16144, -25600, 21120, 20160, 996, 795, 932, 687,
    882, 614, 796, 605, 604, 398, 559, 309, 466, 183, 399, 181,
    180, 128, 76, 38, -32768, -32768, 0, 0, 177, 127, 28912, 20392,
    -17184, 17680, -16656, -19264, 21120, 20160, 2308, 1899, 2084, 1631, 1954, 1558,
    1900, 1517, 1516, 1070, 1295, 773, 1122, 695, 1071, 613, 612, 434,
    256, 128, -32768, -32768, 0, 0, 227, 169, 28512, 20392, -17184, 17680,
    -16656, -22912, 22144, 21184, 3579, 2904, 3337, 2620, 3033, 2419, 2905, 2266,
    2265, 1513, 2028, 1200, 1775, 978, 1514, 797, 796, 568, 340, 170,
    -32768, -32768, 0, 0, 421, 313, 24576, 20480, 19456, -18432, -17408, -16384,
    24576, 23552, 5562, 4539, 5314, 4285, 4540, 3521, 4544, 3523, 3520, 2497,
    3012, 1985, 2560, 1741, 2498, 1473, 1472, 1050, 628, 314, -32768, -32768,
    0, 0, 829, 561, 32256, 20480, -19456, -20480, 19456, -20480, 24576, 21504,
};

uint32 race_sqrt(uint32 value)
{
    if (value == 0xFFFFFFFFu)
        return SquareRoot0(-1);
    return SquareRoot0WithNegativeTable(value, negative_root_coefficients);
}

uint32 race_sqrt_q12(uint32 value)
{
    uint32 even, coefficient;
    sint32 index, shift;
    if ((sint32)value >= 0)
        return SquareRoot12((sint32)value);

    /* this image has distinct coefficients before the shared positive table */
    xport_gte_write_data(30u, value);
    even = xport_gte_read_data(31u) & ~1u;
    if (even == 32u)
        return 0u;
    index = even >= 24u ? (sint32)(value << (even - 24u)) : (sint32)value >> (24u - even);
    XASSERT(index >= -256 && index <= -65);
    coefficient = (uint32)(sint32)negative_root_coefficients[index + 256];
    shift = (19 - (sint32)even) >> 1;
    return shift < 0 ? coefficient >> -shift : coefficient << shift;
}

uint32 vehicle_align_pitch_roll(sint16 angles[3], const VEHICLE_GROUND *ground)
{
    FUNCTION_MARKER(0x8002F5F8u, "SLUS_009.69");
    uint32 x, z, y, horizontal, result;
    x = (uint32)((sint32)((uint32)ground->wheel_point[0][0] + (uint32)ground->wheel_point[2][0] - (uint32)ground->wheel_point[1][0] - (uint32)ground->wheel_point[3][0]) >> 8);
    z = (uint32)((sint32)((uint32)ground->wheel_point[0][2] + (uint32)ground->wheel_point[2][2] - (uint32)ground->wheel_point[1][2] - (uint32)ground->wheel_point[3][2]) >> 8);
    y = (uint32)((sint32)((uint32)ground->wheel_point[0][1] + (uint32)ground->travel[0] + (uint32)ground->wheel_point[2][1] + (uint32)ground->travel[2] - (uint32)ground->wheel_point[1][1] - (uint32)ground->travel[1] - (uint32)ground->wheel_point[3][1] - (uint32)ground->travel[3]) >> 8);
    horizontal = race_sqrt(x * x + z * z);
    result = sub_80043450(0u - y, horizontal);
    angles[2] = (sint16)(uint16)result;
    x = (uint32)((sint32)((uint32)ground->wheel_point[0][0] + (uint32)ground->wheel_point[1][0] - (uint32)ground->wheel_point[2][0] - (uint32)ground->wheel_point[3][0]) >> 8);
    z = (uint32)((sint32)((uint32)ground->wheel_point[0][2] + (uint32)ground->wheel_point[1][2] - (uint32)ground->wheel_point[2][2] - (uint32)ground->wheel_point[3][2]) >> 8);
    y = (uint32)((sint32)((uint32)ground->wheel_point[0][1] + (uint32)ground->travel[0] + (uint32)ground->wheel_point[1][1] + (uint32)ground->travel[1] - (uint32)ground->wheel_point[2][1] - (uint32)ground->travel[2] - (uint32)ground->wheel_point[3][1] - (uint32)ground->travel[3]) >> 8);
    horizontal = race_sqrt(x * x + z * z);
    result = sub_80043450(0u - y, horizontal);
    angles[0] = (sint16)(uint16)result;
    return result;
}

uint32 vehicle_align_pitch(sint16 angles[3], const VEHICLE_GROUND *ground)
{
    FUNCTION_MARKER(0x8002F78Cu, "SLUS_009.69");
    uint32 x, z, y, result;
    x = (uint32)((sint32)((uint32)ground->wheel_point[0][0] + (uint32)ground->wheel_point[1][0] - (uint32)ground->wheel_point[2][0] - (uint32)ground->wheel_point[3][0]) >> 8);
    z = (uint32)((sint32)((uint32)ground->wheel_point[0][2] + (uint32)ground->wheel_point[1][2] - (uint32)ground->wheel_point[2][2] - (uint32)ground->wheel_point[3][2]) >> 8);
    y = (uint32)((sint32)((uint32)ground->wheel_point[0][1] + (uint32)ground->travel[0] + (uint32)ground->wheel_point[1][1] + (uint32)ground->travel[1] - (uint32)ground->wheel_point[2][1] - (uint32)ground->travel[2] - (uint32)ground->wheel_point[3][1] - (uint32)ground->travel[3]) >> 8);
    result = sub_80043450(0u - y, race_sqrt(x * x + z * z));
    angles[0] = (sint16)(uint16)result;
    return result;
}

uint32 vehicle_align_roll(sint16 angles[3], const VEHICLE_GROUND *ground)
{
    FUNCTION_MARKER(0x8002F860u, "SLUS_009.69");
    uint32 x, z, y, result;
    x = (uint32)((sint32)((uint32)ground->wheel_point[0][0] + (uint32)ground->wheel_point[2][0] - (uint32)ground->wheel_point[1][0] - (uint32)ground->wheel_point[3][0]) >> 8);
    z = (uint32)((sint32)((uint32)ground->wheel_point[0][2] + (uint32)ground->wheel_point[2][2] - (uint32)ground->wheel_point[1][2] - (uint32)ground->wheel_point[3][2]) >> 8);
    y = (uint32)((sint32)((uint32)ground->wheel_point[0][1] + (uint32)ground->travel[0] + (uint32)ground->wheel_point[2][1] + (uint32)ground->travel[2] - (uint32)ground->wheel_point[1][1] - (uint32)ground->travel[1] - (uint32)ground->wheel_point[3][1] - (uint32)ground->travel[3]) >> 8);
    result = sub_80043450(0u - y, race_sqrt(x * x + z * z));
    angles[2] = (sint16)(uint16)result;
    return result;
}
