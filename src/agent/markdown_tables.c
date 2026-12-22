/* CJK/wide-character-aware re-alignment of model-emitted markdown tables.
 *
 * Port of agent/markdown_tables.py (realign_markdown_tables).
 *
 * ONE implementation: every stage below -- split_row, row_is_divider,
 * str_width, render_block, render_vertical, wrap_to_width -- is the single
 * copy used by md_realign_markdown_tables(). The two earlier pipelines that
 * used to live in this file (a byte-per-cell splitter/renderer at the top and
 * the mt_* "gaps" block at the bottom) are gone; the legacy names declared in
 * slermes_markdown_tables.h forward onto this implementation.
 *
 * Display width is measured with our own UTF-8 decoder plus a range table
 * generated from the reference's own wcwidth 0.9.2 answers (one range per run
 * of code points sharing a width). No setlocale()/mbrtowc(): on Windows
 * "C.UTF-8" is not a valid locale name, so the previous code silently
 * measured every multi-byte cell as zero cells and CJK columns collapsed.
 */

#include "slermes_markdown_tables.h"
#include "agent/markdown_tables.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MIN_COL_WIDTH 3

/* ------------------------------------------------------------------ */
/*  UTF-8 decode + display width (port of _disp_width / wcswidth)     */
/* ------------------------------------------------------------------ */

/* Code points of width 0 and width 2 exactly as wcwidth 0.9.2 answers them;
 * everything else is one cell, 0x01-0x1F and 0x7F-0x9F are non-printable. */

static const uint32_t ZERO_WIDTH[][2] = {
    {0x0,0x0}, {0x300,0x36F}, {0x483,0x489}, {0x591,0x5BD},
    {0x5BF,0x5BF}, {0x5C1,0x5C2}, {0x5C4,0x5C5}, {0x5C7,0x5C9},
    {0x610,0x61A}, {0x61C,0x61C}, {0x64B,0x65F}, {0x670,0x670},
    {0x6D6,0x6DC}, {0x6DF,0x6E4}, {0x6E7,0x6E8}, {0x6EA,0x6ED},
    {0x711,0x711}, {0x730,0x74A}, {0x7A6,0x7B0}, {0x7EB,0x7F3},
    {0x7FD,0x7FD}, {0x816,0x819}, {0x81B,0x823}, {0x825,0x827},
    {0x829,0x82D}, {0x859,0x85B}, {0x897,0x89F}, {0x8CA,0x8E1},
    {0x8E3,0x903}, {0x93A,0x93C}, {0x93E,0x94F}, {0x951,0x957},
    {0x962,0x963}, {0x981,0x983}, {0x9BC,0x9BC}, {0x9BE,0x9C4},
    {0x9C7,0x9C8}, {0x9CB,0x9CD}, {0x9D7,0x9D7}, {0x9E2,0x9E3},
    {0x9FE,0x9FE}, {0xA01,0xA03}, {0xA3C,0xA3C}, {0xA3E,0xA42},
    {0xA47,0xA48}, {0xA4B,0xA4D}, {0xA51,0xA51}, {0xA70,0xA71},
    {0xA75,0xA75}, {0xA81,0xA83}, {0xABC,0xABC}, {0xABE,0xAC5},
    {0xAC7,0xAC9}, {0xACB,0xACD}, {0xAE2,0xAE3}, {0xAFA,0xAFF},
    {0xB01,0xB03}, {0xB3C,0xB3C}, {0xB3E,0xB44}, {0xB47,0xB48},
    {0xB4B,0xB4D}, {0xB53,0xB57}, {0xB62,0xB63}, {0xB82,0xB82},
    {0xBBE,0xBC2}, {0xBC6,0xBC8}, {0xBCA,0xBCD}, {0xBD7,0xBD7},
    {0xC00,0xC04}, {0xC3C,0xC3C}, {0xC3E,0xC44}, {0xC46,0xC48},
    {0xC4A,0xC4D}, {0xC55,0xC56}, {0xC62,0xC63}, {0xC81,0xC83},
    {0xCBC,0xCBC}, {0xCBE,0xCC4}, {0xCC6,0xCC8}, {0xCCA,0xCCD},
    {0xCD5,0xCD6}, {0xCE2,0xCE3}, {0xCF3,0xCF3}, {0xD00,0xD03},
    {0xD3B,0xD3C}, {0xD3E,0xD44}, {0xD46,0xD48}, {0xD4A,0xD4D},
    {0xD57,0xD57}, {0xD62,0xD63}, {0xD81,0xD83}, {0xDCA,0xDCA},
    {0xDCF,0xDD4}, {0xDD6,0xDD6}, {0xDD8,0xDDF}, {0xDF2,0xDF3},
    {0xE31,0xE31}, {0xE34,0xE3A}, {0xE47,0xE4E}, {0xEB1,0xEB1},
    {0xEB4,0xEBC}, {0xEC8,0xECE}, {0xF18,0xF19}, {0xF35,0xF35},
    {0xF37,0xF37}, {0xF39,0xF39}, {0xF3E,0xF3F}, {0xF71,0xF84},
    {0xF86,0xF87}, {0xF8D,0xF97}, {0xF99,0xFBC}, {0xFC6,0xFC6},
    {0x102B,0x103E}, {0x1056,0x1059}, {0x105E,0x1060}, {0x1062,0x1064},
    {0x1067,0x106D}, {0x1071,0x1074}, {0x1082,0x108D}, {0x108F,0x108F},
    {0x109A,0x109D}, {0x1160,0x11FF}, {0x135D,0x135F}, {0x1712,0x1715},
    {0x1732,0x1734}, {0x1752,0x1753}, {0x1772,0x1773}, {0x17B4,0x17D3},
    {0x17DD,0x17DD}, {0x180B,0x180F}, {0x1885,0x1886}, {0x18A9,0x18A9},
    {0x1920,0x192B}, {0x1930,0x193B}, {0x1A17,0x1A1B}, {0x1A55,0x1A5E},
    {0x1A60,0x1A7C}, {0x1A7F,0x1A7F}, {0x1AB0,0x1AF0}, {0x1B00,0x1B04},
    {0x1B34,0x1B44}, {0x1B6B,0x1B73}, {0x1B80,0x1B82}, {0x1BA1,0x1BAD},
    {0x1BE6,0x1BF3}, {0x1C24,0x1C37}, {0x1CD0,0x1CD2}, {0x1CD4,0x1CE8},
    {0x1CED,0x1CED}, {0x1CF4,0x1CF4}, {0x1CF7,0x1CF9}, {0x1DC0,0x1DFF},
    {0x200B,0x200F}, {0x2028,0x202E}, {0x2060,0x206F}, {0x20D0,0x20F0},
    {0x2CEF,0x2CF1}, {0x2D7F,0x2D7F}, {0x2DE0,0x2DFF}, {0x302A,0x302F},
    {0x3099,0x309A}, {0x3164,0x3164}, {0xA66F,0xA672}, {0xA674,0xA67D},
    {0xA69E,0xA69F}, {0xA6F0,0xA6F1}, {0xA802,0xA802}, {0xA806,0xA806},
    {0xA80B,0xA80B}, {0xA823,0xA827}, {0xA82C,0xA82C}, {0xA880,0xA881},
    {0xA8B4,0xA8C5}, {0xA8E0,0xA8F1}, {0xA8FF,0xA8FF}, {0xA926,0xA92D},
    {0xA947,0xA953}, {0xA980,0xA983}, {0xA9B3,0xA9C0}, {0xA9E5,0xA9E5},
    {0xAA29,0xAA36}, {0xAA43,0xAA43}, {0xAA4C,0xAA4D}, {0xAA7B,0xAA7D},
    {0xAAB0,0xAAB0}, {0xAAB2,0xAAB4}, {0xAAB7,0xAAB8}, {0xAABE,0xAABF},
    {0xAAC1,0xAAC1}, {0xAAEB,0xAAEF}, {0xAAF5,0xAAF6}, {0xABE3,0xABEA},
    {0xABEC,0xABED}, {0xD7B0,0xD7FF}, {0xFB1E,0xFB1E}, {0xFE00,0xFE0F},
    {0xFE20,0xFE2F}, {0xFEFF,0xFEFF}, {0xFFA0,0xFFA0}, {0xFFF0,0xFFFB},
    {0x101FD,0x101FD}, {0x102E0,0x102E0}, {0x10376,0x1037A}, {0x10A01,0x10A03},
    {0x10A05,0x10A06}, {0x10A0C,0x10A0F}, {0x10A38,0x10A3A}, {0x10A3F,0x10A3F},
    {0x10AE5,0x10AE6}, {0x10D24,0x10D27}, {0x10D69,0x10D6D}, {0x10EAB,0x10EAC},
    {0x10ECB,0x10ECF}, {0x10EF0,0x10EFF}, {0x10F46,0x10F50}, {0x10F82,0x10F85},
    {0x11000,0x11002}, {0x11038,0x11046}, {0x11070,0x11070}, {0x11073,0x11074},
    {0x1107F,0x11082}, {0x110B0,0x110BA}, {0x110C2,0x110C2}, {0x11100,0x11102},
    {0x11127,0x11134}, {0x11145,0x11146}, {0x11173,0x11173}, {0x11180,0x11182},
    {0x111B3,0x111C0}, {0x111C9,0x111CC}, {0x111CE,0x111CF}, {0x1122C,0x11237},
    {0x1123E,0x1123E}, {0x11241,0x11241}, {0x112DF,0x112EA}, {0x11300,0x11303},
    {0x1133B,0x1133C}, {0x1133E,0x11344}, {0x11347,0x11348}, {0x1134B,0x1134D},
    {0x11357,0x11357}, {0x11362,0x11363}, {0x11366,0x1136C}, {0x11370,0x11374},
    {0x113B8,0x113C0}, {0x113C2,0x113C2}, {0x113C5,0x113C5}, {0x113C7,0x113CA},
    {0x113CC,0x113D0}, {0x113D2,0x113D2}, {0x113E1,0x113E2}, {0x11435,0x11446},
    {0x1145E,0x1145E}, {0x114B0,0x114C3}, {0x115AF,0x115B5}, {0x115B8,0x115C0},
    {0x115DC,0x115DD}, {0x11630,0x11640}, {0x116AB,0x116B7}, {0x1171D,0x1172B},
    {0x1182C,0x1183A}, {0x11930,0x11935}, {0x11937,0x11938}, {0x1193B,0x1193E},
    {0x11940,0x11940}, {0x11942,0x11943}, {0x119D1,0x119D7}, {0x119DA,0x119E0},
    {0x119E4,0x119E4}, {0x11A01,0x11A0A}, {0x11A33,0x11A39}, {0x11A3B,0x11A3E},
    {0x11A47,0x11A47}, {0x11A51,0x11A5B}, {0x11A8A,0x11A99}, {0x11B60,0x11B67},
    {0x11C2F,0x11C36}, {0x11C38,0x11C3F}, {0x11C92,0x11CA7}, {0x11CA9,0x11CB6},
    {0x11D31,0x11D36}, {0x11D3A,0x11D3A}, {0x11D3C,0x11D3D}, {0x11D3F,0x11D45},
    {0x11D47,0x11D47}, {0x11D8A,0x11D8E}, {0x11D90,0x11D91}, {0x11D93,0x11D97},
    {0x11DF0,0x11DF0}, {0x11EF3,0x11EF6}, {0x11F00,0x11F01}, {0x11F03,0x11F03},
    {0x11F34,0x11F3A}, {0x11F3E,0x11F42}, {0x11F5A,0x11F5A}, {0x13430,0x13440},
    {0x13447,0x13455}, {0x1611E,0x1612F}, {0x16AF0,0x16AF4}, {0x16B30,0x16B36},
    {0x16F4F,0x16F4F}, {0x16F51,0x16F87}, {0x16F8F,0x16F92}, {0x16FE4,0x16FE4},
    {0x16FF0,0x16FF1}, {0x1BC9D,0x1BC9E}, {0x1BCA0,0x1BCA3}, {0x1CF00,0x1CF2D},
    {0x1CF30,0x1CF46}, {0x1D127,0x1D128}, {0x1D165,0x1D169}, {0x1D16D,0x1D182},
    {0x1D185,0x1D18B}, {0x1D1AA,0x1D1AD}, {0x1D242,0x1D244}, {0x1D250,0x1D252},
    {0x1D25B,0x1D25C}, {0x1D25F,0x1D25F}, {0x1D280,0x1D281}, {0x1DA00,0x1DA36},
    {0x1DA3B,0x1DA6C}, {0x1DA75,0x1DA75}, {0x1DA84,0x1DA84}, {0x1DA9B,0x1DA9F},
    {0x1DAA1,0x1DAAF}, {0x1E000,0x1E006}, {0x1E008,0x1E018}, {0x1E01B,0x1E021},
    {0x1E023,0x1E024}, {0x1E026,0x1E02A}, {0x1E08F,0x1E08F}, {0x1E130,0x1E136},
    {0x1E2AE,0x1E2AE}, {0x1E2EC,0x1E2EF}, {0x1E4EC,0x1E4EF}, {0x1E5EE,0x1E5EF},
    {0x1E6E3,0x1E6E3}, {0x1E6E6,0x1E6E6}, {0x1E6EE,0x1E6EF}, {0x1E6F5,0x1E6F5},
    {0x1E8D0,0x1E8D6}, {0x1E944,0x1E94A}, {0xE0000,0xE0FFF},
};

