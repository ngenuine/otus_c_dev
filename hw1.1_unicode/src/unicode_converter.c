#include "unicode_converter.h"

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <strings.h>   /* strcasecmp — POSIX */

#define POLICY_REPLACE 1

const int rows = 8;
const int cols = 16;

enum { UNMAPPED = 0 };                        /* в таблицах: байт не определён */

// KOI8-R для диапазона байтов 0x80–0xFF: 0x80 - 0-й элемент, 0x81 - 1-й, ..., 0xD0 - 80-й, ..., 0xFF - 127
static const uint16_t koi8r_table[128] = {
    0x2500, 0x2502, 0x250C, 0x2510, 0x2514, 0x2518, 0x251C, 0x2524, 0x252C, 0x2534, 0x253C, 0x2580, 0x2584, 0x2588, 0x258C, 0x2590,
    0x2591, 0x2592, 0x2593, 0x2320, 0x25A0, 0x2219, 0x221A, 0x2248, 0x2264, 0x2265, 0x00A0, 0x2321, 0x00B0, 0x00B2, 0x00B7, 0x00F7,
    0x2550, 0x2551, 0x2552, 0x0451, 0x2553, 0x2554, 0x2555, 0x2556, 0x2557, 0x2558, 0x2559, 0x255A, 0x255B, 0x255C, 0x255D, 0x255E,
    0x255F, 0x2560, 0x2561, 0x0401, 0x2562, 0x2563, 0x2564, 0x2565, 0x2566, 0x2567, 0x2568, 0x2569, 0x256A, 0x256B, 0x256C, 0x00A9,
    0x044E, 0x0430, 0x0431, 0x0446, 0x0434, 0x0435, 0x0444, 0x0433, 0x0445, 0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E,
    0x043F, 0x044F, 0x0440, 0x0441, 0x0442, 0x0443, 0x0436, 0x0432, 0x044C, 0x044B, 0x0437, 0x0448, 0x044D, 0x0449, 0x0447, 0x044A,
    0x042E, 0x0410, 0x0411, 0x0426, 0x0414, 0x0415, 0x0424, 0x0413, 0x0425, 0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E,
    0x041F, 0x042F, 0x0420, 0x0421, 0x0422, 0x0423, 0x0416, 0x0412, 0x042C, 0x042B, 0x0417, 0x0428, 0x042D, 0x0429, 0x0427, 0x042A
};

static const uint16_t cp1251_table[128] = {
    0x0402, 0x0403, 0x201A, 0x0453, 0x201E, 0x2026, 0x2020, 0x2021, 0x20AC,                   0x2030, 0x0409, 0x2039, 0x040A, 0x040C, 0x040B, 0x040F,
    0x0452, 0x2018, 0x2019, 0x201C, 0x201D, 0x2022, 0x2013, 0x2014, [0x98 - 0x80] = UNMAPPED, 0x2122, 0x0459, 0x203A, 0x045A, 0x045C, 0x045B, 0x045F,
    0x00A0, 0x040E, 0x045E, 0x0408, 0x00A4, 0x0490, 0x00A6, 0x00A7, 0x0401,                   0x00A9, 0x0404, 0x00AB, 0x00AC, 0x00AD, 0x00AE, 0x0407,
    0x00B0, 0x00B1, 0x0406, 0x0456, 0x0491, 0x00B5, 0x00B6, 0x00B7, 0x0451,                   0x2116, 0x0454, 0x00BB, 0x0458, 0x0405, 0x0455, 0x0457,
    0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417, 0x0418,                   0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F,
    0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427, 0x0428,                   0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F,
    0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437, 0x0438,                   0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F,
    0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447, 0x0448,                   0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F
};

