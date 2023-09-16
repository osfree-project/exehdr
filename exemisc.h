

#ifndef EXEMISC_H
#define EXEMISC_H

// #include <stdint.h>


// Some reading suggests might be ZM rather than MZ
// I assume these might be ine offs? 
// magic ID value backwards

#define MZHDRID1    EMAGIC
#define MZHDRID2    0x4D5A
#define NEHDRID     NEMAGIC// "NE" indicates the image is a 16-bit Windows executable

#define LXHDRID     E32MAGIC
         

#define UKHEADER    0
#define MZHEADER    1
#define LXHEADER    2
#define NEHEADER    3
#define PEHEADER    4
#define LEHEADER    5


// "PE" followed by two zero bytes if the image is a PE32 or PE32+ (PE64) 
//    and is further determined by the "magic" in the NT Optional Header

// "LE" indicates the image is a 16-bit Virtual Device Driver (VXD)
// "LX" indicates IBM OS/2 16/32-bit Linear eXecutable Module Format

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


    uint8_t MZHeader; // DOS file or DOS2 Stub

} EXEHDRINFO;

#endif
