#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>

#include "cmd_parser.h"
#include "read_write.h"
#include "unicode_converter.h"

int main(int argc, char *argv[])
{
    parse_result_t cmd;
    int parse_rc = parse_cmd_line(argc, argv, &cmd);
    if (cmd.infile == NULL || cmd.outfile == NULL || parse_rc > 0) {
        return parse_rc;
    }

    files_t files;
    if (!open_files(cmd.infile, cmd.outfile, &files)) {
        return EXIT_FAILURE;
    }

    FILE* in = files.in;
    FILE* out = files.out;

    int rc = EXIT_SUCCESS;
    if (to_utf8_converter(in, out, cmd.encoding) != 0) rc = EXIT_FAILURE;
    if (close_files(files) != 0)                       rc = EXIT_FAILURE;

    return rc;
}

/*
 * KOI8-R (Russian)
 *
 * Lookup table:
 *   - Row    = high 4 bits of the byte.
 *   - Column = low 4 bits of the byte.
 *   - Cell   = Unicode code point of the corresponding character.
 *
 * Examples:
 *   0x80 -> U+2500  (─)
 *   0x8A -> U+253C  (┼)
 *   0xC0 -> U+044E  (ю)
 *   0xE1 -> U+0410  (А)
 *
 * To find a character:
 *   1. Split the byte into two hexadecimal digits.
 *   2. Use the first digit to select the row.
 *   3. Use the second digit to select the column.
 *
 * Example: byte 0xC4
 *   Row    = C
 *   Column = 4
 *   Result = U+0434 (д)
 *
 *          .0      .1      .2      .3      .4      .5      .6      .7      .8      .9      .A        .B      .C      .D      .E      .F
 * 0 - 7    ascii---------------------------------------------------------------------------------------------------------------------table
 * 8.       ─ 2500  │ 2502  ┌ 250C  ┐ 2510  └ 2514  ┘ 2518  ├ 251C  ┤ 2524  ┬ 252C  ┴ 2534  ┼ 253C    ▀ 2580  ▄ 2584  █ 2588  ▌ 258C  ▐ 2590
 * 9.       ░ 2591  ▒ 2592  ▓ 2593  ⌠ 2320  ■ 25A0  ∙ 2219  √ 221A  ≈ 2248  ≤ 2264  ≥ 2265  NBSP 00A0 ⌡ 2321  ° 00B0  ² 00B2  · 00B7  ÷ 00F7
 * A.       ═ 2550  ║ 2551  ╒ 2552  ё 0451  ╓ 2553  ╔ 2554  ╕ 2555  ╖ 2556  ╗ 2557  ╘ 2558  ╙ 2559    ╚ 255A  ╛ 255B  ╜ 255C  ╝ 255D  ╞ 255E
 * B.       ╟ 255F  ╠ 2560  ╡ 2561  Ё 0401  ╢ 2562  ╣ 2563  ╤ 2564  ╥ 2565  ╦ 2566  ╧ 2567  ╨ 2568    ╩ 2569  ╪ 256A  ╫ 256B  ╬ 256C  © 00A9
 * C.       ю 044E  а 0430  б 0431  ц 0446  д 0434  е 0435  ф 0444  г 0433  х 0445  и 0438  й 0439    к 043A  л 043B  м 043C  н 043D  о 043E
 * D.       п 043F  я 044F  р 0440  с 0441  т 0442  у 0443  ж 0436  в 0432  ь 044C  ы 044B  з 0437    ш 0448  э 044D  щ 0449  ч 0447  ъ 044A
 * E.       Ю 042E  А 0410  Б 0411  Ц 0426  Д 0414  Е 0415  Ф 0424  Г 0413  Х 0425  И 0418  Й 0419    К 041A  Л 041B  М 041C  Н 041D  О 041E
 * F.       П 041F  Я 042F  Р 0420  С 0421  Т 0422  У 0423  Ж 0416  В 0412  Ь 042C  Ы 042B  З 0417    Ш 0428  Э 042D  Щ 0429  Ч 0427  Ъ 042A
 */