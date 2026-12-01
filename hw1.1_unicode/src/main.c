#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include <stdbool.h>
#include <string.h>
#include <errno.h>

#include "cmd_parser.h"
#include "unicode_helpers.h"

typedef struct {
    FILE* in;
    FILE* out;
} files_t;

int open_files(const char* infile, const char* outfile, files_t* files) {
    // чтобы при !in не возвращать непроинициализированную структуру
    // после ошибок структура должна иметь определённое, заранее понятное состояние
    files->in = NULL;
    files->out = NULL;

    files->in = (!infile || strcmp(infile,  "-") == 0)
        ? stdin
        : fopen(infile,  "rb"); // rb: бинарный режим, без преобразования окончаний строк

    // сообщаем причину ошибки открытия файла
    if (!files->in) {
        perror(infile);
        return 0;
    }

    files->out = (!outfile || strcmp(outfile, "-") == 0)
        ? stdout
        : fopen(outfile, "wb"); // усекает или создает новый
    
    if (!files->out) {
        perror(outfile);
        if (files->in != stdin) fclose(files->in);
        
        files->in = NULL;
        return 0;
    }

    return 1;
}

int close_files(files_t files) {

}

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

    unsigned char buffer[1024];         // Буфер на стеке: 1024 байта.
    unsigned char output_buffer[1024];  // Выходной буфер

    size_t bytes_read;                  // fread возвращает количество успешно прочитанных элементов.

    int rc = 0;

    int current_output_pos = 0;
    for (;;) {
        bytes_read = fread(buffer, 1, sizeof(buffer), in);

        // TODO: read-write errors
        // int read_error = ferror(files.in);
        // int read_errno = errno;  // Сохраняем причину ошибки чтения.

        for (size_t i = 0; i < bytes_read; ++i) {
            unsigned char current_byte = buffer[i];
            uint32_t unicode_code_point = 0;
            if (!get_unicode_code_point(current_byte, &cmd.encoding, &unicode_code_point)) {
                continue;
            }
            
            current_output_pos = current_output_pos % sizeof(output_buffer);
            output_buffer[current_output_pos++] = current_byte;

            if (fwrite(buffer, 1, bytes_read, out) != bytes_read) {
                perror("fwrite");
                rc = 1;
                break;
            }

            // if (read_error) {
            //     fprintf(stderr, "read: %s\n", strerror(read_errno));
            //     rc = EXIT_FAILURE;
            // }
        }
    }

    close_files(files);
    if (ferror(in)) { perror("fread"); rc = 1; } /* ошибка чтения */
    else if (feof(in)) { /* нормальный конец файла, ничего не делаем */ }

    if (in != stdin && fclose(in) == EOF) {
        perror("fclose(in)");
        rc = 1;
    }

    if (out == stdout) {
        if (fflush(stdout) == EOF) { perror("fflush(stdout)"); rc = 1; }
    } else if (fclose(out) == EOF) {
        perror("fclose(out)");
        rc = 1;
    }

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