static const uint32_t WIDE_WIDTH[][2] = {
    {0x1100,0x115F}, {0x231A,0x231B}, {0x2329,0x232A}, {0x23E9,0x23EC},
    {0x23F0,0x23F0}, {0x23F3,0x23F3}, {0x25FD,0x25FE}, {0x2614,0x2615},
    {0x2630,0x2637}, {0x2648,0x2653}, {0x267F,0x267F}, {0x268A,0x268F},
    {0x2693,0x2693}, {0x26A1,0x26A1}, {0x26AA,0x26AB}, {0x26BD,0x26BE},
    {0x26C4,0x26C5}, {0x26CE,0x26CE}, {0x26D4,0x26D4}, {0x26EA,0x26EA},
    {0x26F2,0x26F3}, {0x26F5,0x26F5}, {0x26FA,0x26FA}, {0x26FD,0x26FD},
    {0x2705,0x2705}, {0x270A,0x270B}, {0x2728,0x2728}, {0x274C,0x274C},
    {0x274E,0x274E}, {0x2753,0x2755}, {0x2757,0x2757}, {0x2795,0x2797},
    {0x27B0,0x27B0}, {0x27BF,0x27BF}, {0x2B1B,0x2B1C}, {0x2B50,0x2B50},
    {0x2B55,0x2B55}, {0x2E80,0x2E99}, {0x2E9B,0x2EF3}, {0x2F00,0x2FD5},
    {0x2FF0,0x3029}, {0x3030,0x303E}, {0x3041,0x3096}, {0x309B,0x30FF},
    {0x3105,0x312F}, {0x3131,0x3163}, {0x3165,0x318E}, {0x3190,0x31E5},
    {0x31EF,0x321E}, {0x3220,0x3247}, {0x3250,0xA48C}, {0xA490,0xA4C6},
    {0xA960,0xA97C}, {0xAC00,0xD7A3}, {0xF900,0xFAFF}, {0xFE10,0xFE19},
    {0xFE30,0xFE52}, {0xFE54,0xFE66}, {0xFE68,0xFE6B}, {0xFF01,0xFF60},
    {0xFFE0,0xFFE6}, {0x16FE0,0x16FE3}, {0x16FF2,0x16FF6}, {0x17000,0x18CDA},
    {0x18CFF,0x18D20}, {0x18D80,0x18DF2}, {0x18E00,0x19191}, {0x191A0,0x191D2},
    {0x1AFF0,0x1AFF3}, {0x1AFF5,0x1AFFB}, {0x1AFFD,0x1AFFE}, {0x1B000,0x1B128},
    {0x1B132,0x1B132}, {0x1B150,0x1B152}, {0x1B155,0x1B155}, {0x1B164,0x1B168},
    {0x1B170,0x1B2FB}, {0x1D300,0x1D356}, {0x1D360,0x1D376}, {0x1F004,0x1F004},
    {0x1F0CF,0x1F0CF}, {0x1F18E,0x1F18E}, {0x1F191,0x1F19A}, {0x1F1AE,0x1F1AE},
    {0x1F1E6,0x1F202}, {0x1F210,0x1F23B}, {0x1F240,0x1F248}, {0x1F250,0x1F251},
    {0x1F260,0x1F265}, {0x1F300,0x1F320}, {0x1F32D,0x1F335}, {0x1F337,0x1F37C},
    {0x1F37E,0x1F393}, {0x1F3A0,0x1F3CA}, {0x1F3CF,0x1F3D3}, {0x1F3E0,0x1F3F0},
    {0x1F3F4,0x1F3F4}, {0x1F3F8,0x1F43E}, {0x1F440,0x1F440}, {0x1F442,0x1F4FC},
    {0x1F4FF,0x1F53D}, {0x1F54B,0x1F54E}, {0x1F550,0x1F567}, {0x1F57A,0x1F57A},
    {0x1F595,0x1F596}, {0x1F5A4,0x1F5A4}, {0x1F5FB,0x1F64F}, {0x1F680,0x1F6C5},
    {0x1F6CC,0x1F6CC}, {0x1F6D0,0x1F6D2}, {0x1F6D5,0x1F6D9}, {0x1F6DC,0x1F6DF},
    {0x1F6EB,0x1F6EC}, {0x1F6F4,0x1F6FC}, {0x1F7DA,0x1F7DA}, {0x1F7E0,0x1F7EB},
    {0x1F7F0,0x1F7F0}, {0x1F90C,0x1F93A}, {0x1F93C,0x1F945}, {0x1F947,0x1F9FF},
    {0x1FA70,0x1FA7C}, {0x1FA80,0x1FAC6}, {0x1FAC8,0x1FAC8}, {0x1FACC,0x1FADD},
    {0x1FADF,0x1FAEB}, {0x1FAEF,0x1FAFA}, {0x20000,0x2FFFD}, {0x30000,0x3FFFD},
};

static const uint32_t UNPRINTABLE[][2] = {
    {0x1,0x1F}, {0x7F,0x9F},
};

/* The reference calls wcwidth 0.9.2's wcswidth(), which measures grapheme
 * clusters, not bare code points. These five tables are that library's
 * sequence data, so a variation selector, a ZWJ join, a skin-tone modifier or a
 * spacing combining mark widens or narrows a cluster exactly as it does there:
 * "⚠️" is 2 cells, "👨‍👩‍👧" is 2, "🇯🇵" is 2. */

