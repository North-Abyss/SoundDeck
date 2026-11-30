/**
 * @file sd_json.c
 * @brief Recursive-descent JSON parser and escaped JSON string builder.
 *
 * [WHY]
 * Parses large `pw-dump` / `pactl -f json` payloads and IPC messages safely
 * without external library dependencies or shell-escaping fragility.
 */
#define _POSIX_C_SOURCE 200809L
#include "sd_json.h"

#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
    int depth;
} Parser;

#define SD_JSON_MAX_DEPTH 64

static void skip_ws(Parser *ps) {
    while (*ps->p && (*ps->p == ' ' || *ps->p == '\t' || *ps->p == '\n' || *ps->p == '\r')) {
        ps->p++;
    }
}

static SdJsonValue *alloc_val(SdJsonType t) {
    SdJsonValue *v = calloc(1, sizeof(SdJsonValue));
    if (v) v->type = t;
    return v;
}

static SdJsonValue *parse_value(Parser *ps);

static char *parse_string_raw(Parser *ps) {
    if (*ps->p != '"') return NULL;
    ps->p++;
    SdStrBuf sb;
    sd_sb_init(&sb);
    while (*ps->p && *ps->p != '"') {
        unsigned char c = (unsigned char)*ps->p++;
        if (c == '\\') {
            char esc = *ps->p++;
            if (!esc) { sd_sb_free(&sb); return NULL; }
            switch (esc) {
                case '"': sd_sb_append(&sb, "\""); break;
                case '\\': sd_sb_append(&sb, "\\"); break;
                case '/': sd_sb_append(&sb, "/"); break;
                case 'b': sd_sb_append(&sb, "\b"); break;
                case 'f': sd_sb_append(&sb, "\f"); break;
                case 'n': sd_sb_append(&sb, "\n"); break;
                case 'r': sd_sb_append(&sb, "\r"); break;
                case 't': sd_sb_append(&sb, "\t"); break;
                case 'u': {
                    unsigned int cp = 0;
                    for (int i = 0; i < 4; i++) {
                        char h = ps->p[i];
                        if (!isxdigit((unsigned char)h)) { sd_sb_free(&sb); return NULL; }
                        cp <<= 4;
                        if (h >= '0' && h <= '9') cp |= (unsigned int)(h - '0');
                        else if (h >= 'a' && h <= 'f') cp |= (unsigned int)(h - 'a' + 10);
                        else cp |= (unsigned int)(h - 'A' + 10);
                    }
                    ps->p += 4;
                    char utf8[5] = {0};
                    if (cp < 0x80) {
                        utf8[0] = (char)cp;
                    } else if (cp < 0x800) {
                        utf8[0] = (char)(0xC0 | (cp >> 6));
                        utf8[1] = (char)(0x80 | (cp & 0x3F));
                    } else {
                        utf8[0] = (char)(0xE0 | (cp >> 12));
                        utf8[1] = (char)(0x80 | ((cp >> 6) & 0x3F));
                        utf8[2] = (char)(0x80 | (cp & 0x3F));
                    }
                    sd_sb_append(&sb, utf8);
                    break;
                }
                default: {
                    char ch[2] = {esc, '\0'};
                    sd_sb_append(&sb, ch);
                    break;
                }
            }
        } else {
            char ch[2] = {(char)c, '\0'};
            sd_sb_append(&sb, ch);
        }
    }
    if (*ps->p != '"') {
        sd_sb_free(&sb);
        return NULL;
    }
    ps->p++;
    if (!sb.data) return strdup("");
    return sb.data;
}

static SdJsonValue *parse_array(Parser *ps) {
    if (ps->depth >= SD_JSON_MAX_DEPTH) return NULL;
    ps->depth++;
    ps->p++; /* '[' */
    SdJsonValue *arr = alloc_val(SD_JSON_ARRAY);
    if (!arr) return NULL;
    skip_ws(ps);
    if (*ps->p == ']') {
        ps->p++;
        ps->depth--;
        return arr;
    }
    SdJsonValue *tail = NULL;
    while (*ps->p) {
        skip_ws(ps);
        SdJsonValue *item = parse_value(ps);
        if (!item) { sd_json_free(arr); return NULL; }
        if (!arr->child) arr->child = item;
        else tail->next = item;
        tail = item;
        skip_ws(ps);
        if (*ps->p == ',') { ps->p++; continue; }
        if (*ps->p == ']') { ps->p++; ps->depth--; return arr; }
        sd_json_free(arr);
        return NULL;
    }
    sd_json_free(arr);
    return NULL;
}