static const uint16_t iso8859_5_table[128] = {
    0x0080, 0x0081, 0x0082, 0x0083, 0x0084, 0x0085, 0x0086, 0x0087, 0x0088, 0x0089, 0x008A, 0x008B, 0x008C, 0x008D, 0x008E, 0x008F,
    0x0090, 0x0091, 0x0092, 0x0093, 0x0094, 0x0095, 0x0096, 0x0097, 0x0098, 0x0099, 0x009A, 0x009B, 0x009C, 0x009D, 0x009E, 0x009F,
    0x00A0, 0x0401, 0x0402, 0x0403, 0x0404, 0x0405, 0x0406, 0x0407, 0x0408, 0x0409, 0x040A, 0x040B, 0x040C, 0x00AD, 0x040E, 0x040F,
    0x0410, 0x0411, 0x0412, 0x0413, 0x0414, 0x0415, 0x0416, 0x0417, 0x0418, 0x0419, 0x041A, 0x041B, 0x041C, 0x041D, 0x041E, 0x041F,
    0x0420, 0x0421, 0x0422, 0x0423, 0x0424, 0x0425, 0x0426, 0x0427, 0x0428, 0x0429, 0x042A, 0x042B, 0x042C, 0x042D, 0x042E, 0x042F,
    0x0430, 0x0431, 0x0432, 0x0433, 0x0434, 0x0435, 0x0436, 0x0437, 0x0438, 0x0439, 0x043A, 0x043B, 0x043C, 0x043D, 0x043E, 0x043F,
    0x0440, 0x0441, 0x0442, 0x0443, 0x0444, 0x0445, 0x0446, 0x0447, 0x0448, 0x0449, 0x044A, 0x044B, 0x044C, 0x044D, 0x044E, 0x044F,
    0x2116, 0x0451, 0x0452, 0x0453, 0x0454, 0x0455, 0x0456, 0x0457, 0x0458, 0x0459, 0x045A, 0x045B, 0x045C, 0x00A7, 0x045E, 0x045F
};

static const uint16_t* const encoding_tables[ENC_COUNT] = {
    [ENC_CP1251]        = cp1251_table,
    [ENC_ISO_8859_5]    = iso8859_5_table,
    [ENC_KOI8R]         = koi8r_table,
};

/* #define IS_SURROGATE(cp) ((cp) >= 0xD800 && (cp) <= 0xDFFF) */
bool is_surrogate(uint32_t cp) {
    return cp >= 0xD800 && cp <= 0xDFFF;
}

bool is_out_of_range(uint32_t cp) {
    return cp > 0x10FFFF;
}

int parse_encoding(const char *s, encoding_t *out) {
    if (!strcasecmp(s, "cp1251"))    { *out = ENC_CP1251;     return 0; }
    if (!strcasecmp(s, "iso8859_5")) { *out = ENC_ISO_8859_5; return 0; }
    if (!strcasecmp(s, "koi8r"))     { *out = ENC_KOI8R;      return 0; }
    return -1;
}

bool check_range(uint32_t code_point) {
    // перед кодированием UTF-8 необходимо проверять допустимость Code Point
    if (is_out_of_range(code_point)) { // диапазон не выше U+10FFFF
        printf("  out of range unicode code point U+%04X\n\n", code_point);
        return false;
    }
    // суррогаты (для 3-байтовых code point) U+D800–U+DFFF недопустимы
    if (is_surrogate(code_point)) {
        printf("  surrogate unicode code point U+%04X\n\n", code_point);
        return false;
    }

    return true;
}