/* VS16 (U+FE0F) widens these narrow bases to two cells. */
static const uint32_t VS16_WIDENS[][2] = {
    {0x23,0x23}, {0x2A,0x2A}, {0x30,0x39}, {0xA9,0xA9},
    {0xAE,0xAE}, {0x203C,0x203C}, {0x2049,0x2049}, {0x2122,0x2122},
    {0x2139,0x2139}, {0x2194,0x2199}, {0x21A9,0x21AA}, {0x2328,0x2328},
    {0x23CF,0x23CF}, {0x23ED,0x23EF}, {0x23F1,0x23F2}, {0x23F8,0x23FA},
    {0x24C2,0x24C2}, {0x25AA,0x25AB}, {0x25B6,0x25B6}, {0x25C0,0x25C0},
    {0x25FB,0x25FC}, {0x2600,0x2604}, {0x260E,0x260E}, {0x2611,0x2611},
    {0x2618,0x2618}, {0x261D,0x261D}, {0x2620,0x2620}, {0x2622,0x2623},
    {0x2626,0x2626}, {0x262A,0x262A}, {0x262E,0x262F}, {0x2638,0x263A},
    {0x2640,0x2640}, {0x2642,0x2642}, {0x265F,0x2660}, {0x2663,0x2663},
    {0x2665,0x2666}, {0x2668,0x2668}, {0x267B,0x267B}, {0x267E,0x267E},
    {0x2692,0x2692}, {0x2694,0x2697}, {0x2699,0x2699}, {0x269B,0x269C},
    {0x26A0,0x26A0}, {0x26A7,0x26A7}, {0x26B0,0x26B1}, {0x26C8,0x26C8},
    {0x26CF,0x26CF}, {0x26D1,0x26D1}, {0x26D3,0x26D3}, {0x26E9,0x26E9},
    {0x26F0,0x26F1}, {0x26F4,0x26F4}, {0x26F7,0x26F9}, {0x2702,0x2702},
    {0x2708,0x2709}, {0x270C,0x270D}, {0x270F,0x270F}, {0x2712,0x2712},
    {0x2714,0x2714}, {0x2716,0x2716}, {0x271D,0x271D}, {0x2721,0x2721},
    {0x2733,0x2734}, {0x2744,0x2744}, {0x2747,0x2747}, {0x2763,0x2764},
    {0x27A1,0x27A1}, {0x2934,0x2935}, {0x2B05,0x2B07}, {0x1F170,0x1F171},
    {0x1F17E,0x1F17F}, {0x1F321,0x1F321}, {0x1F324,0x1F32C}, {0x1F336,0x1F336},
    {0x1F37D,0x1F37D}, {0x1F396,0x1F397}, {0x1F399,0x1F39B}, {0x1F39E,0x1F39F},
    {0x1F3CB,0x1F3CE}, {0x1F3D4,0x1F3DF}, {0x1F3F3,0x1F3F3}, {0x1F3F5,0x1F3F5},
    {0x1F3F7,0x1F3F7}, {0x1F43F,0x1F43F}, {0x1F441,0x1F441}, {0x1F4FD,0x1F4FD},
    {0x1F549,0x1F54A}, {0x1F56F,0x1F570}, {0x1F573,0x1F579}, {0x1F587,0x1F587},
    {0x1F58A,0x1F58D}, {0x1F590,0x1F590}, {0x1F5A5,0x1F5A5}, {0x1F5A8,0x1F5A8},
    {0x1F5B1,0x1F5B2}, {0x1F5BC,0x1F5BC}, {0x1F5C2,0x1F5C4}, {0x1F5D1,0x1F5D3},
    {0x1F5DC,0x1F5DE}, {0x1F5E1,0x1F5E1}, {0x1F5E3,0x1F5E3}, {0x1F5E8,0x1F5E8},
    {0x1F5EF,0x1F5EF}, {0x1F5F3,0x1F5F3}, {0x1F5FA,0x1F5FA}, {0x1F6CB,0x1F6CB},
    {0x1F6CD,0x1F6CF}, {0x1F6E0,0x1F6E5}, {0x1F6E9,0x1F6E9}, {0x1F6F0,0x1F6F0},
    {0x1F6F3,0x1F6F3},
};

/* VS15 (U+FE0E) narrows these wide bases by one cell. */
static const uint32_t VS15_NARROWS[][2] = {
    {0x231A,0x231B}, {0x23E9,0x23EC}, {0x23F0,0x23F0}, {0x23F3,0x23F3},
    {0x25FD,0x25FE}, {0x2614,0x2615}, {0x2648,0x2653}, {0x267F,0x267F},
    {0x2693,0x2693}, {0x26A1,0x26A1}, {0x26AA,0x26AB}, {0x26BD,0x26BE},
    {0x26C4,0x26C5}, {0x26CE,0x26CE}, {0x26D4,0x26D4}, {0x26EA,0x26EA},
    {0x26F2,0x26F3}, {0x26F5,0x26F5}, {0x26FA,0x26FA}, {0x26FD,0x26FD},
    {0x2705,0x2705}, {0x270A,0x270B}, {0x2728,0x2728}, {0x274C,0x274C},
    {0x274E,0x274E}, {0x2753,0x2755}, {0x2757,0x2757}, {0x2795,0x2797},
    {0x27B0,0x27B0}, {0x27BF,0x27BF}, {0x2B1B,0x2B1C}, {0x2B50,0x2B50},
    {0x2B55,0x2B55}, {0x3030,0x3030}, {0x303D,0x303D}, {0x3297,0x3297},
    {0x3299,0x3299}, {0x1F004,0x1F004}, {0x1F202,0x1F202}, {0x1F21A,0x1F21A},
    {0x1F22F,0x1F22F}, {0x1F237,0x1F237}, {0x1F30D,0x1F30F}, {0x1F315,0x1F315},
    {0x1F31C,0x1F31C}, {0x1F378,0x1F378}, {0x1F393,0x1F393}, {0x1F3A7,0x1F3A7},
    {0x1F3AC,0x1F3AE}, {0x1F3C2,0x1F3C2}, {0x1F3C4,0x1F3C4}, {0x1F3C6,0x1F3C6},
    {0x1F3CA,0x1F3CA}, {0x1F3E0,0x1F3E0}, {0x1F3ED,0x1F3ED}, {0x1F408,0x1F408},
    {0x1F415,0x1F415}, {0x1F41F,0x1F41F}, {0x1F426,0x1F426}, {0x1F442,0x1F442},
    {0x1F446,0x1F449}, {0x1F44D,0x1F44E}, {0x1F453,0x1F453}, {0x1F46A,0x1F46A},
    {0x1F47D,0x1F47D}, {0x1F4A3,0x1F4A3}, {0x1F4B0,0x1F4B0}, {0x1F4B3,0x1F4B3},
    {0x1F4BB,0x1F4BB}, {0x1F4BF,0x1F4BF}, {0x1F4CB,0x1F4CB}, {0x1F4DA,0x1F4DA},
    {0x1F4DF,0x1F4DF}, {0x1F4E4,0x1F4E6}, {0x1F4EA,0x1F4ED}, {0x1F4F7,0x1F4F7},
    {0x1F4F9,0x1F4FB}, {0x1F508,0x1F508}, {0x1F50D,0x1F50D}, {0x1F512,0x1F513},
    {0x1F550,0x1F567}, {0x1F610,0x1F610}, {0x1F687,0x1F687}, {0x1F68D,0x1F68D},
    {0x1F691,0x1F691}, {0x1F694,0x1F694}, {0x1F698,0x1F698}, {0x1F6AD,0x1F6AD},
    {0x1F6B2,0x1F6B2}, {0x1F6B9,0x1F6BA}, {0x1F6BC,0x1F6BC},
};

