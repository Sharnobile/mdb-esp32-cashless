/*
 * WROOM-1U PCB revision straps — pure decoding, host-tested in test/board_rev.
 *
 * Four GPIOs the board uses for nothing else are left open or tied straight
 * to GND on the PCB (no parts). Read with the internal pull-ups, a grounded
 * pin is a 1 bit:
 *
 *     bit 0 = GPIO38, bit 1 = GPIO37, bit 2 = GPIO36, bit 3 = GPIO35
 *
 * Code 0 (all open) is every board made before the straps existed (up to rev
 * 1.4.1; 1.4 and 1.4.1 cannot be told apart, they behave the same).
 *
 * New PCB revision that the firmware must tell apart: ground the pins of the
 * next free code on the PCB and add a row to BOARD_REVS. Codes 2-15 are free.
 * Never reuse a code and never drive these pins.
 */
#ifndef BOARD_REV_H
#define BOARD_REV_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

typedef struct {
    uint8_t     code;               /* strap value, 0-15 */
    const char *name;               /* reported in /mdb-log as "hw_rev" */
    bool        relay_active_high;  /* GPIO level that energises a relay */
} board_rev_t;

static const board_rev_t BOARD_REVS[] = {
    { 0, "1.4", false },    /* and older / 1.4.1: relays inverted */
    { 1, "1.5", true  },    /* relays off while the pins float at boot */
};
#define BOARD_REV_COUNT (sizeof(BOARD_REVS) / sizeof(BOARD_REVS[0]))

/* Levels as read on GPIO38, 37, 36, 35 (true = high = not grounded). */
static inline uint8_t board_rev_code(bool io38, bool io37, bool io36, bool io35)
{
    return (uint8_t) ((!io38) | (!io37) << 1 | (!io36) << 2 | (!io35) << 3);
}

/* A code this firmware does not know yet belongs to a newer PCB: treat it as
 * the newest known one. *known tells the caller to say so. */
static inline const board_rev_t *board_rev_lookup(uint8_t code, bool *known)
{
    for (size_t i = 0; i < BOARD_REV_COUNT; i++) {
        if (BOARD_REVS[i].code == code) {
            *known = true;
            return &BOARD_REVS[i];
        }
    }
    *known = false;
    return &BOARD_REVS[BOARD_REV_COUNT - 1];
}

#endif
