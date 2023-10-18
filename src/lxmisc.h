#ifndef LXMISC_H
#define LXMISC_H

#include <stdlib.h>

/*
 *  Format of E32_MFLAGS(x):
 *
 *
 *  17 16 15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
 *  --------  R  |  R  R  R --- R R | | | | R R
 *     |         |           |      | | | +------- Per-Process Library Initialization
 *     |         |           |      | | +--------- SystemDLL (internal fixups discarded)
 *     |         |           |      | +----------- No Internal Fixups for Module in .EXE
 *     |         |           |      +------------- No External Fixups for Module in .EXE
 *     |         |           |
 *     |         |           +-------------------- PM Flags - see below
 *     |         |
 *     |         +-------------------------------- Module not Loadable
 *     +------------------------------------------ MFlags - see below
 *
 *  31 30 29 28 27 26 25 24 23 22 21 20 19 18
 *   U  |  U  U  U  U  U  U  U  U  U  U  |  R
 *      |                                +------- MP-unsafe
 *      +---------------------------------------- Per-process Library Termination
 *
 *   R - Reserved
 *   U - Unknown
 *
 * MFlages
 * Module mask	0x38000	15,16,17
 *
 *                              15  16  17
 * 0x00000       0	EXE	        0	0	0	Program module (EXE).
 * 0x08000	    1	DLL	        1	0	0	Library module (DLL).
 * 0x10000	    2	ProtDLL1    0	1	0	Protected memory library module.
 * 0x18000	    3	ProtDLL2	1	1	0	Protected memory library module.
 * 0x20000	    4	PDD	        0	0	1	Physical Device Driver module.
 * 0x28000	    5	VDD	        1	0	1	Virtual Device Driver module.
 * 0x30000	    6	DLD	        0	1	1	DLD module.
 * 0x38000	    7	Reserved	1	1	1	Reserved for system use.
 *
 */
// module types - left in reserve for context
#define LXEXE 0
#define LXDLL 1
#define LXPROT1 2
#define LXPROT2 3
#define LXPDD 4
#define LXVDD 5
#define LXDLD 6
// #define Reserved  7  mask 0x3800

/* PM Flags Bits 8 and 9
 *
 * PM settings	Bit     8	9
 * 0x00100	     0	    1	0	Incompatible with PM windowing
 * 0x00200	     1	    0	1	Compatible with PM windowing
 * 0x00300	     2	    1	1	Uses PM windowing API
 *
 */
#define PMNONE 1
#define PMCOMP 2
#define PMAPI 3

#define OS_UNKNOWN 0x0000 // Unknown (any "new-format" OS)
#define OS_IBMOS2 0x0001  // OS2
#define OS_WINDOWS 0x0002 // Windows
#define OS_DOS40X 0x0003  // DOS 4.x
#define OS_WIN386 0x0004  // Windows 386

#define E32MPUNSAFE 0x80000L // MP Unsafe
#define OBJMICRO 0x0800      // IBM Microkernel extension

struct IMPORTMODS
{
    struct IMPORTMODS *importnext;
    uint8_t recnum;       // This defines the length of the string in bytes.
    char importname[255]; // The length of each ascii name string is limited to 255 characters
};

struct LXOBJECTS
{
    struct LXOBJECTS *nextobject; // pointer to next struct
    unsigned long o32_size;       // virtual size
    unsigned long o32_base;       // virtual address
    unsigned long o32_flags;      // flags
    unsigned long o32_pagemap;    // map index
    unsigned long o32_mapsize;    // map size
    unsigned long o32_reserved;
};

struct RESTABLE {
    struct RESTABLE *nextrestab;
    char resname[256];
    uint16_t ordinal;
};

// https://www.hackerearth.com/practice/data-structures/linked-list/singly-linked-list/tutorial/

// Header of message file
typedef struct _LXHDRINFO
{
    uint32_t pagesize;
    uint32_t pageshift;
    uint32_t importpos;
    uint32_t importcount;
    uint32_t importsize;
    uint32_t objtabpos;
    uint32_t objtabcount;
    uint32_t objtabsize;
    uint32_t nrestabpos;
    uint32_t nrestabcount;

    // restable
    char desc[256];
    uint32_t restabsize;  // might delete
    uint32_t restabcksum; // seems always 0 - might save for check
    uint32_t restabrecs;  // keep track of num res tab records - easier for me
    struct RESTABLE *restable;


    uint32_t  autodata;

    uint32_t fixupsize;
    uint32_t fpagetab;
    uint32_t frectab;
    struct IMPORTMODS *importlist;
    struct LXOBJECTS *objrec;
} LXHDRINFO;

#endif
