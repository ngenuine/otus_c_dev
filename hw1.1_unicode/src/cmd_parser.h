#ifndef CMD_PARSE_H
#define CMD_PARSE_H

#include "unicode_converter.h"

typedef struct {
    const char* infile;
    const char* outfile;
    encoding_t encoding;
} parse_result_t;

void usage(const char *prog);
int parse_cmd_line(int argc, char *argv[], parse_result_t* result);

#endif