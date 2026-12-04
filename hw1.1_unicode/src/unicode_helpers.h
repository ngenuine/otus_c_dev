#ifndef UNICODE_H
#define UNICODE_H

#include <stdbool.h>
#include <stdint.h>

typedef enum {
    ENC_CP1251        = 0,
    ENC_ISO_8859_5    = 1,
    ENC_KOI8R         = 2,
    ENC_COUNT
} encoding_t;

bool is_surrogate(uint32_t cp);

bool is_out_of_range(uint32_t cp);

int parse_encoding(const char *s, encoding_t *out);

bool get_unicode_code_point(unsigned char byte, encoding_t* encoding, uint32_t* unicode_code_point);

#endif