#include "include/domain/dwi_rssi.h"

#include <assert.h>
#include <stdio.h>

#define DB(x) ((x) * 16)

static int32_t jitter(int i) {
    static const int pattern[] = {0, 3, -2, 1, -3, 2, -1, 3, -3, 0};
    return DB(pattern[i % 10]);
}

static void seed(DwiRssiGate *g, int32_t noise) {
    dwi_rssi_gate_init(g);
    assert(!dwi_rssi_gate_feed(g, noise));
}

static void test_first_reading_only_seeds(void) {
    DwiRssiGate g;
    dwi_rssi_gate_init(&g);
    assert(!dwi_rssi_gate_feed(&g, DB(-30)));
    assert(g.floor_x16 == DB(-30));
}

static void test_steady_noise_never_fires(void) {
    DwiRssiGate g;
    seed(&g, DB(-95));
    for (int i = 0; i < 5000; i++) {
        assert(!dwi_rssi_gate_feed(&g, DB(-95) + jitter(i)));
    }
}

static void test_burst_fires_and_floor_stays(void) {
    DwiRssiGate g;
    seed(&g, DB(-95));
    for (int i = 0; i < 100; i++) {
        assert(!dwi_rssi_gate_feed(&g, DB(-95) + jitter(i)));
    }
    int32_t floor_before = g.floor_x16;
    for (int i = 0; i < 100; i++) {
        assert(dwi_rssi_gate_feed(&g, DB(-75) + jitter(i)));
    }
    assert(g.floor_x16 == floor_before);
}

static void test_noise_after_burst_does_not_fire(void) {
    DwiRssiGate g;
    seed(&g, DB(-95));
    for (int i = 0; i < 20; i++) {
        assert(dwi_rssi_gate_feed(&g, DB(-70)));
    }
    for (int i = 0; i < 1000; i++) {
        assert(!dwi_rssi_gate_feed(&g, DB(-95) + jitter(i)));
    }
}

static void test_floor_follows_slow_drift(void) {
    DwiRssiGate g;
    seed(&g, DB(-95));
    for (int step = 0; step <= 10 * 50; step++) {
        int32_t level = DB(-95) + DB(10) * step / (10 * 50);
        assert(!dwi_rssi_gate_feed(&g, level + jitter(step)));
    }
    assert(g.floor_x16 > DB(-95) + DB(5));
}

int main(void) {
    test_first_reading_only_seeds();
    test_steady_noise_never_fires();
    test_burst_fires_and_floor_stays();
    test_noise_after_burst_does_not_fire();
    test_floor_follows_slow_drift();
    puts("test_dwi_rssi: ok");
    return 0;
}
