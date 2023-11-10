

#ifndef EXEMISC_H
#define EXEMISC_H

// #include <stdint.h>

// Some reading suggests might be ZM rather than MZ
// I assume these might be ine offs?
// magic ID value backwards

#define MZHDRID 0x5A4D // MZ
#define ZMHDRID 0x4D5A // ZM
#define LXHDRID 0x584C // "LX" indicates IBM OS/2 16/32-bit Linear eXecutable Module Format
#define NEHDRID 0x454E // "NE" indicates the image is a 16-bit Windows executable
#define PEHDRID 0x4550 // "PE" followed by two zero bytes if the image is a PE32 or PE32+ (PE64)
#define LEHDRID 0x454C // "LE" indicates the image is a 16-bit Virtual Device Driver (VXD)
#define ELHDRID 0x457F // ELF executables start with the byte 7F followed by "ELF" (7F 45 4C 46).

#define UKHEADER 0 // No extendend header
#define MZHEADER 1 // MZ header or MZ stub (16 bit)
#define LXHEADER 2 // LX header (16/32 bit)
#define NEHEADER 3 // NE header (16 bit) really, ADD files have NE in main magic num
#define PEHEADER 4 // PE header (32/64 bit)
#define LEHEADER 5 // LE header (16 bit)?
#define ELHEADER 6 // ELF header (32/64 bit)

// from newexe.h
// #define ERES1WDS 0x0004
#define ERES2WDS 0x000A

struct exe_hdr // DOS 1, 2, 3 .EXE header
{
    unsigned short e_magic;    // 00 Magic number
    unsigned short e_cblp;     // 02 Bytes on last page of file
    unsigned short e_cp;       // 04 Pages in file
    unsigned short e_crlc;     // 06 Relocations
    unsigned short e_cparhdr;  // 08 Size of header in paragraphs
    unsigned short e_minalloc; // 0A Minimum extra paragraphs needed
    unsigned short e_maxalloc; // 0C Maximum extra paragraphs needed
    unsigned short e_ss;       // 0E Initial (relative) SS value
    unsigned short e_sp;       // 10 Initial SP value
    unsigned short e_csum;     // 12 Checksum
    unsigned short e_ip;       // 14 Initial IP value
    unsigned short e_cs;       // 16 Initial (relative) CS value
    unsigned short e_lfarlc;   // 18 File address of relocation table
    unsigned short e_ovno;     // 1A Overlay number
    unsigned long e_sym_tab;   // 1C offset of symbol table file
    // old MZ header ends - following added for PE ->
    // https://wiki.osdev.org/MZ
    unsigned short e_flags;          // 20 old exe header flags
    unsigned short e_res;            // 22 RESERVED WORDS
    unsigned short e_oemid;          // 24 OEM identifier (for e_oeminfo)
    unsigned short e_oeminfo;        // 26 OEM information; e_oemid specific
    unsigned short e_res2[ERES2WDS]; // 28 RESERVED WORDS
    long e_lfanew;                   // 3C File address of header (LX/PE ...)
};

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

    uint8_t verbose; // verbose flag
    uint8_t dumpraw;

    uint8_t MZHeader; // DOS file or DOS2 Stub present
    uint8_t MZOnly;   // DOS file, no extended
    uint8_t LXOnly;   // LX without stub
    uint8_t NEOnly;   // NE without stub

    uint8_t hdrexttype; // type of extended header
    uint32_t exthdroffset;
    unsigned short e_lfarlc;

    // LX stuff
    // uint8_t ostype;     // OS type
    // uint8_t cpureq;     // CPU type
    // uint8_t moduletype; // MFlags-Module
    // uint8_t pmcompat;   // MFlags : PMtype
    // uint8_t noextfix;   // MFlags :
    // uint8_t nointfix;   // MFlags :
    // uint8_t sysdll;     // MFlags :
    // uint8_t procinit;   // MFlags :
    // uint8_t procterm;   // MFlags :
    // uint8_t noload;     // MFlags :
    // uint8_t mpunsafe;   // MFlags :
    // uint32_t mpages;    // Module # pages
    // uint32_t startobj;  // Object # for instruction pointer
    // uint32_t eip;       // Extended instruction pointer
    // uint32_t stackobj;  // Object # for stack pointer
    // uint32_t esp;       // Extended stack pointer
    // uint32_t stacksize; // 
    // uint32_t autodata;

} EXEHDRINFO;

#endif
