#include "include/domain/dwi_entropy.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static uint32_t fake_state;

static uint32_t fake_trng(void) {
    fake_state = fake_state * 1664525u + 1013904223u;
    return fake_state;
}

static void test_pick_in_range_and_covers_all(void) {
    DwiPool p;
    dwi_pool_init(&p, 1234);
    bool seen[40] = {false};
    for (uint32_t i = 0; i < 10000; i++) {
        uint16_t v = dwi_pool_pick(&p, i, 40);
        assert(v < 40);
        seen[v] = true;
    }
    for (int i = 0; i < 40; i++) {
        assert(seen[i]);
    }
}

static void test_pick_deterministic_with_fixed_seeds(void) {
    DwiPool a, b;
    dwi_pool_init(&a, 77);
    dwi_pool_init(&b, 77);
    for (uint32_t i = 0; i < 100; i++) {
        assert(dwi_pool_pick(&a, i, 1000) == dwi_pool_pick(&b, i, 1000));
    }
}

static void test_mix_changes_state(void) {
    DwiPool a, b;
    dwi_pool_init(&a, 5);
    dwi_pool_init(&b, 5);
    assert(a.sensor_events == 0);
    dwi_pool_mix(&b, 0xBEEF);
    assert(b.sensor_events == 1);
    int differs = 0;
    for (uint32_t i = 0; i < 20; i++) {
        differs += dwi_pool_pick(&a, 0, 65535) != dwi_pool_pick(&b, 0, 65535);
    }
    assert(differs > 0);
}

static void test_pick_zero_range_returns_zero(void) {
    DwiPool p;
    DwiRecent r;
    dwi_recent_init(&r);
    dwi_pool_init(&p, 1);
    fake_state = 1;
    uint16_t fresh = dwi_pick_fresh(&p, &r, 0, fake_trng, 0);
    assert(fresh == 0);
    assert(dwi_pool_pick(&p, 0, 0) == 0);
}

static void test_pick_fresh_avoids_last_8(void) {
    DwiPool p;
    DwiRecent r;
    dwi_recent_init(&r);
    dwi_pool_init(&p, 9);
    fake_state = 42;
    uint16_t hist[500];
    for (int i = 0; i < 500; i++) {
        hist[i] = dwi_pick_fresh(&p, &r, 1, fake_trng, 40);
        assert(hist[i] < 40);
        for (int j = 1; j <= DWI_RECENT && j <= i; j++) {
            assert(hist[i] != hist[i - j]);
        }
    }
}

static void test_pick_fresh_small_pool_terminates(void) {
    DwiPool p;
    DwiRecent r;
    dwi_recent_init(&r);
    dwi_pool_init(&p, 3);
    fake_state = 7;
    uint16_t prev = 0xFFFF;
    for (int i = 0; i < 100; i++) {
        uint16_t v = dwi_pick_fresh(&p, &r, 0, fake_trng, 3);
        assert(v < 3 && v != prev);
        prev = v;
    }
    uint16_t only = dwi_pick_fresh(&p, &r, 2, fake_trng, 1);
    assert(only == 0);
    only = dwi_pick_fresh(&p, &r, 2, fake_trng, 1);
    assert(only == 0);
}

static void test_zero_state_is_revived(void) {
    DwiPool p;
    dwi_pool_init(&p, 1);
    for (int i = 0; i < 4; i++) {
        p.s[i] = 0xABCD;
    }
    dwi_pool_mix(&p, 0xABCD);
    p.s[1] = p.s[2] = p.s[3] = 0;
    p.s[0] = 5;
    dwi_pool_mix(&p, 5);
    uint16_t a = dwi_pool_pick(&p, 0, 65535);
    uint16_t b = dwi_pool_pick(&p, 0, 65535);
    assert(a != 0 || b != 0);
}

int main(void) {
    test_zero_state_is_revived();
    test_pick_in_range_and_covers_all();
    test_pick_deterministic_with_fixed_seeds();
    test_mix_changes_state();
    test_pick_zero_range_returns_zero();
    test_pick_fresh_avoids_last_8();
    test_pick_fresh_small_pool_terminates();
    puts("test_dwi_entropy: ok");
    return 0;
}