bool get_unicode_code_point(unsigned char byte, encoding_t* encoding, uint32_t* unicode_code_point) {
    printf("byte: %u (0x%02X)\n", byte, byte); // 208 = D0 = 11010000

    uint8_t high = (byte & 0xF0) >> 4; // 0x0D = 1101 = D = 13
    uint8_t low  = byte & 0x0F;        // 0x00 = 0000 = 0 = 0
    printf("high half byte: %d\n", (high & 0x0F));
    printf("low half byte: %d\n", (low & 0xF0));

    uint32_t result = 0;
    if (byte < 0x80) {
        // Первые 128 значений (0x00–0x7F) соответствуют ASCII и не требуют отдельной
        // таблицы преобразования KOI8-R: они совпадают с Unicode для этих символов.
        result = byte;
    } else {
        int effective_row = high - rows; // -rows, поскольку строки таблицы соответствия начинаются не с 0 (ascii)
        int effective_col = low;

        int effective_pos = effective_row * cols + effective_col;
        if (effective_pos > 127) {
            printf("skip: %u, (0x04%x)", byte, byte);
            return false;
        } else {
            if (*encoding < ENC_CP1251 || *encoding > ENC_KOI8R) {
                fprintf(stderr, "error: -e requires a valid value\n");
            }
            const uint16_t* encoding_table = encoding_tables[*encoding];

            // Оставшиеся 128 значений (0x80–0xFF) требуют таблицы соответствий.
            result = encoding_table[effective_pos];
            printf("unicode code point U+%04X\n\n", result);
        }
    }

    if (!check_range(result)) {
        printf("skip: %u, (0x04%x)", byte, byte);
        return false;
    }

    *unicode_code_point = result;

    return true;
}

int to_utf8_converter(FILE* in, FILE* out, encoding_t enc) {

    unsigned char input_buffer[CHUNK_SIZE];         // Буфер на стеке: 4 кбайта.
    unsigned char output_buffer[CHUNK_SIZE * CONV_MAX_UTF8_PER_BYTE];  // Выходной буфер для 1-4 байтовых UTF-8 код-пойнтов

    size_t bytes_read = 0; // fread возвращает количество успешно прочитанных элементов.
    while ((bytes_read = fread(input_buffer, 1, sizeof(input_buffer), in)) > 0) {
        int output_buffer_pos = 0;
        /* Снимок состояния сразу после чтения, до любой другой работы */
        bool short_read  = bytes_read < sizeof(input_buffer);
        bool read_failed = short_read && ferror(in); // короткое чтение по причине ошибки
        int  read_errno  = read_failed ? errno : 0;

        // обрабатываем прочитанное
        for (size_t i = 0; i < bytes_read; ++i) {
            unsigned char current_byte = input_buffer[i];
            uint32_t unicode_code_point = 0;
            if (!get_unicode_code_point(current_byte, &enc, &unicode_code_point)) {
                continue; // нужна явная политика: пропустить, заменить на U+FFFD или завершиться с ошибкой
            } else if (unicode_code_point == UNMAPPED) {
                #if POLICY_REPLACE
                    unicode_code_point = 0xFFFD; /* подстановка символа замены */
                #else
                    return false;                /* ошибка данных */
                #endif
            }
            
            unsigned char byte = current_byte;
            if (unicode_code_point <= 0x7F) {
                output_buffer[output_buffer_pos++] = current_byte;
            } else if (unicode_code_point <= 0x7FF) {
                byte = 0xC0 | (unicode_code_point >> 6);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | (unicode_code_point & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
            } else if (unicode_code_point <= 0xFFFF) {
                byte = 0xE0 | (unicode_code_point >> 12);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | ((unicode_code_point >> 6) & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | (unicode_code_point & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
            } else if (unicode_code_point <= 0x10FFFF) {
                byte = 0xE0 | (unicode_code_point >> 18);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | ((unicode_code_point >> 12) & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | ((unicode_code_point >> 6) & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
                byte = 0x80 | (unicode_code_point & 0x3F);
                output_buffer[output_buffer_pos++] = byte;
            }
        }

        if (fwrite(output_buffer, 1, output_buffer_pos, out) != (size_t)output_buffer_pos) {
            report("fwrite", errno);
            return -1;
        }

        if (read_failed) {
            report("fread", read_errno);
            return -1;
        }

        if (short_read) {
            break; /* EOF (ferror уже исключён) */
        }
    }

    if (!feof(in)) { /* short_read без ferror и feof - не должно случаться */
        fprintf(stderr, "internal error: short read without EOF/error\n");
        return -1;
    }

    return 0;
}