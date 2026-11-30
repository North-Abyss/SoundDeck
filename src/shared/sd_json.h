/**
 * @file sd_json.h
 * @brief Lightweight zero-dependency JSON parser and builder for SoundDeck.
 *
 * [WHY]
 * Avoids external JSON library dev dependencies (cJSON/jansson) so SoundDeck
 * builds cleanly with only gcc/cmake/gtk+-3.0 on any Linux distribution.
 */
#ifndef SOUNDDECK_SHARED_JSON_H
#define SOUNDDECK_SHARED_JSON_H

#include <stdbool.h>
#include <stddef.h>

typedef enum {
    SD_JSON_NULL = 0,
    SD_JSON_BOOL,
    SD_JSON_NUMBER,
    SD_JSON_STRING,
    SD_JSON_ARRAY,
    SD_JSON_OBJECT
} SdJsonType;

typedef struct SdJsonValue {
    SdJsonType type;
    char *key;
    bool bool_val;
    double num_val;
    char *str_val;
    struct SdJsonValue *child;
    struct SdJsonValue *next;
} SdJsonValue;

SdJsonValue *sd_json_parse(const char *text);
void sd_json_free(SdJsonValue *val);

const SdJsonValue *sd_json_get(const SdJsonValue *obj, const char *key);
const char *sd_json_get_str(const SdJsonValue *obj, const char *key, const char *fallback);
double sd_json_get_num(const SdJsonValue *obj, const char *key, double fallback);
int sd_json_get_int(const SdJsonValue *obj, const char *key, int fallback);
bool sd_json_get_bool(const SdJsonValue *obj, const char *key, bool fallback);
size_t sd_json_array_len(const SdJsonValue *arr);
const SdJsonValue *sd_json_array_at(const SdJsonValue *arr, size_t idx);

/* Dynamic string builder for safe JSON serialization */
typedef struct {
    char *data;
    size_t len;
    size_t cap;
} SdStrBuf;

void sd_sb_init(SdStrBuf *sb);
void sd_sb_free(SdStrBuf *sb);
void sd_sb_append(SdStrBuf *sb, const char *s);
void sd_sb_appendf(SdStrBuf *sb, const char *fmt, ...);
void sd_sb_append_json_str(SdStrBuf *sb, const char *s);

#endif /* SOUNDDECK_SHARED_JSON_H */
