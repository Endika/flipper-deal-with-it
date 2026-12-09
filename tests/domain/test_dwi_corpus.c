#include "include/domain/dwi_corpus.h"

#include <assert.h>
#include <stdio.h>
#include <string.h>

static void test_classify_lines(void) {
    uint8_t section = 0;
    const char *value = NULL;
    assert(dwi_corpus_classify_line("", NULL, NULL) == DwiLineBlank);
    assert(dwi_corpus_classify_line("# note", NULL, NULL) == DwiLineComment);
    assert(dwi_corpus_classify_line("order=2,1,3", NULL, &value) == DwiLineOrder);
    assert(strcmp(value, "2,1,3") == 0);
    assert(dwi_corpus_classify_line("invariant_prefixes=de,con", NULL, &value) == DwiLinePrefixes);
    assert(strcmp(value, "de,con") == 0);
    assert(dwi_corpus_classify_line("[3]", &section, NULL) == DwiLineSection);
    assert(section == 3);
    assert(dwi_corpus_classify_line("[4]", NULL, NULL) == DwiLineBad);
    assert(dwi_corpus_classify_line("[1", NULL, NULL) == DwiLineBad);
    assert(dwi_corpus_classify_line("[1]x", NULL, NULL) == DwiLineBad);
    assert(dwi_corpus_classify_line("a fool", NULL, NULL) == DwiLinePiece);
    assert(dwi_corpus_classify_line("[2] \t", &section, NULL) == DwiLineSection);
    assert(section == 2);
    assert(dwi_corpus_classify_line("[2] x", NULL, NULL) == DwiLineBad);
}

static void test_parse_order(void) {
    uint8_t order[DWI_PIECES];
    assert(dwi_corpus_parse_order("2,1,3", order));
    assert(order[0] == 2 && order[1] == 1 && order[2] == 3);
    assert(!dwi_corpus_parse_order("1,1,3", order));
    assert(!dwi_corpus_parse_order("1,2", order));
    assert(!dwi_corpus_parse_order("1,2,4", order));
    assert(!dwi_corpus_parse_order("1,2,3,", order));
    assert(!dwi_corpus_parse_order("1;2;3", order));
}

static void test_parse_prefixes(void) {
    char out[DWI_PREFIXES_MAX];
    assert(dwi_corpus_parse_prefixes("de,m\xC3\xA1s", out));
    assert(strcmp(out, "de,m\xE1s") == 0);
    assert(!dwi_corpus_parse_prefixes("\xF0\x9F\x98\x8E", out));
    assert(!dwi_corpus_parse_prefixes("", out));
}

static void test_check_piece_statuses(void) {
    char out[DWI_PIECE_MAX + 1];
    assert(dwi_corpus_check_piece("a fool", 1, NULL, out) == DwiCorpusOk);
    assert(strcmp(out, "a fool") == 0);
    assert(dwi_corpus_check_piece("\xF0\x9F\x98\x8E", 1, NULL, out) == DwiCorpusBadText);
    assert(dwi_corpus_check_piece("caf\xC3\xA9", 1, NULL, out) == DwiCorpusOk);
    assert(strcmp(out, "caf\xE9") == 0);
}

static void test_check_piece_rejects_blank_and_padded(void) {
    char out[DWI_PIECE_MAX + 1];
    assert(dwi_corpus_check_piece("", 1, NULL, out) == DwiCorpusBadText);
    assert(dwi_corpus_check_piece(" \t ", 1, NULL, out) == DwiCorpusBadText);
    assert(dwi_corpus_check_piece(" a", 1, NULL, out) == DwiCorpusBadText);
    assert(dwi_corpus_check_piece("a\t", 1, NULL, out) == DwiCorpusBadText);
    assert(dwi_corpus_check_piece("a b", 1, NULL, out) == DwiCorpusOk);
}

static void test_parse_order_ignores_trailing_whitespace(void) {
    uint8_t order[DWI_PIECES];
    assert(dwi_corpus_parse_order("1,2,3 \t", order));
}

static void test_check_piece_length_limit(void) {
    char out[DWI_PIECE_MAX + 1];
    char text[DWI_PIECE_MAX + 2];
    memset(text, 'x', DWI_PIECE_MAX);
    text[DWI_PIECE_MAX] = '\0';
    assert(dwi_corpus_check_piece(text, 1, NULL, out) == DwiCorpusOk);
    text[DWI_PIECE_MAX] = 'x';
    text[DWI_PIECE_MAX + 1] = '\0';
    assert(dwi_corpus_check_piece(text, 1, NULL, out) == DwiCorpusTooLong);
}

static void test_length_counts_latin1_bytes(void) {
    char out[DWI_PIECE_MAX + 1];
    char text[2 * DWI_PIECE_MAX + 1];
    for (int i = 0; i < DWI_PIECE_MAX; i++) {
        text[2 * i] = (char)0xC3;
        text[2 * i + 1] = (char)0xA9;
    }
    text[2 * DWI_PIECE_MAX] = '\0';
    assert(dwi_corpus_check_piece(text, 1, NULL, out) == DwiCorpusOk);
}

static void test_invariant_prefix_only_in_column_two(void) {
    char out[DWI_PIECE_MAX + 1];
    const char *prefixes = "de,con,m\xE1s";
    assert(dwi_corpus_check_piece("mojado", 2, prefixes, out) == DwiCorpusNotInvariant);
    assert(dwi_corpus_check_piece("de tomo y lomo", 2, prefixes, out) == DwiCorpusOk);
    assert(dwi_corpus_check_piece("m\xC3\xA1s feo", 2, prefixes, out) == DwiCorpusOk);
    assert(dwi_corpus_check_piece("mojado", 1, prefixes, out) == DwiCorpusOk);
    assert(dwi_corpus_check_piece("mojado", 3, prefixes, out) == DwiCorpusOk);
}

static void test_prefix_needs_following_space(void) {
    char out[DWI_PIECE_MAX + 1];
    assert(dwi_corpus_check_piece("dedo", 2, "de,con", out) == DwiCorpusNotInvariant);
    assert(dwi_corpus_check_piece("de", 2, "de,con", out) == DwiCorpusNotInvariant);
    assert(dwi_corpus_check_piece("con de", 2, "de,con", out) == DwiCorpusOk);
}

static void test_no_prefixes_means_no_constraint(void) {
    char out[DWI_PIECE_MAX + 1];
    assert(dwi_corpus_check_piece("mojado", 2, NULL, out) == DwiCorpusOk);
}

int main(void) {
    test_classify_lines();
    test_parse_order();
    test_parse_prefixes();
    test_check_piece_statuses();
    test_check_piece_rejects_blank_and_padded();
    test_parse_order_ignores_trailing_whitespace();
    test_check_piece_length_limit();
    test_length_counts_latin1_bytes();
    test_invariant_prefix_only_in_column_two();
    test_prefix_needs_following_space();
    test_no_prefixes_means_no_constraint();
    puts("test_dwi_corpus: ok");
    return 0;
}