/* Spacing combining marks (Unicode Mc): a cluster reaching one is two cells. */
static const uint32_t SPACING_MARKS[][2] = {
    {0x903,0x903}, {0x93B,0x93B}, {0x93E,0x940}, {0x949,0x94C},
    {0x94E,0x94F}, {0x982,0x983}, {0x9BE,0x9C0}, {0x9C7,0x9C8},
    {0x9CB,0x9CC}, {0x9D7,0x9D7}, {0xA03,0xA03}, {0xA3E,0xA40},
    {0xA83,0xA83}, {0xABE,0xAC0}, {0xAC9,0xAC9}, {0xACB,0xACC},
    {0xB02,0xB03}, {0xB3E,0xB3E}, {0xB40,0xB40}, {0xB47,0xB48},
    {0xB4B,0xB4C}, {0xB57,0xB57}, {0xBBE,0xBBF}, {0xBC1,0xBC2},
    {0xBC6,0xBC8}, {0xBCA,0xBCC}, {0xBD7,0xBD7}, {0xC01,0xC03},
    {0xC41,0xC44}, {0xC82,0xC83}, {0xCBE,0xCBE}, {0xCC0,0xCC4},
    {0xCC7,0xCC8}, {0xCCA,0xCCB}, {0xCD5,0xCD6}, {0xCF3,0xCF3},
    {0xD02,0xD03}, {0xD3E,0xD40}, {0xD46,0xD48}, {0xD4A,0xD4C},
    {0xD57,0xD57}, {0xD82,0xD83}, {0xDCF,0xDD1}, {0xDD8,0xDDF},
    {0xDF2,0xDF3}, {0xF3E,0xF3F}, {0xF7F,0xF7F}, {0x102B,0x102C},
    {0x1031,0x1031}, {0x1038,0x1038}, {0x103B,0x103C}, {0x1056,0x1057},
    {0x1062,0x1064}, {0x1067,0x106D}, {0x1083,0x1084}, {0x1087,0x108C},
    {0x108F,0x108F}, {0x109A,0x109C}, {0x1715,0x1715}, {0x1734,0x1734},
    {0x17B6,0x17B6}, {0x17BE,0x17C5}, {0x17C7,0x17C8}, {0x1923,0x1926},
    {0x1929,0x192B}, {0x1930,0x1931}, {0x1933,0x1938}, {0x1A19,0x1A1A},
    {0x1A55,0x1A55}, {0x1A57,0x1A57}, {0x1A61,0x1A61}, {0x1A63,0x1A64},
    {0x1A6D,0x1A72}, {0x1B04,0x1B04}, {0x1B35,0x1B35}, {0x1B3B,0x1B3B},
    {0x1B3D,0x1B41}, {0x1B43,0x1B44}, {0x1B82,0x1B82}, {0x1BA1,0x1BA1},
    {0x1BA6,0x1BA7}, {0x1BAA,0x1BAA}, {0x1BE7,0x1BE7}, {0x1BEA,0x1BEC},
    {0x1BEE,0x1BEE}, {0x1BF2,0x1BF3}, {0x1C24,0x1C2B}, {0x1C34,0x1C35},
    {0x1CE1,0x1CE1}, {0x1CF7,0x1CF7}, {0x302E,0x302F}, {0xA823,0xA824},
    {0xA827,0xA827}, {0xA880,0xA881}, {0xA8B4,0xA8C3}, {0xA952,0xA953},
    {0xA983,0xA983}, {0xA9B4,0xA9B5}, {0xA9BA,0xA9BB}, {0xA9BE,0xA9C0},
    {0xAA2F,0xAA30}, {0xAA33,0xAA34}, {0xAA4D,0xAA4D}, {0xAA7B,0xAA7B},
    {0xAA7D,0xAA7D}, {0xAAEB,0xAAEB}, {0xAAEE,0xAAEF}, {0xAAF5,0xAAF5},
    {0xABE3,0xABE4}, {0xABE6,0xABE7}, {0xABE9,0xABEA}, {0xABEC,0xABEC},
    {0x11000,0x11000}, {0x11002,0x11002}, {0x11082,0x11082}, {0x110B0,0x110B2},
    {0x110B7,0x110B8}, {0x1112C,0x1112C}, {0x11145,0x11146}, {0x11182,0x11182},
    {0x111B3,0x111B5}, {0x111BF,0x111C0}, {0x111CE,0x111CE}, {0x1122C,0x1122E},
    {0x11232,0x11233}, {0x11235,0x11235}, {0x112E0,0x112E2}, {0x11302,0x11303},
    {0x1133E,0x1133F}, {0x11341,0x11344}, {0x11347,0x11348}, {0x1134B,0x1134D},
    {0x11357,0x11357}, {0x11362,0x11363}, {0x113B8,0x113BA}, {0x113C2,0x113C2},
    {0x113C5,0x113C5}, {0x113C7,0x113CA}, {0x113CC,0x113CD}, {0x113CF,0x113CF},
    {0x11435,0x11437}, {0x11440,0x11441}, {0x11445,0x11445}, {0x114B0,0x114B2},
    {0x114B9,0x114B9}, {0x114BB,0x114BE}, {0x114C1,0x114C1}, {0x115AF,0x115B1},
    {0x115B8,0x115BB}, {0x115BE,0x115BE}, {0x11630,0x11632}, {0x1163B,0x1163C},
    {0x1163E,0x1163E}, {0x116AC,0x116AC}, {0x116AE,0x116AF}, {0x116B6,0x116B6},
    {0x1171E,0x1171E}, {0x11720,0x11721}, {0x11726,0x11726}, {0x1182C,0x1182E},
    {0x11838,0x11838}, {0x11930,0x11935}, {0x11937,0x11938}, {0x1193D,0x1193D},
    {0x11940,0x11940}, {0x11942,0x11942}, {0x119D1,0x119D3}, {0x119DC,0x119DF},
    {0x119E4,0x119E4}, {0x11A39,0x11A39}, {0x11A57,0x11A58}, {0x11A97,0x11A97},
    {0x11B61,0x11B61}, {0x11B65,0x11B65}, {0x11B67,0x11B67}, {0x11C2F,0x11C2F},
    {0x11C3E,0x11C3E}, {0x11CA9,0x11CA9}, {0x11CB1,0x11CB1}, {0x11CB4,0x11CB4},
    {0x11D8A,0x11D8E}, {0x11D93,0x11D94}, {0x11D96,0x11D96}, {0x11EF5,0x11EF6},
    {0x11F03,0x11F03}, {0x11F34,0x11F35}, {0x11F3E,0x11F3F}, {0x11F41,0x11F41},
    {0x1612A,0x1612C}, {0x16F51,0x16F87}, {0x16FF0,0x16FF1}, {0x1D165,0x1D166},
    {0x1D16D,0x1D172}, {0x1D250,0x1D252}, {0x1D25F,0x1D25F}, {0x1D280,0x1D281},
};

/* Viramas: the next base joins the current cluster, capped at two cells. */
static const uint32_t VIRAMAS[][2] = {
    {0x94D,0x94D}, {0x9CD,0x9CD}, {0xA4D,0xA4D}, {0xACD,0xACD},
    {0xB4D,0xB4D}, {0xBCD,0xBCD}, {0xC4D,0xC4D}, {0xCCD,0xCCD},
    {0xD4D,0xD4D}, {0xDCA,0xDCA}, {0x1039,0x1039}, {0x17D2,0x17D2},
    {0x1A60,0x1A60}, {0x1B44,0x1B44}, {0x1BAB,0x1BAB}, {0xA806,0xA806},
    {0xA8C4,0xA8C4}, {0xA9C0,0xA9C0}, {0xAAF6,0xAAF6}, {0x10A3F,0x10A3F},
    {0x11046,0x11046}, {0x110B9,0x110B9}, {0x11133,0x11133}, {0x111C0,0x111C0},
    {0x11235,0x11235}, {0x1134D,0x1134D}, {0x113D0,0x113D0}, {0x11442,0x11442},
    {0x114C2,0x114C2}, {0x115BF,0x115BF}, {0x1163F,0x1163F}, {0x116B6,0x116B6},
    {0x11839,0x11839}, {0x1193E,0x1193E}, {0x119E0,0x119E0}, {0x11A47,0x11A47},
    {0x11A99,0x11A99}, {0x11C3F,0x11C3F}, {0x11D45,0x11D45}, {0x11D97,0x11D97},
    {0x11F42,0x11F42},
};

/* Emoji presentation bases that take Fitzpatrick skin-tone modifiers. */
static const uint32_t EMOJI_BASES[][2] = {
    {0xA9,0xA9}, {0xAE,0xAE}, {0x203C,0x203C}, {0x2049,0x2049},
    {0x2122,0x2122}, {0x2139,0x2139}, {0x2194,0x2199}, {0x21A9,0x21AA},
    {0x231A,0x231B}, {0x2328,0x2328}, {0x23CF,0x23CF}, {0x23E9,0x23F3},
    {0x23F8,0x23FA}, {0x24C2,0x24C2}, {0x25AA,0x25AB}, {0x25B6,0x25B6},
    {0x25C0,0x25C0}, {0x25FB,0x25FE}, {0x2600,0x2604}, {0x260E,0x260E},
    {0x2611,0x2611}, {0x2614,0x2615}, {0x2618,0x2618}, {0x261D,0x261D},
    {0x2620,0x2620}, {0x2622,0x2623}, {0x2626,0x2626}, {0x262A,0x262A},
    {0x262E,0x262F}, {0x2638,0x263A}, {0x2640,0x2640}, {0x2642,0x2642},
    {0x2648,0x2653}, {0x265F,0x2660}, {0x2663,0x2663}, {0x2665,0x2666},
    {0x2668,0x2668}, {0x267B,0x267B}, {0x267E,0x267F}, {0x2692,0x2697},
    {0x2699,0x2699}, {0x269B,0x269C}, {0x26A0,0x26A1}, {0x26A7,0x26A7},
    {0x26AA,0x26AB}, {0x26B0,0x26B1}, {0x26BD,0x26BE}, {0x26C4,0x26C5},
    {0x26C8,0x26C8}, {0x26CE,0x26CF}, {0x26D1,0x26D1}, {0x26D3,0x26D4},
    {0x26E9,0x26EA}, {0x26F0,0x26F5}, {0x26F7,0x26FA}, {0x26FD,0x26FD},
    {0x2702,0x2702}, {0x2705,0x2705}, {0x2708,0x270D}, {0x270F,0x270F},
    {0x2712,0x2712}, {0x2714,0x2714}, {0x2716,0x2716}, {0x271D,0x271D},
    {0x2721,0x2721}, {0x2728,0x2728}, {0x2733,0x2734}, {0x2744,0x2744},
    {0x2747,0x2747}, {0x274C,0x274C}, {0x274E,0x274E}, {0x2753,0x2755},
    {0x2757,0x2757}, {0x2763,0x2764}, {0x2795,0x2797}, {0x27A1,0x27A1},
    {0x27B0,0x27B0}, {0x27BF,0x27BF}, {0x2934,0x2935}, {0x2B05,0x2B07},
    {0x2B1B,0x2B1C}, {0x2B50,0x2B50}, {0x2B55,0x2B55}, {0x3030,0x3030},
    {0x303D,0x303D}, {0x3297,0x3297}, {0x3299,0x3299}, {0x1F004,0x1F004},
    {0x1F02C,0x1F02F}, {0x1F094,0x1F09F}, {0x1F0AF,0x1F0B0}, {0x1F0C0,0x1F0C0},
    {0x1F0CF,0x1F0D0}, {0x1F0F6,0x1F0FF}, {0x1F170,0x1F171}, {0x1F17E,0x1F17F},
    {0x1F18E,0x1F18E}, {0x1F191,0x1F19A}, {0x1F1AF,0x1F1FF}, {0x1F201,0x1F20F},
    {0x1F21A,0x1F21A}, {0x1F22F,0x1F22F}, {0x1F232,0x1F23A}, {0x1F23C,0x1F23F},
    {0x1F249,0x1F25F}, {0x1F266,0x1F321}, {0x1F324,0x1F393}, {0x1F396,0x1F397},
    {0x1F399,0x1F39B}, {0x1F39E,0x1F3F0}, {0x1F3F3,0x1F3F5}, {0x1F3F7,0x1F3FA},
    {0x1F400,0x1F4FD}, {0x1F4FF,0x1F53D}, {0x1F549,0x1F54E}, {0x1F550,0x1F567},
    {0x1F56F,0x1F570}, {0x1F573,0x1F57A}, {0x1F587,0x1F587}, {0x1F58A,0x1F58D},
    {0x1F590,0x1F590}, {0x1F595,0x1F596}, {0x1F5A4,0x1F5A5}, {0x1F5A8,0x1F5A8},
    {0x1F5B1,0x1F5B2}, {0x1F5BC,0x1F5BC}, {0x1F5C2,0x1F5C4}, {0x1F5D1,0x1F5D3},
    {0x1F5DC,0x1F5DE}, {0x1F5E1,0x1F5E1}, {0x1F5E3,0x1F5E3}, {0x1F5E8,0x1F5E8},
    {0x1F5EF,0x1F5EF}, {0x1F5F3,0x1F5F3}, {0x1F5FA,0x1F64F}, {0x1F680,0x1F6C5},
    {0x1F6CB,0x1F6D2}, {0x1F6D5,0x1F6E5}, {0x1F6E9,0x1F6E9}, {0x1F6EB,0x1F6F0},
    {0x1F6F3,0x1F6FF}, {0x1F7DC,0x1F7F0}, {0x1F80C,0x1F80F}, {0x1F848,0x1F84F},
    {0x1F85A,0x1F85F}, {0x1F888,0x1F88F}, {0x1F8AE,0x1F8AF}, {0x1F8BC,0x1F8BF},
    {0x1F8C2,0x1F8CF}, {0x1F8D9,0x1F8FF}, {0x1F90C,0x1F93A}, {0x1F93C,0x1F945},
    {0x1F947,0x1F9FF}, {0x1FA58,0x1FA5F}, {0x1FA6E,0x1FAFF}, {0x1FC00,0x1FFFD},
};

