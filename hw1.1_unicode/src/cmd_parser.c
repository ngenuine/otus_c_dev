#include "cmd_parser.h"
#include "unicode_converter.h"

#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>   /* strcasecmp — POSIX */
#include <stdlib.h>

void usage(const char *prog) {
    fprintf(stderr,
        "Usage: %s -e ENC [OPTIONS] [INPUT]\n"
        "Convert INPUT from a legacy Cyrillic encoding to UTF-8.\n\n"
        "Options:\n"
        "  INPUT                 Input file (default: stdin; '-' = stdin)."
        "  -e, --encoding NAME   Input encoding (required).\n"
        "                        One of: cp1251, iso-8859-5, koi8r.\n"
        "  -o, --output FILE     Output file (default: stdout; '-' = stdout).\n"
        "  --                    Not supported; files starting with - must be given as ./-name\n"
        "  -h, --help            Show this help and exit.\n",
        prog);
}

int parse_cmd_line(int argc, char *argv[], parse_result_t* result) {

    result->infile = NULL;
    result->outfile = NULL;

    encoding_t enc = ENC_CP1251;
    const char *infile = NULL;
    const char *outfile = NULL;

    bool encoding_assigned = false;
    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];

        if (!strcmp(a, "-h") || !strcmp(a, "--help")) {
            usage(argv[0]);
            return 0;
        } else if (!strcmp(a, "-e") || !strcmp(a, "--encoding")) {
            if (++i >= argc) { fprintf(stderr, "error: -e requires a value\n"); return 2; }
            if (parse_encoding(argv[i], &enc) != 0) {
                fprintf(stderr, "error: unknown encoding '%s'\n", argv[i]);
                return 2;
            }
            encoding_assigned = true;
        } else if (!strcmp(a, "-o") || !strcmp(a, "--output")) {
            if (++i >= argc) { fprintf(stderr, "error: -o requires a value\n"); return 2; }
            outfile = argv[i]; // - после -o — писать в stdout
        } else if (a[0] == '-' && a[1] != '\0') { // a[0] == '-' && a[1] == '\0' — одиночный дефис
            fprintf(stderr, "error: unknown option '%s'\n", a);
            return 2;
            // POSIX Utility Syntax Guidelines (Guideline 13)
            // Если программа ожидает входной файл, '-' означает stdin (стандартный ввод)
            //   tar -xzf -: извлекает архив, который читается из stdin
            //   cat -     : читает из stdin и выводит в stdout (эквивалентно cat /dev/stdin)
            // Если программа ожидает выходной файл, '-' означает stdout (стандартный вывод).
            //   wget -O - <URL>: -O задаёт выходной файл. '-' здесь означает писать в stdout

            // myprog - -o - — конвейер, поэтому возможно: cat in.txt | myprog - -o - > out.txt
        } else { // - в позиции infile — читать из stdin
            if (infile) {
                fprintf(stderr, "error: unexpected argument '%s'\n", a);
                return 2;
            }

            infile = a; // первый не-опционный токен становится infile
        }
    }

    if (!encoding_assigned) {
        fprintf(stderr, "error: encoding is required\n");
        return 2;
    }

    if ((infile && outfile)
        && strcmp(infile, outfile) == 0
        && strcmp(infile, "-") != 0) { // Защита от открытия одного и того же файла и на чтение, и на запись
        fprintf(stderr, "error: input and output are the same file: %s\n", infile);
        return 2;
        // Соглашение: 2 — ошибка аргументов, 1 — ошибка I/O
        // 2 — это ошибка использования (пользователь неверно вызвал программу),
        // 1 — это ошибка выполнения (не открылся файл, упало чтение).

        // Если нужна полная защита, есть два пути:
        // stat обоих путей и сравнение st_ino + st_dev. Совпали — тот же файл (учитывает ./, симлинки, хардлинки, регистр, если ФС так устроена). Не открывайте out, пока не убедились. Минус: stat может не сработать для - (поток), и нужна отдельная ветка; для несуществующего outfile stat вернёт ошибку — это нормально, файла ещё нет, усечения не будет.
        // Писать во временный файл + rename в конце. fopen(tmp, "wb"), работа, fclose(tmp), rename(tmp, outfile). rename атомарен, исходный outfile не тронут, пока новый не готов. Защищает от всех алиасов и заодно от падения посреди записи (старый файл остаётся целым). Дороже по коду, но это правильное решение для утилиты, которая может затереть данные.
    }
    
    if (!infile) infile = "-";
    if (!outfile) outfile = "-";

    result->encoding = enc;
    result->infile = infile;
    result->outfile = outfile;

    return 0;
}