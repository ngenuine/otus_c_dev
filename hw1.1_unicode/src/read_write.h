#ifndef READ_WRITE_H
#define READ_WRITE_H

#include <stdio.h>

enum {
    CHUNK_SIZE = 64 * 1024
};

typedef struct {
    FILE* in;
    FILE* out;
} files_t;

int open_files(const char* infile, const char* outfile, files_t* files);

void report(const char *what, int err);

int close_files(files_t files);

#endif