#include "include/domain/dwi_layout.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

// cppcheck-suppress constParameterCallback
static uint8_t width_from_ctx(void *ctx, uint8_t c) {
    (void)c;
    return *(const uint8_t *)ctx;
}

static void test_short_text_one_line(void) {
    uint8_t px = 6;
    DwiLayout l;
    assert(dwi_layout_wrap("hello world", width_from_ctx, &px, &l));
    assert(l.count == 1);
    assert(l.start[0] == 0);
    assert(l.len[0] == 11);
}

static void test_wraps_at_word_boundary(void) {
    uint8_t px = 17; /* 7 characters per line */
    DwiLayout l;
    assert(dwi_layout_wrap("aaaa bbbb", width_from_ctx, &px, &l));
    assert(l.count == 2);
    assert(l.start[0] == 0 && l.len[0] == 4);
    assert(l.start[1] == 5 && l.len[1] == 4);
}

static void test_line_may_be_exactly_full(void) {
    uint8_t px = 6;
    char text[32];
    memset(text, 'a', 20);
    text[20] = '\0';
    DwiLayout l;
    assert(dwi_layout_wrap(text, width_from_ctx, &px, &l));
    assert(l.count == 1 && l.len[0] == 20);
    text[20] = 'a';
    text[21] = '\0';
    assert(!dwi_layout_wrap(text, width_from_ctx, &px, &l));
}

static void test_too_long_fails(void) {
    uint8_t px = 6;
    char text[62];
    memset(text, 'a', 61);
    text[61] = '\0';
    DwiLayout l;
    assert(!dwi_layout_wrap(text, width_from_ctx, &px, &l));
}

static void test_too_many_lines_fails(void) {
    uint8_t px = 60; /* 2 characters per line */
    DwiLayout l;
    assert(dwi_layout_wrap("ab cd ef", width_from_ctx, &px, &l));
    assert(l.count == 3);
    assert(!dwi_layout_wrap("ab cd ef gh", width_from_ctx, &px, &l));
}

static void test_compose_respects_order(void) {
    const char *pieces[DWI_PIECES] = {"turnip", "absolute", "\xBF?"};
    const uint8_t order[DWI_PIECES] = {2, 1, 3};
    char out[64];
    dwi_compose(pieces, order, out, sizeof(out));
    assert(strcmp(out, "absolute turnip \xBF?") == 0);
}

static void test_compose_truncates_safely(void) {
    const char *pieces[DWI_PIECES] = {"one", "two", "three"};
    const uint8_t order[DWI_PIECES] = {1, 2, 3};
    char out[8];
    dwi_compose(pieces, order, out, sizeof(out));
    assert(strcmp(out, "one two") == 0);
    char tiny[1] = {'x'};
    dwi_compose(pieces, order, tiny, sizeof(tiny));
    assert(tiny[0] == '\0');
}

static void test_wrap_is_stable_when_words_are_appended(void) {
    uint8_t px = 6;
    const char *full = "you absolute turnip with the charm of a wet sock in July";
    DwiLayout whole;
    assert(dwi_layout_wrap(full, width_from_ctx, &px, &whole));
    for (const char *space = strchr(full, ' '); space != NULL; space = strchr(space + 1, ' ')) {
        char prefix[64];
        memcpy(prefix, full, (size_t)(space - full));
        prefix[space - full] = '\0';
        DwiLayout part;
        assert(dwi_layout_wrap(prefix, width_from_ctx, &px, &part));
        assert(part.count <= whole.count);
        for (uint8_t i = 0; i < part.count; i++) {
            assert(part.start[i] == whole.start[i]);
            assert(i + 1 == part.count ? part.len[i] <= whole.len[i] : part.len[i] == whole.len[i]);
        }
    }
}

int main(void) {
    test_short_text_one_line();
    test_wraps_at_word_boundary();
    test_line_may_be_exactly_full();
    test_too_long_fails();
    test_too_many_lines_fails();
    test_compose_respects_order();
    test_compose_truncates_safely();
    test_wrap_is_stable_when_words_are_appended();
    puts("test_dwi_layout: ok");
    return 0;
}