static SdJsonValue *parse_object(Parser *ps) {
    if (ps->depth >= SD_JSON_MAX_DEPTH) return NULL;
    ps->depth++;
    ps->p++; /* '{' */
    SdJsonValue *obj = alloc_val(SD_JSON_OBJECT);
    if (!obj) return NULL;
    skip_ws(ps);
    if (*ps->p == '}') {
        ps->p++;
        ps->depth--;
        return obj;
    }
    SdJsonValue *tail = NULL;
    while (*ps->p) {
        skip_ws(ps);
        char *key = parse_string_raw(ps);
        if (!key) { sd_json_free(obj); return NULL; }
        skip_ws(ps);
        if (*ps->p != ':') { free(key); sd_json_free(obj); return NULL; }
        ps->p++;
        skip_ws(ps);
        SdJsonValue *val = parse_value(ps);
        if (!val) { free(key); sd_json_free(obj); return NULL; }
        val->key = key;
        if (!obj->child) obj->child = val;
        else tail->next = val;
        tail = val;
        skip_ws(ps);
        if (*ps->p == ',') { ps->p++; continue; }
        if (*ps->p == '}') { ps->p++; ps->depth--; return obj; }
        sd_json_free(obj);
        return NULL;
    }
    sd_json_free(obj);
    return NULL;
}

static SdJsonValue *parse_value(Parser *ps) {
    skip_ws(ps);
    char c = *ps->p;
    if (!c) return NULL;
    if (c == '{') return parse_object(ps);
    if (c == '[') return parse_array(ps);
    if (c == '"') {
        char *s = parse_string_raw(ps);
        if (!s) return NULL;
        SdJsonValue *v = alloc_val(SD_JSON_STRING);
        if (!v) { free(s); return NULL; }
        v->str_val = s;
        return v;
    }
    if (strncmp(ps->p, "true", 4) == 0) {
        ps->p += 4;
        SdJsonValue *v = alloc_val(SD_JSON_BOOL);
        if (v) v->bool_val = true;
        return v;
    }
    if (strncmp(ps->p, "false", 5) == 0) {
        ps->p += 5;
        SdJsonValue *v = alloc_val(SD_JSON_BOOL);
        if (v) v->bool_val = false;
        return v;
    }
    if (strncmp(ps->p, "null", 4) == 0) {
        ps->p += 4;
        return alloc_val(SD_JSON_NULL);
    }
    if (c == '-' || isdigit((unsigned char)c)) {
        char *end = NULL;
        double num = strtod(ps->p, &end);
        if (end == ps->p) return NULL;
        ps->p = end;
        SdJsonValue *v = alloc_val(SD_JSON_NUMBER);
        if (v) v->num_val = num;
        return v;
    }
    return NULL;
}

SdJsonValue *sd_json_parse(const char *text) {
    if (!text) return NULL;
    Parser ps = { .p = text, .depth = 0 };
    return parse_value(&ps);
}

void sd_json_free(SdJsonValue *val) {
    while (val) {
        SdJsonValue *next = val->next;
        if (val->child) sd_json_free(val->child);
        free(val->key);
        free(val->str_val);
        free(val);
        val = next;
    }
}

const SdJsonValue *sd_json_get(const SdJsonValue *obj, const char *key) {
    if (!obj || obj->type != SD_JSON_OBJECT || !key) return NULL;
    for (const SdJsonValue *c = obj->child; c; c = c->next) {
        if (c->key && strcmp(c->key, key) == 0) return c;
    }
    return NULL;
}

const char *sd_json_get_str(const SdJsonValue *obj, const char *key, const char *fallback) {
    const SdJsonValue *v = sd_json_get(obj, key);
    if (v && v->type == SD_JSON_STRING && v->str_val) return v->str_val;
    return fallback;
}

double sd_json_get_num(const SdJsonValue *obj, const char *key, double fallback) {
    const SdJsonValue *v = sd_json_get(obj, key);
    if (v && v->type == SD_JSON_NUMBER) return v->num_val;
    return fallback;
}

