#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "render/juno.h"
#include "firmware/fw.h"
#include "firmware/fw_ram.h"
#include "firmware/data/fw_data.h"

enum { JUNO_RULE_STORAGE_START = 0x8000, LTS_PAIR_TABLE_BYTES = 26 * 2 };

static size_t rule_bytes(const fw_rule *rule)
{
    return strlen(rule->left) + strlen(rule->consumed) + strlen(rule->right) + strlen(rule->output) + 2;
}

/* A rule in the ROM's layout: the left context reversed, the consumed length and text, the right context, the output
   length and text. */
static size_t encode_rule(uint8_t *target, const fw_rule *rule)
{
    size_t at = 0;
    for (size_t n = strlen(rule->left); n-- > 0;)
        target[at++] = (uint8_t)rule->left[n];
    target[at++] = (uint8_t)strlen(rule->consumed);
    memcpy(target + at, rule->consumed, strlen(rule->consumed));
    at += strlen(rule->consumed);
    memcpy(target + at, rule->right, strlen(rule->right));
    at += strlen(rule->right);
    target[at++] = (uint8_t)strlen(rule->output);
    memcpy(target + at, rule->output, strlen(rule->output));
    return at + strlen(rule->output);
}

/* A copy of original with additions first, in the first free converted-ROM gap above the LOW overlay (so both banks
   can read it), and the list pointer at low/high moved to it. */
static bool prepend_rules(fw_image *image, uint16_t low, uint16_t high, const fw_rule_list *original,
                          const fw_rule *additions, size_t count)
{
    size_t size = 1;
    for (size_t i = 0; i < count; i++)
        size += rule_bytes(&additions[i]);
    for (size_t i = 0; i < original->count; i++)
        size += rule_bytes(&original->rules[i]);
    size_t start = 0, free_bytes = 0;
    for (size_t address = JUNO_RULE_STORAGE_START; address < sizeof image->rom; address++) {
        if (image->rom_ok[address >> 3] & (1u << (address & 7)))
            free_bytes = 0;
        else if (++free_bytes == size) {
            start = address + 1 - size;
            break;
        }
    }
    if (!start)
        return false;
    size_t at = start;
    for (size_t i = 0; i < count; i++)
        at += encode_rule(image->rom + at, &additions[i]);
    for (size_t i = 0; i < original->count; i++)
        at += encode_rule(image->rom + at, &original->rules[i]);
    image->rom[at++] = 0xff;
    for (size_t address = start; address < at; address++)
        image->rom_ok[address >> 3] |= (uint8_t)(1u << (address & 7));
    image->rom[low] = (uint8_t)start;
    image->rom[high] = (uint8_t)(start >> 8);
    return true;
}

/* The digit 1 with the vowel u for Q (WQN), and sample-, terminal- and says said the Juno's way. MI consumes the N of
   terminal before the IN rules run, and AY wins over A, so those fixes go in front of the MI and AY lists; each
   recovered list stays as the fallback for every other word. */
static bool juno_pronunciation(fw_image *image)
{
    const fw_rule_list *digits = tn_char_lists['1'];
    size_t at = image->rom[TN_CHAR_RULES_LO + '1'] | (image->rom[TN_CHAR_RULES_HI + '1'] << 8);
    unsigned replacements = 0;
    for (size_t i = 0; i < digits->count; i++) {
        const fw_rule *rule = &digits->rules[i];
        if (!strcmp(rule->output, " WQN ")) {
            size_t output = at + rule_bytes(rule) - strlen(rule->output);
            if (memcmp(image->rom + output, " WQN ", 5))
                return false;
            image->rom[output + 2] = 'u';
            replacements++;
        }
        at += rule_bytes(rule);
    }
    if (replacements != 2)
        return false;
    static const fw_rule sample[] = {
        {" S", "", "MPLE ", "h"}, {" S", "", "MPLES ", "h"}, {" S", "", "MPLED ", "h"}, {" S", "", "MPLER ", "h"},
        {" S", "", "MPLERS ", "h"}, {" S", "", "MPLING ", "h"}, {" S", "", "MPLINGS ", "h"},
    };
    static const fw_rule terminal[] = {
        {" TER", "N", "AL ", "MiN"}, {" TER", "N", "ALS ", "MiN"}, {" TER", "N", "ALLY ", "MiN"},
    };
    static const fw_rule says[] = { {" S", "", "S ", "e"} };
    const uint16_t mi = LTS_PAIRS_A + ('M' - 'A') * LTS_PAIR_TABLE_BYTES + ('I' - 'A') * 2;
    const uint16_t ay = LTS_PAIRS_A + ('Y' - 'A') * 2;
    return prepend_rules(image, TN_CHAR_RULES_LO + 'A', TN_CHAR_RULES_HI + 'A', tn_char_lists['A'], sample,
                         sizeof sample / sizeof sample[0]) &&
           prepend_rules(image, mi, mi + 1, lts_pair_lists['M' - 'A']['I' - 'A'], terminal,
                         sizeof terminal / sizeof terminal[0]) &&
           prepend_rules(image, ay, ay + 1, lts_pair_lists[0]['Y' - 'A'], says, 1);
}

void juno_on_idle(void *user, board *b)
{
    (void)user;
    static fw_image image;   /* about 90 KB, built once from the recovered image */
    static bool built;
    if (!built) {
        /* Measured on Juno 2.02: W5 caps at R6, W6 at R5, W7 at R4, W8 at R2. */
        static const uint8_t limits[] = { 7, 7, 7, 7, 6, 5, 4, 2, 0 };
        memcpy(&image, b->fw->img, sizeof image);
        memcpy(image.rom + CMD_SPEED_LIMITS, limits, sizeof limits);
        if (!juno_pronunciation(&image)) {
            fprintf(stderr, "juno: the pronunciation fixes do not fit the converted ROM data\n");
            abort();
        }
        built = true;
    }
    b->fw->img = &image;
    b->rom = image.rom;
    /* Set directly: @RR is ambiguous in the command parser. F=$20 keeps the comma baseline; Y=$1A sustains later
       stressed vowels as the Juno does, where the Apollo drops to the flat baseline. */
    static const uint8_t parameters[][2] = {
        {'A', 0xA9}, {'B', 0x29}, {'C', 0x07}, {'D', 0xE4}, {'E', 0xE3}, {'F', 0x20}, {'K', 0x24}, {'L', 0x8B},
        {'M', 0x0A}, {'N', 0x0D}, {'O', 0x0D}, {'P', 0xA5}, {'Q', 0x3E}, {'R', 0x18}, {'S', 0x04}, {'T', 0xDE},
        {'Y', 0x1A},
    };
    for (size_t i = 0; i < sizeof parameters / sizeof parameters[0]; i++)
        fw_wr8(b->fw, (uint16_t)(PROS_PARAMS + parameters[i][0] - 'A'), parameters[i][1]);
}
