#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "board_rev.h"

int main(void)
{
    bool known;

    /* All pins open: every board up to rev 1.4.1, relays inverted. */
    assert(board_rev_code(true, true, true, true) == 0);
    const board_rev_t *r = board_rev_lookup(0, &known);
    assert(known && !strcmp(r->name, "1.4") && !r->relay_active_high);

    /* Only GPIO38 grounded: rev 1.5. */
    assert(board_rev_code(false, true, true, true) == 1);
    r = board_rev_lookup(1, &known);
    assert(known && !strcmp(r->name, "1.5") && r->relay_active_high);

    /* Every strap has its own bit. */
    assert(board_rev_code(true, false, true, true) == 2);
    assert(board_rev_code(true, true, false, true) == 4);
    assert(board_rev_code(true, true, true, false) == 8);
    assert(board_rev_code(false, false, false, false) == 15);

    /* Codes are unique and fit the straps. */
    for (size_t i = 0; i < BOARD_REV_COUNT; i++) {
        assert(BOARD_REVS[i].code <= 15);
        for (size_t j = i + 1; j < BOARD_REV_COUNT; j++)
            assert(BOARD_REVS[i].code != BOARD_REVS[j].code);
    }

    /* A future PCB on this firmware behaves like the newest known one. */
    r = board_rev_lookup(15, &known);
    assert(!known && r == &BOARD_REVS[BOARD_REV_COUNT - 1] && r->relay_active_high);

    puts("board_rev: all tests passed");
    return 0;
}
