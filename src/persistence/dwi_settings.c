#include "include/persistence/dwi_settings.h"

#include <string.h>

static const char LANGS[][3] = {"en", "es"};
static const char *const SOURCES[] = {"software", "infrared", "subghz"};
#define SOURCE_COUNT (sizeof SOURCES / sizeof SOURCES[0])

void dwi_settings_default(DwiSettings *s) {
    s->lang = DwiLangEn;
    s->source = DwiSourceSoftware;
}

size_t dwi_settings_write(const DwiSettings *s, char *buf, size_t cap) {
    if (cap == 0) {
        return 0;
    }
    buf[0] = '\0';
    char text[64];
    size_t n = 0;
    const char *parts[] = {"version=1\nlang=", LANGS[s->lang], "\nsource=", SOURCES[s->source],
                           "\n"};
    for (size_t i = 0; i < sizeof parts / sizeof parts[0]; i++) {
        size_t len = strlen(parts[i]);
        if (n + len >= sizeof text) {
            return 0;
        }
        memcpy(text + n, parts[i], len);
        n += len;
    }
    if (n >= cap) {
        return 0;
    }
    memcpy(buf, text, n);
    buf[n] = '\0';
    return n;
}

static bool lang_from(const char *v, size_t len, DwiLang *out) {
    for (size_t i = 0; i < sizeof LANGS / sizeof LANGS[0]; i++) {
        if (len == strlen(LANGS[i]) && memcmp(v, LANGS[i], len) == 0) {
            *out = (DwiLang)i;
            return true;
        }
    }
    return false;
}

static bool source_from(const char *v, size_t len, DwiSource *out) {
    for (size_t i = 0; i < SOURCE_COUNT; i++) {
        if (len == strlen(SOURCES[i]) && memcmp(v, SOURCES[i], len) == 0) {
            *out = (DwiSource)i;
            return true;
        }
    }
    return false;
}

static bool key_is(const char *k, size_t klen, const char *name) {
    return klen == strlen(name) && memcmp(k, name, klen) == 0;
}

bool dwi_settings_parse(const char *buf, DwiSettings *out) {
    DwiSettings parsed;
    dwi_settings_default(&parsed);
    bool has_version = false;
    bool has_lang = false;
    bool has_source = false;
    bool ok = true;

    const char *p = buf;
    while (ok && *p != '\0') {
        const char *end = p;
        while (*end != '\0' && *end != '\n') {
            end++;
        }
        const char *line_end = end;
        if (line_end > p && line_end[-1] == '\r') {
            line_end--;
        }
        const char *eq = p;
        while (eq < line_end && *eq != '=') {
            eq++;
        }
        if (eq < line_end) {
            size_t klen = (size_t)(eq - p);
            const char *v = eq + 1;
            size_t vlen = (size_t)(line_end - v);
            if (key_is(p, klen, "version")) {
                ok = vlen == 1 && v[0] == '0' + DWI_SETTINGS_VERSION;
                has_version = ok;
            } else if (key_is(p, klen, "lang")) {
                ok = lang_from(v, vlen, &parsed.lang);
                has_lang = ok;
            } else if (key_is(p, klen, "source")) {
                ok = source_from(v, vlen, &parsed.source);
                has_source = ok;
            }
        }
        p = (*end == '\n') ? end + 1 : end;
    }

    if (ok && has_version && has_lang && has_source) {
        *out = parsed;
        return true;
    }
    dwi_settings_default(out);
    return false;
}
