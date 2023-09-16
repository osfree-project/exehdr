

#ifndef MKMSGF_H
#define MKMSGF_H

// #include <stdint.h>

// Header of message file
typedef struct _EXEHDRINFO
{
    // mkmsgd options
    char infile[CCHMAXPATH]; // input filename
    char indrive[_MAX_DRIVE];
    char indir[_MAX_DIR];
    char infname[_MAX_FNAME];
    char inext[_MAX_EXT];
    char outfile[CCHMAXPATH]; // output filename

} EXEHDRINFO;

#endif
