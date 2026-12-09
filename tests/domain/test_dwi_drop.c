#include "include/domain/dwi_drop.h"

#include <assert.h>
#include <stdio.h>

static void test_starts_above_the_screen(void) {
    assert(dwi_drop_y(0) == DWI_DROP_FROM_Y);
}

static void test_lands_on_time_and_stays(void) {
    assert(dwi_drop_y(DWI_DROP_MS) == DWI_DROP_TO_Y);
    assert(dwi_drop_y(DWI_DROP_MS + 5000) == DWI_DROP_TO_Y);
    assert(dwi_drop_y(UINT32_MAX) == DWI_DROP_TO_Y);
}

static void test_never_moves_up_nor_overshoots(void) {
    int16_t previous = dwi_drop_y(0);
    for (uint32_t t = 1; t <= DWI_DROP_MS + 100; t++) {
        int16_t y = dwi_drop_y(t);
        assert(y >= previous);
        assert(y <= DWI_DROP_TO_Y);
        previous = y;
    }
}

static void test_accelerates(void) {
    int16_t first_half = dwi_drop_y(DWI_DROP_MS / 2) - dwi_drop_y(0);
    int16_t second_half = dwi_drop_y(DWI_DROP_MS) - dwi_drop_y(DWI_DROP_MS / 2);
    assert(second_half > first_half);
}

int main(void) {
    test_starts_above_the_screen();
    test_lands_on_time_and_stays();
    test_never_moves_up_nor_overshoots();
    test_accelerates();
    puts("test_dwi_drop: ok");
    return 0;
}