#define COUNT_OF(a) (sizeof(a) / sizeof((a)[0]))

static bool in_ranges(uint32_t cp, const uint32_t (*tab)[2], size_t n)
{
    size_t lo = 0, hi = n;
    while (lo < hi) {
        size_t mid = lo + (hi - lo) / 2;
        if (cp < tab[mid][0])
            hi = mid;
        else if (cp > tab[mid][1])
            lo = mid + 1;
        else
            return true;
    }
    return false;
}

/* Bytes consumed by the next code point; an invalid byte counts as itself (one
 * byte, one cell) so a malformed row can never loop forever. */
static int utf8_next(const char *s, uint32_t *cp)
{
    const unsigned char *u = (const unsigned char *)s;
    unsigned c = u[0];
    if (c < 0x80) {
        *cp = c;
        return 1;
    }
    int n;
    uint32_t v;
    if ((c & 0xE0) == 0xC0) {
        n = 2; v = c & 0x1Fu;
    } else if ((c & 0xF0) == 0xE0) {
        n = 3; v = c & 0x0Fu;
    } else if ((c & 0xF8) == 0xF0) {
        n = 4; v = c & 0x07u;
    } else {
        *cp = c;
        return 1;
    }
    for (int k = 1; k < n; k++) {
        if ((u[k] & 0xC0) != 0x80) {
            *cp = c;
            return 1;
        }
        v = (v << 6) | (u[k] & 0x3Fu);
    }
    if ((n == 2 && v < 0x80) || (n == 3 && v < 0x800) || (n == 4 && v < 0x10000)
        || v > 0x10FFFF || (v >= 0xD800 && v <= 0xDFFF)) {
        *cp = c;
        return 1;
    }
    *cp = v;
    return n;
}

/* wcwidth() of one code point: -1 non-printable, 0 zero-width, 2 wide. */
static int cp_width(uint32_t cp)
{
    if (in_ranges(cp, UNPRINTABLE, COUNT_OF(UNPRINTABLE)))
        return -1;
    if (in_ranges(cp, ZERO_WIDTH, COUNT_OF(ZERO_WIDTH)))
        return 0;
    if (in_ranges(cp, WIDE_WIDTH, COUNT_OF(WIDE_WIDTH)))
        return 2;
    return 1;
}

/* Port of _disp_width: wcswidth clamped to >= 0, i.e. the grapheme-cluster
 * measurement the reference's wcwidth 0.9.2 performs. A non-printable code
 * point anywhere answers -1 and clamps to 0 cells. */
static int str_width(const char *s)
{
    if (!s || !*s)
        return 0;

    size_t nbytes = strlen(s);
    uint32_t *cp = malloc((nbytes + 1) * sizeof *cp); /* one entry per code point at most */
    if (!cp)
        return 0;
    size_t n = 0;
    for (const char *p = s; *p; ) {
        int adv = utf8_next(p, &cp[n]);
        n++;
        p += adv;
    }

    long total = 0;
    int cluster_w = 0;
    int last_w = 0;
    uint32_t last_ucs = 0xFFFFFFFFu;
    ptrdiff_t last_idx = -2;
    bool prev_virama = false;
    size_t idx = 0;

    while (idx < n) {
        uint32_t ucs = cp[idx];

        if (ucs == 0x200D) { /* ZWJ: joins the following base, consumes both */
            if (prev_virama) {
                idx += 1;
            } else if (idx + 1 < n) {
                last_w = 0;
                prev_virama = false;
                idx += 2;
            } else {
                prev_virama = false;
                idx += 1;
            }
            continue;
        }
        if (ucs == 0xFE0F && last_idx >= 0) { /* VS16: emoji presentation */
            if (in_ranges(last_ucs, VS16_WIDENS, COUNT_OF(VS16_WIDENS)))
                cluster_w = 2;
            last_idx = -2;
            idx += 1;
            continue;
        }
        if (ucs == 0xFE0E && last_idx >= 0) { /* VS15: text presentation */
            if (in_ranges(last_ucs, VS15_NARROWS, COUNT_OF(VS15_NARROWS)) && last_w == 2)
                total -= 1;
            last_idx = -2;
            idx += 1;
            continue;
        }
        if (ucs > 0xFFFF) {
            if (ucs >= 0x1F1E6 && ucs <= 0x1F1FF) { /* regional indicator pairs */
                size_t ri_before = 0;
                for (ptrdiff_t j = (ptrdiff_t)idx - 1;
                     j >= 0 && cp[j] >= 0x1F1E6 && cp[j] <= 0x1F1FF; j--)
                    ri_before++;
                if (ri_before % 2 == 1) {
                    last_ucs = ucs;
                    idx += 1;
                    continue;
                }
            } else if (ucs >= 0x1F3FB && ucs <= 0x1F3FF
                       && in_ranges(last_ucs, EMOJI_BASES, COUNT_OF(EMOJI_BASES))) {
                idx += 1; /* Fitzpatrick skin-tone modifier */
                continue;
            }
        }

        int w = cp_width(ucs);
        if (w < 0) {
            free(cp);
            return 0;
        }
        if (w > 0) {
            if (prev_virama)
                cluster_w = 2;
            else if (cluster_w) {
                total += cluster_w;
                cluster_w = w;
            } else {
                cluster_w = w;
            }
            last_idx = (ptrdiff_t)idx;
            last_ucs = ucs;
            last_w = w;
            prev_virama = false;
        } else if (in_ranges(ucs, VIRAMAS, COUNT_OF(VIRAMAS))) {
            prev_virama = true;
        } else if (last_idx >= 0 && in_ranges(ucs, SPACING_MARKS, COUNT_OF(SPACING_MARKS))) {
            cluster_w = 2;
            last_idx = -2;
            prev_virama = false;
        } else {
            prev_virama = false;
        }
        idx++;
    }
    if (cluster_w)
        total += cluster_w;

    free(cp);
    return total > 0 ? (int)total : 0;
}

/* ------------------------------------------------------------------ */
/*  Small helpers: whitespace, growable strings, cell/line vectors     */
/* ------------------------------------------------------------------ */

