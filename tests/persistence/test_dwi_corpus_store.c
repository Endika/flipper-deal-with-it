#include "include/persistence/dwi_corpus_store.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    const char *text;
    size_t cursor;
} FakeFile;

static bool fake_read(void *ctx, char *buf, size_t cap, uint32_t *offset_out) {
    FakeFile *f = ctx;
    if (f->text[f->cursor] == '\0') {
        return false;
    }
    *offset_out = (uint32_t)f->cursor;
    size_t n = 0;
    while (f->text[f->cursor] != '\0' && f->text[f->cursor] != '\n') {
        if (n + 1 < cap) {
            buf[n++] = f->text[f->cursor];
        }
        f->cursor++;
    }
    if (f->text[f->cursor] == '\n') {
        f->cursor++;
    }
    buf[n] = '\0';
    return true;
}

static bool fake_at(void *ctx, uint32_t offset, char *buf, size_t cap) {
    FakeFile f = {((FakeFile *)ctx)->text, offset};
    uint32_t unused;
    return fake_read(&f, buf, cap, &unused);
}

static char corpus[8192];
static size_t used;

static void reset(void) {
    corpus[0] = '\0';
    used = 0;
}

static void add(const char *line) {
    used += (size_t)snprintf(corpus + used, sizeof(corpus) - used, "%s\n", line);
}

static void add_section(int n, int pieces, const char *first) {
    char line[48];
    snprintf(line, sizeof(line), "[%d]", n);
    add(line);
    for (int i = 0; i < pieces; i++) {
        if (i == 0 && first != NULL) {
            add(first);
        } else {
            snprintf(line, sizeof(line), "piece %d of %d", i, n);
            add(line);
        }
    }
}

static DwiCorpusResult run(DwiCorpusIndex *idx) {
    FakeFile f = {corpus, 0};
    return dwi_corpus_index(fake_read, &f, idx);
}

static void test_valid_corpus_indexes_all_columns(void) {
    DwiCorpusIndex idx;
    reset();
    add("# comment");
    add("order=1,2,3");
    add("");
    add_section(1, 40, NULL);
    add_section(2, 40, NULL);
    add_section(3, 40, NULL);
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusOk);
    assert(idx.count[0] == 40 && idx.count[1] == 40 && idx.count[2] == 40);
    assert(idx.order[0] == 1 && idx.order[1] == 2 && idx.order[2] == 3);
}

static void test_rejects_short_column(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add_section(1, 40, NULL);
    add_section(2, 39, NULL);
    add_section(3, 40, NULL);
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusShortColumn);
    assert(r.line == 83);
}

static void test_rejects_missing_section(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add_section(1, 40, NULL);
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusMissingSection);
}

static void test_bad_order_rejected(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,1,3");
    add_section(1, 40, NULL);
    add_section(2, 40, NULL);
    add_section(3, 40, NULL);
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusBadHeader);
    assert(r.line == 1);
}

static void test_spanish_piece2_must_be_invariant(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add("invariant_prefixes=de,con,sin,en,a,para,por,como,m\xC3\xA1s,menos");
    add_section(1, 40, NULL);
    add_section(2, 40, "de tomo y lomo");
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusNotInvariant);

    reset();
    add("order=1,2,3");
    add("invariant_prefixes=de,con,sin,en,a,para,por,como,m\xC3\xA1s,menos");
    add_section(1, 40, NULL);
    add("[2]");
    for (int i = 0; i < 40; i++) {
        add(i == 0 ? "mojado" : "de piece");
    }
    add_section(3, 40, NULL);
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusNotInvariant);
    assert(r.line == 2 + 41 + 1 + 1);
}

static void test_non_latin1_piece_reports_line(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add("[1]");
    add("fine");
    add("cool \xF0\x9F\x98\x8E");
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusBadText);
    assert(r.line == 4);
}

static void test_piece_roundtrip(void) {
    DwiCorpusIndex idx;
    char out[DWI_PIECE_MAX + 1];
    reset();
    add("order=2,1,3");
    add_section(1, 40, NULL);
    add_section(2, 40, "m\xC3\xA1s feo");
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusOk);
    FakeFile f = {corpus, 0};
    assert(dwi_corpus_piece(&idx, fake_at, &f, 1, 0, out, sizeof(out)));
    assert(strcmp(out, "m\xE1s feo") == 0);
    assert(dwi_corpus_piece(&idx, fake_at, &f, 2, 39, out, sizeof(out)));
    assert(strcmp(out, "piece 39 of 3") == 0);
    assert(!dwi_corpus_piece(&idx, fake_at, &f, 3, 0, out, sizeof(out)));
    assert(!dwi_corpus_piece(&idx, fake_at, &f, 1, 40, out, sizeof(out)));
}

static void test_blank_piece_rejected(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add("[1]");
    add("   ");
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusBadText);
    assert(r.line == 3);
}

static void test_piece_with_trailing_space_rejected(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add("invariant_prefixes=de");
    add_section(1, 40, NULL);
    add("[2]");
    add("de tomo ");
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusBadText);
    assert(r.line == 45);
}

static void test_trailing_whitespace_on_headers_accepted(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3 ");
    add("[1] ");
    for (int i = 0; i < 40; i++) {
        add("piece");
    }
    add("[2]\t");
    for (int i = 0; i < 40; i++) {
        add("piece");
    }
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusOk);
}

static void test_overlong_line_reports_line(void) {
    DwiCorpusIndex idx;
    char big[201];
    memset(big, 'x', 200);
    big[200] = '\0';
    reset();
    add("order=1,2,3");
    add("[1]");
    add(big);
    add("fine");
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusTooLong);
    assert(r.line == 3);
}

static void test_bom_is_skipped(void) {
    DwiCorpusIndex idx;
    reset();
    add("\xEF\xBB\xBForder=1,2,3");
    add_section(1, 40, NULL);
    add_section(2, 40, NULL);
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusOk);
}

static void test_too_many_pieces(void) {
    DwiCorpusIndex idx;
    reset();
    add("order=1,2,3");
    add_section(1, DWI_MAX_PER_COLUMN + 1, NULL);
    DwiCorpusResult r = run(&idx);
    assert(r.status == DwiCorpusTooMany);
    assert(r.line == 2 + DWI_MAX_PER_COLUMN + 1);
}

static void test_all_invariant_pieces_accepted(void) {
    DwiCorpusIndex idx;
    char line[48];
    reset();
    add("order=1,2,3");
    add("invariant_prefixes=de,con");
    add_section(1, 40, NULL);
    add("[2]");
    for (int i = 0; i < 40; i++) {
        snprintf(line, sizeof(line), "de tomo %d", i);
        add(line);
    }
    add_section(3, 40, NULL);
    assert(run(&idx).status == DwiCorpusOk);
}

int main(void) {
    test_valid_corpus_indexes_all_columns();
    test_rejects_short_column();
    test_rejects_missing_section();
    test_bad_order_rejected();
    test_spanish_piece2_must_be_invariant();
    test_non_latin1_piece_reports_line();
    test_piece_roundtrip();
    test_blank_piece_rejected();
    test_piece_with_trailing_space_rejected();
    test_trailing_whitespace_on_headers_accepted();
    test_overlong_line_reports_line();
    test_bom_is_skipped();
    test_too_many_pieces();
    test_all_invariant_pieces_accepted();
    puts("test_dwi_corpus_store: ok");
    return 0;
}