int sd_json_get_int(const SdJsonValue *obj, const char *key, int fallback) {
    const SdJsonValue *v = sd_json_get(obj, key);
    if (v && v->type == SD_JSON_NUMBER) return (int)v->num_val;
    if (v && v->type == SD_JSON_STRING && v->str_val && v->str_val[0] != '\0') {
        char *end = NULL;
        long val = strtol(v->str_val, &end, 10);
        if (end && *end == '\0') return (int)val;
    }
    return fallback;
}

bool sd_json_get_bool(const SdJsonValue *obj, const char *key, bool fallback) {
    const SdJsonValue *v = sd_json_get(obj, key);
    if (v && v->type == SD_JSON_BOOL) return v->bool_val;
    if (v && v->type == SD_JSON_STRING && v->str_val) {
        if (strcmp(v->str_val, "true") == 0) return true;
        if (strcmp(v->str_val, "false") == 0) return false;
    }
    return fallback;
}

size_t sd_json_array_len(const SdJsonValue *arr) {
    if (!arr || arr->type != SD_JSON_ARRAY) return 0;
    size_t count = 0;
    for (const SdJsonValue *c = arr->child; c; c = c->next) count++;
    return count;
}

const SdJsonValue *sd_json_array_at(const SdJsonValue *arr, size_t idx) {
    if (!arr || arr->type != SD_JSON_ARRAY) return NULL;
    size_t i = 0;
    for (const SdJsonValue *c = arr->child; c; c = c->next, i++) {
        if (i == idx) return c;
    }
    return NULL;
}

static void sb_grow(SdStrBuf *sb, size_t extra) {
    size_t need = sb->len + extra + 1;
    if (need <= sb->cap) return;
    size_t ncap = sb->cap ? sb->cap * 2 : 256;
    while (ncap < need) ncap *= 2;
    char *nd = realloc(sb->data, ncap);
    if (!nd) return;
    sb->data = nd;
    sb->cap = ncap;
}

void sd_sb_init(SdStrBuf *sb) {
    sb->data = malloc(256);
    sb->len = 0;
    sb->cap = sb->data ? 256 : 0;
    if (sb->data) sb->data[0] = '\0';
}

void sd_sb_free(SdStrBuf *sb) {
    free(sb->data);
    sb->data = NULL;
    sb->len = 0;
    sb->cap = 0;
}

void sd_sb_append(SdStrBuf *sb, const char *s) {
    if (!s) return;
    size_t n = strlen(s);
    sb_grow(sb, n);
    if (!sb->data) return;
    memcpy(sb->data + sb->len, s, n);
    sb->len += n;
    sb->data[sb->len] = '\0';
}

void sd_sb_appendf(SdStrBuf *sb, const char *fmt, ...) {
    va_list ap, ap2;
    va_start(ap, fmt);
    va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap);
    va_end(ap);
    if (need > 0) {
        sb_grow(sb, (size_t)need);
        if (sb->data) {
            vsnprintf(sb->data + sb->len, (size_t)need + 1, fmt, ap2);
            sb->len += (size_t)need;
        }
    }
    va_end(ap2);
}

void sd_sb_append_json_str(SdStrBuf *sb, const char *s) {
    sd_sb_append(sb, "\"");
    if (s) {
        for (const unsigned char *p = (const unsigned char *)s; *p; p++) {
            switch (*p) {
                case '"': sd_sb_append(sb, "\\\""); break;
                case '\\': sd_sb_append(sb, "\\\\"); break;
                case '\b': sd_sb_append(sb, "\\b"); break;
                case '\f': sd_sb_append(sb, "\\f"); break;
                case '\n': sd_sb_append(sb, "\\n"); break;
                case '\r': sd_sb_append(sb, "\\r"); break;
                case '\t': sd_sb_append(sb, "\\t"); break;
                default:
                    if (*p < 0x20) sd_sb_appendf(sb, "\\u%04x", *p);
                    else {
                        char ch[2] = {(char)*p, '\0'};
                        sd_sb_append(sb, ch);
                    }
                    break;
            }
        }
    }
    sd_sb_append(sb, "\"");
}