static bool is_ws(char c)
{
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static bool is_ascii_alpha(char c)
{
    return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

static char ascii_lower(char c)
{
    return (c >= 'A' && c <= 'Z') ? (char)(c + 32) : c;
}

/* True when s[from,to) is empty or all ASCII whitespace (Python .strip() == ""). */
static bool span_is_blank(const char *s, size_t from, size_t to)
{
    for (size_t i = from; i < to; i++)
        if (!is_ws(s[i]))
            return false;
    return true;
}

static bool str_is_blank(const char *s)
{
    return !s || span_is_blank(s, 0, strlen(s));
}

/* s[from,to) stripped at both ends (Python .strip() on a cell). */
static char *dup_span(const char *s, size_t from, size_t to)
{
    while (from < to && is_ws(s[from]))
        from++;
    while (to > from && is_ws(s[to - 1]))
        to--;
    char *out = malloc(to - from + 1);
    if (!out)
        return NULL;
    memcpy(out, s + from, to - from);
    out[to - from] = '\0';
    return out;
}

typedef struct {
    char *s;
    size_t n, cap;
} sbuf;

static bool sb_reserve(sbuf *b, size_t extra)
{
    if (b->n + extra + 1 <= b->cap)
        return true;
    size_t cap = b->cap ? b->cap : 64;
    while (cap < b->n + extra + 1)
        cap *= 2;
    char *g = realloc(b->s, cap);
    if (!g)
        return false;
    b->s = g;
    b->cap = cap;
    return true;
}

static bool sb_addn(sbuf *b, const char *s, size_t n)
{
    if (!sb_reserve(b, n))
        return false;
    memcpy(b->s + b->n, s, n);
    b->n += n;
    b->s[b->n] = '\0';
    return true;
}

static bool sb_add(sbuf *b, const char *s)
{
    return sb_addn(b, s, strlen(s));
}

static bool sb_fill(sbuf *b, char c, size_t n)
{
    if (!sb_reserve(b, n))
        return false;
    memset(b->s + b->n, c, n);
    b->n += n;
    b->s[b->n] = '\0';
    return true;
}

/* Hands the buffer over as a NUL-terminated string; never NULL. */
static char *sb_take(sbuf *b)
{
    char *s = b->s;
    if (!s) {
        s = malloc(1);
        if (s)
            s[0] = '\0';
    }
    b->s = NULL;
    b->n = b->cap = 0;
    return s;
}

static void sb_free(sbuf *b)
{
    free(b->s);
    b->s = NULL;
    b->n = b->cap = 0;
}

typedef struct {
    char **v;
    size_t n, cap;
} strlist;

/* Appends `s`; the caller keeps ownership when this returns false. */
static bool sl_push(strlist *l, char *s)
{
    if (l->n == l->cap) {
        size_t cap = l->cap ? l->cap * 2 : 8;
        char **g = realloc(l->v, cap * sizeof *g);
        if (!g)
            return false;
        l->v = g;
        l->cap = cap;
    }
    l->v[l->n++] = s;
    return true;
}

static void sl_free(strlist *l)
{
    for (size_t i = 0; i < l->n; i++)
        free(l->v[i]);
    free(l->v);
    l->v = NULL;
    l->n = l->cap = 0;
}

typedef struct {
    char **cell;
    size_t n;
} row_t;

static void row_free(row_t *r)
{
    for (size_t i = 0; i < r->n; i++)
        free(r->cell[i]);
    free(r->cell);
    r->cell = NULL;
    r->n = 0;
}

/* ------------------------------------------------------------------ */
/*  Row splitting (split_table_row)                                    */
/* ------------------------------------------------------------------ */

static bool is_space_at(const char *row, size_t len, ptrdiff_t pos)
{
    return pos < 0 || (size_t)pos >= len || is_ws(row[pos]);
}

/* Python: _CONTRACTION_TAIL_RE.match(row, end) -- [stdm]|ll|re|ve not followed
 * by an ASCII letter. */
static bool contraction_tail(const char *row, size_t len, size_t pos)
{
    if (pos >= len)
        return false;
    char c = ascii_lower(row[pos]);
    if ((c == 's' || c == 't' || c == 'd' || c == 'm')
        && (pos + 1 >= len || !is_ascii_alpha(row[pos + 1])))
        return true;
    if (pos + 1 < len) {
        char c2 = ascii_lower(row[pos + 1]);
        if ((c == 'l' && c2 == 'l') || (c == 'r' && c2 == 'e') || (c == 'v' && c2 == 'e')) {
            if (pos + 2 >= len || !is_ascii_alpha(row[pos + 2]))
                return true;
        }
    }
    return false;
}

/* Python: _is_apostrophe -- one backtick typed for an apostrophe in don`t. */
static bool is_apostrophe(const char *row, size_t len, size_t start, size_t end)
{
    return end - start == 1 && start > 0
        && (unsigned char)row[start - 1] < 0x80 && is_ascii_alpha(row[start - 1])
        && contraction_tail(row, len, end);
}

/* Python: _fills_cell -- the run is a whole cell: whitespace then a pipe or the
 * row edge on both sides. */
static bool fills_cell(const char *row, size_t len, size_t start, size_t end)
{
    size_t left = start;
    while (left > 0 && is_ws(row[left - 1]))
        left--;
    size_t right = end;
    while (right < len && is_ws(row[right]))
        right++;
    return (left == 0 || (row[left - 1] == '|' && left < start))
        && (right == len || (row[right] == '|' && right > end));
}

/* Python: _not_a_code_span -- the pair crosses a spaced pipe without being code
 * (apostrophe, opener ending a word, closer starting a word, or two runs alone
 * in their cells). */
static bool not_a_code_span(const char *row, size_t len, size_t opener, size_t opener_end,
                            size_t closing_end)
{
    ptrdiff_t closer = (ptrdiff_t)closing_end - (ptrdiff_t)(opener_end - opener);
    return is_apostrophe(row, len, opener, opener_end)
        || (is_space_at(row, len, (ptrdiff_t)opener_end)
            && !is_space_at(row, len, (ptrdiff_t)opener - 1)
            && (opener == 0 || row[opener - 1] != '|'))
        || (is_space_at(row, len, closer - 1) && !is_space_at(row, len, (ptrdiff_t)closing_end))
        || (fills_cell(row, len, opener, opener_end)
            && fills_cell(row, len, (size_t)closer, closing_end));
}

/* Port of split_table_row: split on unescaped pipes outside matched inline-code
 * spans. Answers at least one cell unless it runs out of memory (cell == NULL). */
static row_t split_row(const char *row)
{
    row_t r = { NULL, 0 };
    if (!row)
        row = "";
    size_t len = strlen(row);

    int *next_run = NULL;
    int *matching = NULL;
    size_t *edges = NULL;
    size_t *seps = NULL;
    strlist cells = { NULL, 0, 0 };

    /* Pre-index backtick runs by delimiter width, right to left: an unmatched
     * backtick must never rescan the rest of a long, model-generated row. */
    if (len) {
        next_run = malloc((len + 2) * sizeof *next_run);
        matching = malloc(len * sizeof *matching);
        if (!next_run || !matching)
            goto fail;
        for (size_t i = 0; i <= len + 1; i++)
            next_run[i] = -1;
        for (size_t i = 0; i < len; i++)
            matching[i] = -1;

        ptrdiff_t scan = (ptrdiff_t)len - 1;
        while (scan >= 0) {
            if (row[scan] != '`') {
                scan--;
                continue;
            }
            size_t end = (size_t)scan + 1;
            while (scan >= 0 && row[scan] == '`')
                scan--;
            size_t start = (size_t)scan + 1;
            size_t width = end - start;
            if (width > 1 && next_run[width - 1] >= 0)
                matching[start + 1] = next_run[width - 1];
            if (next_run[width] >= 0)
                matching[start] = next_run[width];
            next_run[width] = (int)end;
        }
    }

    /* cell_edges: pipe offsets of every non-overlapping " | " occurrence. */
    size_t n_edges = 0, edge_cap = 0;
    for (size_t i = 0; i + 2 <= len; ) {
        if (row[i] == ' ' && row[i + 1] == '|' && row[i + 2] == ' ') {
            if (n_edges == edge_cap) {
                size_t cap = edge_cap ? edge_cap * 2 : 8;
                size_t *g = realloc(edges, cap * sizeof *g);
                if (!g)
                    goto fail;
                edges = g;
                edge_cap = cap;
            }
            edges[n_edges++] = i + 1;
            i += 3;
        } else {
            i++;
        }
    }

    size_t n_seps = 0, sep_cap = 0;
    size_t i = 0;
    while (i < len) {
        if (row[i] == '\\') {
            size_t slash_start = i;
            while (i < len && row[i] == '\\')
                i++;
            if ((i - slash_start) % 2 && i < len)
                i++; /* the next byte is escaped, pipe or backtick included */
            continue;
        }
        if (row[i] == '`') {
            size_t end = i + 1;
            while (end < len && row[end] == '`')
                end++;
            if (matching && matching[i] >= 0) {
                size_t closing = (size_t)matching[i];
                size_t lo = 0, hi = n_edges;
                while (lo < hi) { /* bisect_left(edges, end) */
                    size_t mid = lo + (hi - lo) / 2;
                    if (edges[mid] < end)
                        lo = mid + 1;
                    else
                        hi = mid;
                }
                ptrdiff_t closer = (ptrdiff_t)closing - (ptrdiff_t)(end - i);
                bool within_cell = lo == n_edges || edges[lo] >= (size_t)closer;
                if (within_cell || !not_a_code_span(row, len, i, end, closing)) {
                    i = closing;
                    continue;
                }
            }
            i = end; /* unmatched or cross-cell backticks are literal */
            continue;
        }
        if (row[i] == '|') {
            if (n_seps == sep_cap) {
                size_t cap = sep_cap ? sep_cap * 2 : 8;
                size_t *g = realloc(seps, cap * sizeof *g);
                if (!g)
                    goto fail;
                seps = g;
                sep_cap = cap;
            }
            seps[n_seps++] = i;
        }
        i++;
    }

    free(next_run);
    free(matching);
    free(edges);
    next_run = matching = NULL;
    edges = NULL;

    {
        size_t start = 0, end = len;
        if (n_seps && span_is_blank(row, 0, seps[0]))
            start = seps[0] + 1;
        if (n_seps && span_is_blank(row, seps[n_seps - 1] + 1, len))
            end = seps[n_seps - 1];
        if (start > end) {
            char *empty = dup_span(row, 0, 0);
            if (!empty || !sl_push(&cells, empty)) {
                free(empty);
                goto fail;
            }
        } else {
            size_t cell_start = start;
            for (size_t k = 0; k < n_seps; k++) {
                size_t sp = seps[k];
                if (sp >= start && sp < end) {
                    char *cell = dup_span(row, cell_start, sp);
                    if (!cell || !sl_push(&cells, cell)) {
                        free(cell);
                        goto fail;
                    }
                    cell_start = sp + 1;
                }
            }
            char *cell = dup_span(row, cell_start, end);
            if (!cell || !sl_push(&cells, cell)) {
                free(cell);
                goto fail;
            }
        }
    }

    free(seps);
    r.cell = cells.v;
    r.n = cells.n;
    return r;

fail:
    free(next_run);
    free(matching);
    free(edges);
    free(seps);
    sl_free(&cells);
    return r;
}

/* Port of is_table_divider: more than one cell, each `:?-{3,}:?` when stripped. */
static bool row_is_divider(const char *row)
{
    if (!row)
        return false;
    row_t r = split_row(row);
    bool ok = r.n > 1;
    for (size_t i = 0; ok && i < r.n; i++) {
        const char *c = r.cell[i];
        size_t n = strlen(c), k = 0, dashes = 0;
        if (k < n && c[k] == ':')
            k++;
        while (k < n && c[k] == '-') {
            dashes++;
            k++;
        }
        if (k < n && c[k] == ':')
            k++;
        if (dashes < MIN_COL_WIDTH || k != n)
            ok = false;
    }
    row_free(&r);
    return ok;
}

/* ------------------------------------------------------------------ */
/*  Wrapping (_hard_break, _wrap_to_width)                             */
/* ------------------------------------------------------------------ */

/* Port of _hard_break: split one over-wide word into display-width-`width`
 * chunks. Zero-width and non-printable code points count as one cell here,
 * exactly as `_disp_width(ch) or 1` does in the reference. */
static strlist hard_break(const char *word, int width)
{
    strlist out = { NULL, 0, 0 };
    sbuf buf = { NULL, 0, 0 };
    int bw = 0;
    for (const char *p = word; *p; ) {
        uint32_t cp;
        int adv = utf8_next(p, &cp);
        int cw = cp_width(cp);
        if (cw <= 0)
            cw = 1;
        if (bw + cw > width && buf.n > 0) {
            char *piece = sb_take(&buf);
            if (!piece || !sl_push(&out, piece)) {
                free(piece);
                sl_free(&out);
                sb_free(&buf);
                return out;
            }
            bw = 0;
            continue; /* re-test this code point against the empty buffer */
        }
        if (!sb_addn(&buf, p, (size_t)adv)) {
            sl_free(&out);
            sb_free(&buf);
            return out;
        }
        bw += cw;
        p += adv;
    }
    if (buf.n > 0) {
        char *piece = sb_take(&buf);
        if (!piece || !sl_push(&out, piece)) {
            free(piece);
            sl_free(&out);
        }
    }
    sb_free(&buf);
    return out;
}

/* Port of _wrap_to_width: greedy word wrap to `width` cells, over-wide words
 * hard-broken, empty input answered with one empty line. */
static strlist wrap_to_width(const char *text, int width)
{
    strlist out = { NULL, 0, 0 };
    sbuf current = { NULL, 0, 0 };
    int current_w = 0;

    if (width <= 0 || !text || !*text) {
        char *same = strdup(text ? text : "");
        if (!same || !sl_push(&out, same))
            free(same);
        return out;
    }

    size_t i = 0, n = strlen(text);
    while (i < n) {
        while (i < n && is_ws(text[i]))
            i++;
        if (i >= n)
            break;
        size_t start = i;
        while (i < n && !is_ws(text[i]))
            i++;
        char *word = dup_span(text, start, i);
        if (!word)
            goto fail;
        int ww = str_width(word);

        bool fits = current.n == 0 ? ww <= width : current_w + 1 + ww <= width;
        if (fits) {
            bool had = current.n > 0;
            bool ok = (!had || sb_add(&current, " ")) && sb_add(&current, word);
            free(word);
            if (!ok)
                goto fail;
            current_w = (had ? current_w + 1 : 0) + ww;
            continue;
        }

        /* The word does not fit: close the current line first. */
        if (current.n) {
            char *line = sb_take(&current);
            if (!line || !sl_push(&out, line)) {
                free(line);
                free(word);
                goto fail;
            }
            current_w = 0;
        }
        if (ww <= width) {
            if (!sb_add(&current, word)) {
                free(word);
                goto fail;
            }
            current_w = ww;
            free(word);
            continue;
        }

        /* Over-wide word: hard-break it; all but the last piece are lines. */
        strlist pieces = hard_break(word, width);
        free(word);
        if (!pieces.n) {
            sl_free(&pieces);
            goto fail;
        }
        for (size_t k = 0; k + 1 < pieces.n; k++) {
            if (!sl_push(&out, pieces.v[k])) {
                for (size_t m = k; m < pieces.n; m++)
                    free(pieces.v[m]);
                free(pieces.v);
                goto fail;
            }
            pieces.v[k] = NULL; /* ownership moved into out */
        }
        {
            char *last = pieces.v[pieces.n - 1];
            free(pieces.v);
            bool ok = sb_add(&current, last);
            free(last);
            if (!ok)
                goto fail;
            current_w = str_width(current.s);
        }
    }
    if (current.n) {
        char *line = sb_take(&current);
        if (!line || !sl_push(&out, line))
            free(line);
    }
    if (!out.n) {
        char *empty = malloc(1);
        if (empty) {
            empty[0] = '\0';
            if (!sl_push(&out, empty))
                free(empty);
        }
    }
    sb_free(&current);
    return out;

fail:
    sb_free(&current);
    sl_free(&out);
    return out;
}

/* ------------------------------------------------------------------ */
/*  Rendering (_render_block, _render_vertical)                        */
/* ------------------------------------------------------------------ */

static char *pad_cell(const char *cell, int width)
{
    if (!cell)
        cell = "";
    sbuf b = { NULL, 0, 0 };
    if (!sb_add(&b, cell))
        return NULL;
    int pad = width - str_width(cell);
    if (pad > 0 && !sb_fill(&b, ' ', (size_t)pad)) {
        sb_free(&b);
        return NULL;
    }
    return sb_take(&b);
}

static char *render_horizontal_row(char **const *grid, size_t ncols, const int *widths, size_t r)
{
    sbuf b = { NULL, 0, 0 };
    bool ok = sb_add(&b, "| ");
    for (size_t c = 0; ok && c < ncols; c++) {
        if (c)
            ok = sb_add(&b, " | ");
        char *padded = ok ? pad_cell(grid[r][c], widths[c]) : NULL;
        if (!padded) {
            ok = false;
            break;
        }
        ok = sb_add(&b, padded);
        free(padded);
    }
    if (ok)
        ok = sb_add(&b, " |");
    if (!ok) {
        sb_free(&b);
        return NULL;
    }
    return sb_take(&b);
}

/* Port of _render_vertical: a too-wide table becomes `Header: value` blocks,
 * continuation lines indented two spaces, body rows separated by a `─` rule. */
static strlist render_vertical(char **const *grid, size_t nrows, size_t ncols, int available_width)
{
    strlist out = { NULL, 0, 0 };
    char **labels = NULL;
    sbuf sep = { NULL, 0, 0 };

    if (!nrows)
        return out;

    labels = calloc(ncols ? ncols : 1, sizeof *labels);
    if (!labels)
        return out;
    for (size_t c = 0; c < ncols; c++) {
        const char *h = grid[0][c];
        if (h && *h) {
            labels[c] = strdup(h);
        } else {
            labels[c] = malloc(32);
            if (labels[c])
                snprintf(labels[c], 32, "Column %zu", c + 1);
        }
        if (!labels[c])
            goto fail;
    }

    int sep_width = available_width ? available_width - 2 : 30;
    if (sep_width > 40)
        sep_width = 40;
    if (sep_width < 20)
        sep_width = 20;
    for (int k = 0; k < sep_width; k++) {
        if (!sb_add(&sep, "\xe2\x94\x80")) /* U+2500 BOX DRAWINGS LIGHT HORIZONTAL */
            goto fail;
    }

    int cont_budget = available_width - 2 > 10 ? available_width - 2 : 10;

    for (size_t r = 1; r < nrows; r++) {
        if (r > 1) {
            char *sep_copy = strdup(sep.s ? sep.s : "");
            if (!sep_copy || !sl_push(&out, sep_copy)) {
                free(sep_copy);
                goto fail;
            }
        }
        for (size_t c = 0; c < ncols; c++) {
            const char *label = labels[c];
            const char *value = grid[r][c] ? grid[r][c] : "";
            sbuf line = { NULL, 0, 0 };
            strlist wrapped = { NULL, 0, 0 };
            bool ok = true;

            if (!*value) {
                ok = sb_add(&line, label) && sb_add(&line, ":");
            } else {
                int budget = available_width - str_width(label) - 2;
                if (budget < 10)
                    budget = 10;
                wrapped = wrap_to_width(value, budget);
                ok = wrapped.n > 0
                    && sb_add(&line, label) && sb_add(&line, ": ")
                    && sb_add(&line, wrapped.v[0]);
            }
            if (ok) {
                char *rendered = sb_take(&line);
                if (!rendered || !sl_push(&out, rendered)) {
                    free(rendered);
                    ok = false;
                }
            }
            sb_free(&line);
            if (ok && wrapped.n > 1) {
                /* Re-flow the continuation text at the wider budget. */
                sbuf joined = { NULL, 0, 0 };
                for (size_t k = 1; ok && k < wrapped.n; k++) {
                    if (k > 1)
                        ok = sb_add(&joined, " ");
                    if (ok)
                        ok = sb_add(&joined, wrapped.v[k]);
                }
                if (ok) {
                    strlist cont = wrap_to_width(joined.s ? joined.s : "", cont_budget);
                    for (size_t k = 0; ok && k < cont.n; k++) {
                        if (str_is_blank(cont.v[k]))
                            continue;
                        sbuf ind = { NULL, 0, 0 };
                        ok = sb_add(&ind, "  ") && sb_add(&ind, cont.v[k]);
                        char *il = ok ? sb_take(&ind) : NULL;
                        if (il && !sl_push(&out, il)) {
                            free(il);
                            ok = false;
                        }
                        sb_free(&ind);
                    }
                    sl_free(&cont);
                }
                sb_free(&joined);
            }
            sl_free(&wrapped);
            if (!ok)
                goto fail;
        }
    }

    sb_free(&sep);
    for (size_t c = 0; c < ncols; c++)
        free(labels[c]);
    free(labels);
    return out;

fail:
    sb_free(&sep);
    for (size_t c = 0; c < ncols; c++)
        free(labels[c]);
    free(labels);
    sl_free(&out);
    return out;
}

/* Port of _render_block: uniform column widths, header + divider + body, and
 * the vertical fallback when the horizontal table would not fit. */
static strlist render_block(row_t *rows, size_t nrows, int available_width)
{
    strlist out = { NULL, 0, 0 };
    char ***grid = NULL;
    int *widths = NULL;

    if (!nrows)
        return out;

    size_t ncols = 0;
    for (size_t r = 0; r < nrows; r++)
        if (rows[r].n > ncols)
            ncols = rows[r].n;
    if (!ncols) {
        char *empty = strdup("");
        if (!empty || !sl_push(&out, empty))
            free(empty);
        return out;
    }

    grid = calloc(nrows, sizeof *grid);
    widths = calloc(ncols, sizeof *widths);
    if (!grid || !widths)
        goto fail;
    for (size_t r = 0; r < nrows; r++) {
        grid[r] = calloc(ncols, sizeof **grid);
        if (!grid[r])
            goto fail;
        for (size_t c = 0; c < ncols; c++)
            grid[r][c] = (c < rows[r].n && rows[r].cell[c]) ? rows[r].cell[c] : "";
    }

    for (size_t c = 0; c < ncols; c++) {
        int m = MIN_COL_WIDTH;
        for (size_t r = 0; r < nrows; r++) {
            int w = str_width(grid[r][c]);
            if (w > m)
                m = w;
        }
        widths[c] = m;
    }

    long long horizontal = 1;
    for (size_t c = 0; c < ncols; c++)
        horizontal += (long long)widths[c] + 3;
    int limit = available_width > 20 ? available_width : 20;

    if (available_width >= 0 && horizontal > limit) {
        strlist v = render_vertical(grid, nrows, ncols, available_width);
        for (size_t r = 0; r < nrows; r++)
            free(grid[r]);
        free(grid);
        free(widths);
        return v;
    }

    {
        char *line = render_horizontal_row(grid, ncols, widths, 0);
        if (!line || !sl_push(&out, line)) {
            free(line);
            goto fail;
        }
    }
    {
        sbuf b = { NULL, 0, 0 };
        bool ok = sb_add(&b, "|");
        for (size_t c = 0; ok && c < ncols; c++) {
            if (c)
                ok = sb_add(&b, "|");
            if (ok)
                ok = sb_fill(&b, '-', (size_t)widths[c] + 2);
        }
        if (ok)
            ok = sb_add(&b, "|");
        char *line = ok ? sb_take(&b) : NULL;
        sb_free(&b);
        if (!line || !sl_push(&out, line)) {
            free(line);
            goto fail;
        }
    }
    for (size_t r = 1; r < nrows; r++) {
        char *line = render_horizontal_row(grid, ncols, widths, r);
        if (!line || !sl_push(&out, line)) {
            free(line);
            goto fail;
        }
    }

    for (size_t r = 0; r < nrows; r++)
        free(grid[r]);
    free(grid);
    free(widths);
    return out;

fail:
    if (grid) {
        for (size_t r = 0; r < nrows; r++)
            free(grid[r]);
    }
    free(grid);
    free(widths);
    sl_free(&out);
    return out;
}

/* ------------------------------------------------------------------ */
/*  Top level (realign_markdown_tables)                                */
/* ------------------------------------------------------------------ */

char *md_realign_markdown_tables(const char *text, int available_width)
{
    char **lines = NULL;
    strlist out = { NULL, 0, 0 };
    sbuf b = { NULL, 0, 0 };
    size_t n = 0, li = 0;
    char *result = NULL;

    if (!text)
        return strdup("");
    if (!strchr(text, '|'))
        return strdup(text);

    /* text.split("\n"): a trailing newline yields a final empty line, which
     * the join restores. */
    n = 1;
    for (const char *p = text; *p; p++)
        if (*p == '\n')
            n++;
    lines = calloc(n, sizeof *lines);
    if (!lines)
        return NULL;
    {
        const char *start = text;
        for (const char *p = text; ; p++) {
            if (*p == '\n' || *p == '\0') {
                size_t l = (size_t)(p - start);
                char *cpy = malloc(l + 1);
                if (!cpy)
                    goto fail;
                memcpy(cpy, start, l);
                cpy[l] = '\0';
                lines[li++] = cpy;
                start = p + 1;
                if (*p == '\0')
                    break;
            }
        }
    }
    n = li;

    for (size_t i = 0; i < n; ) {
        char *line = lines[i];
        if (strchr(line, '|') && i + 1 < n && row_is_divider(lines[i + 1])) {
            row_t header = split_row(line);
            row_t *body = NULL;
            size_t nb = 0, bcap = 0;
            bool table_ok = header.cell != NULL;
            size_t j = i + 2;

            while (table_ok && j < n && strchr(lines[j], '|') && !str_is_blank(lines[j])) {
                if (!row_is_divider(lines[j])) {
                    if (nb == bcap) {
                        size_t cap = bcap ? bcap * 2 : 4;
                        row_t *g = realloc(body, cap * sizeof *g);
                        if (!g) {
                            table_ok = false;
                            break;
                        }
                        body = g;
                        bcap = cap;
                    }
                    body[nb] = split_row(lines[j]);
                    if (!body[nb].cell) {
                        table_ok = false;
                        break;
                    }
                    nb++;
                }
                j++;
            }

            bool any_header = false;
            for (size_t c = 0; table_ok && c < header.n; c++)
                if (header.cell[c] && *header.cell[c])
                    any_header = true;

            if (table_ok && (any_header || nb > 0)) {
                row_t *block = calloc(nb + 1, sizeof *block);
                if (!block) {
                    table_ok = false;
                } else {
                    block[0] = header;
                    for (size_t k = 0; k < nb; k++)
                        block[k + 1] = body[k];
                    strlist rendered = render_block(block, nb + 1, available_width);
                    free(block);
                    size_t k = 0;
                    for (; k < rendered.n; k++)
                        if (!sl_push(&out, rendered.v[k]))
                            break;
                    for (size_t m = k; m < rendered.n; m++)
                        free(rendered.v[m]);
                    free(rendered.v);
                    if (k < rendered.n)
                        table_ok = false;
                }
                for (size_t k = 0; k < nb; k++)
                    row_free(&body[k]);
                free(body);
                row_free(&header);
                if (!table_ok)
                    goto fail;
                i = j;
                continue;
            }

            for (size_t k = 0; k < nb; k++)
                row_free(&body[k]);
            free(body);
            row_free(&header);
        }
        {
            char *copy = strdup(line);
            if (!copy || !sl_push(&out, copy)) {
                free(copy);
                goto fail;
            }
        }
        i++;
    }

    for (size_t k = 0; k < out.n; k++) {
        if (k && !sb_add(&b, "\n"))
            goto fail;
        if (!sb_add(&b, out.v[k]))
            goto fail;
    }
    result = sb_take(&b);
    sb_free(&b);
    sl_free(&out);
    for (size_t k = 0; k < n; k++)
        free(lines[k]);
    free(lines);
    return result;

fail:
    sb_free(&b);
    sl_free(&out);
    for (size_t k = 0; k < n && k < li; k++)
        free(lines[k]);
    free(lines);
    return NULL;
}

/* ------------------------------------------------------------------ */
/*  Legacy public surface (slermes_markdown_tables.h)                   */
/*  Thin forwards onto the implementation above -- no second copy.     */
/* ------------------------------------------------------------------ */

int disp_width(const char *s)
{
    return str_width(s);
}

bool is_table_divider(const char *row)
{
    return row_is_divider(row);
}

bool looks_like_table_row(const char *row)
{
    if (!row)
        return false;
    const char *s = row;
    while (is_ws(*s))
        s++;
    if (!*s)
        return false;
    if (*s == '|')
        return true;
    size_t pipes = 0;
    for (const char *p = s; *p; p++)
        if (*p == '|')
            pipes++;
    return pipes >= 2;
}

char **split_table_row(const char *row, size_t *out_len)
{
    if (out_len)
        *out_len = 0;
    row_t r = split_row(row);
    if (!r.cell)
        return NULL;
    const size_t n = r.n;
    char **cells = calloc(n + 1, sizeof *cells);
    if (!cells) {
        row_free(&r);
        return NULL;
    }
    for (size_t i = 0; i < n; i++) {
        cells[i] = r.cell[i];
        r.cell[i] = NULL;
    }
    row_free(&r);
    if (out_len)
        *out_len = n;
    return cells;
}

char *realign_markdown_tables(const char *text, int available_width)
{
    return md_realign_markdown_tables(text, available_width);
}
