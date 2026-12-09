#include "include/domain/dwi_reveal.h"

#include <assert.h>
#include <stdio.h>

#define PIXELS 2048

static void test_reveal_monotonic(void) {
    for (uint16_t px = 0; px < PIXELS; px++) {
        bool fixed = false;
        for (uint16_t p = 0; p <= 1000; p += 10) {
            bool now = dwi_reveal_fixed(px, p, 0xC0FFEE);
            assert(!fixed || now);
            fixed = now;
        }
    }
}

static void test_reveal_extremes(void) {
    for (uint16_t px = 0; px < PIXELS; px++) {
        assert(dwi_reveal_fixed(px, 1000, 99));
        assert(!dwi_reveal_fixed(px, 0, 99));
    }
}

static void test_reveal_is_roughly_proportional(void) {
    int fixed = 0;
    for (uint16_t px = 0; px < PIXELS; px++) {
        fixed += dwi_reveal_fixed(px, 500, 12345);
    }
    assert(fixed > PIXELS * 4 / 10 && fixed < PIXELS * 6 / 10);
}

static void test_reveal_depends_on_seed(void) {
    int differs = 0;
    for (uint16_t px = 0; px < PIXELS; px++) {
        differs += dwi_reveal_fixed(px, 500, 1) != dwi_reveal_fixed(px, 500, 2);
    }
    assert(differs > 0);
}

static void test_noise_is_sparse(void) {
    int lit = 0;
    for (uint16_t px = 0; px < PIXELS; px++) {
        lit += dwi_reveal_noise(px, 7, 12345);
    }
    assert(lit > PIXELS * 15 / 100 && lit < PIXELS * 35 / 100);
}

static void test_noise_flickers_between_frames(void) {
    int differs = 0;
    for (uint16_t px = 0; px < PIXELS; px++) {
        differs += dwi_reveal_noise(px, 1, 9) != dwi_reveal_noise(px, 2, 9);
    }
    assert(differs > PIXELS / 10);
}

static void test_noise_is_deterministic(void) {
    for (uint16_t px = 0; px < PIXELS; px++) {
        assert(dwi_reveal_noise(px, 5, 77) == dwi_reveal_noise(px, 5, 77));
    }
}

int main(void) {
    test_reveal_monotonic();
    test_reveal_extremes();
    test_reveal_is_roughly_proportional();
    test_reveal_depends_on_seed();
    test_noise_is_sparse();
    test_noise_flickers_between_frames();
    test_noise_is_deterministic();
    puts("test_dwi_reveal: ok");
    return 0;
}
