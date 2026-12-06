#include "read_write.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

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

void report(const char *what, int err)
{
    /* err передаём явно: к моменту вызова errno мог измениться */
    fprintf(stderr, "%s: %s\n", what, strerror(err));
}

int close_files(files_t files) {
    int rc = 0;

    if (files.in != stdin && fclose(files.in) == EOF) {
        report("fclose(in)", errno);
        rc = -1;
    }
    /* Для stdout не закрываем, но flush обязателен и проверяется */
    if (files.out == stdout) {
        if (fflush(files.out) == EOF) {
            report("fflush(stdout)", errno);
            rc = -1;
        }
    } else if (fclose(files.out) == EOF) {
        report("fclose(out)", errno);   /* сюда приходят отложенные ошибки записи */
        rc = -1;
    }
    return rc;
}