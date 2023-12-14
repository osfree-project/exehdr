/****************************************************************************
 *
 *  lxmisc.h -- LX structures for exehdr
 *
 *  ========================================================================
 *
 *    Version 1.0       Michael K Greene <mikeos2@gmail.com>
 *                      November 2023
 *
 *  ========================================================================
 *
 *  Description: Header containing LX file format structures
 *
 *  ========================================================================
 *
 *   This program is free software; you can redistribute it and/or modify
 *   it under the terms of the GNU General Public License as published by
 *   the Free Software Foundation; either version 2 of the License, or
 *   (at your option) any later version.
 *
 *   This program is distributed in the hope that it will be useful,
 *   but WITHOUT ANY WARRANTY; without even the implied warranty of
 *   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 *   GNU General Public License for more details.
 *
 *   You should have received a copy of the GNU General Public License
 *   along with this program; if not, write to the Free Software
 *   Foundation, Inc., 675 Mass Ave, Cambridge, MA 02139, USA.
 *
 ***************************************************************************/

#ifndef LXMISC_H
#define LXMISC_H

#include <stdlib.h>

// So I guess there is a conflict between flag names between 286 version
// and non-exe defines, so just in case make both available
#ifndef OBJEXEC
#define OBJDISCARD 0x0010L /* Object is Discardable */
#define OBJSHARED 0x0020L  /* Object is Shared */
#define OBJPRELOAD 0x0040L /* Object has preload pages  */
#define OBJEXEC 0x0004L    /* Executable Object */
#define OBJCONFORM 0x4000L /* Object is conforming for code (80x86 specific)  */
#else
#define NSDISCARD 0x0010L /* Object is Discardable */
#define NSMOVE NSDISCARD  /* Moveable object is for sure Discardable */
#define NSSHARED 0x0020L  /* Object is Shared */
#define NSPRELOAD 0x0040L /* Object has preload pages  */
#define NSEXRD 0x0004L    /* Executable Object */
#define NSCONFORM 0x4000L /* Object is conforming for code (80x86 specific)  */
#endif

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

// Fixup Record Table defines
#ifndef NRSTYP
#define NRSTYP          0x0f            /* Source type mask */
#define NRSBYT          0x00            /* lo byte (8-bits)*/
#define NRSSEG          0x02            /* 16-bit segment (16-bits) */
#define NRSPTR          0x03            /* 16:16 pointer (32-bits) */
#define NRSOFF          0x05            /* 16-bit offset (16-bits) */
#define NRPTR48         0x06            /* 16:32 pointer (48-bits) */
#define NROFF32         0x07            /* 32-bit offset (32-bits) */
#define NRSOFF32        0x08            /* 32-bit self-relative offset (32-bits) */
#endif

#ifndef NRRTYP
#define NRRTYP 0x03   /* Reference type mask */
#define NRRINT 0x00   /* Internal reference */
#define NRRORD 0x01   /* Import by ordinal */
#define NRRNAM 0x02   /* Import by name */
#define NRADD 0x04    /* Additive fixup */
#define NRICHAIN 0x08 /* Internal Chaining Fixup */
#endif
// End - Fixup Record Table defines

struct IMPORTMODS
{
    struct IMPORTMODS *importnext;
    uint8_t recnum;       // This defines the length of the string in bytes.
    char importname[255]; // The length of each ascii name string is limited to 255 characters
};

struct LXOBJECTS
{
    struct LXOBJECTS *nextobject; // pointer to next struct
    uint32_t o32_size;            // virtual size
    uint32_t o32_base;            // virtual address
    uint32_t o32_flags;           // flags
    uint32_t o32_pagemap;         // map index - index into map table
    uint32_t o32_mapsize;         // map size - number of map records
    uint32_t o32_reserved;        // reserved
};

struct LXOBJPAGE
{
    uint16_t o32_objpageindex;     // record number
    uint32_t o32_pagedataoffset;   // file offset of page
    uint32_t o32_physicaladdress;  //
    uint16_t o32_pagesize;         // # bytes of page data
    uint16_t o32_pageflags;        // Per-Page attributes
    struct LXOBJPAGE *nextobjpage; // pointer to next struct
};

struct bundlehdr
{
    unsigned char b32_cnt;  /* Number of entries in this bundle */
    unsigned char b32_type; /* Bundle type */
};

struct ENTRYLIST
{
    struct ENTRYLIST *nextentry; // pointer to next
    uint16_t ordinal;            // ordinal number
    uint16_t object;             // store object with each entry
    uint8_t type;                // entry type
    uint8_t flags;               // entry flags
    uint32_t offset;             // use for 16 and 32 - call gate hi
    uint16_t fwmodord;           // only used for forwarder
};

// Resident and Non-Resident Name Tables structure
// and defines
#define RESENTRY 0x00  // Entry from resident table
#define NRESENTRY 0x01 // Entry from non-resident table

struct RESTABLE
{
    struct RESTABLE *nextrestab;
    struct RESTABLE *priorrestab;
    char resname[256];
    uint16_t ordinal;
    uint16_t type;
    struct ENTRYLIST *entryinfo;
};

// Header of message file
typedef struct _LXHDRINFO
{
    char infile[CCHMAXPATH];
    uint32_t exthdroffset; // location of LX header from file start

    uint8_t magic[2];              // Magic number E32_MAGIC
    uint8_t border;                // The byte ordering for the .EXE
    uint8_t worder;                // The word ordering for the .EXE
    uint32_t level;                // The EXE format level for now = 0
    uint16_t cpu;                  // The CPU type
    uint16_t os;                   // The OS type
    uint32_t ver;                  // Module version
    uint32_t mflags;               // Module flags
    uint32_t mpages;               // Module # pages
    uint8_t moduletype;            // MFlags-Module
    uint8_t pmcompat;              // MFlags : PMtype
    uint8_t noextfix;              // MFlags : NO External Fixups in .EXE
    uint8_t nointfix;              // MFlags : NO Internal Fixups in .EXE
    uint8_t sysdll;                // MFlags : System DLL, Internal Fixups discarded
    uint8_t procinit;              // MFlags : Per-Process Library Initialization
    uint8_t procterm;              // MFlags : Per-Process Library Termination
    uint8_t noload;                // MFlags : Module not Loadable
    uint8_t mpunsafe;              // MFlags : Not safe multi processor
    uint32_t startobj;             // Object # for instruction pointer
    uint32_t eip;                  // Extended instruction pointer
    uint32_t stackobj;             // Object # for stack pointer
    uint32_t esp;                  // Extended stack pointer
    uint32_t pagesize;             // .EXE page size
    uint32_t pageshift;            // Page alignment shift in .EXE
    uint32_t ldrsize;              // Loader section size
    uint32_t ldrsum;               // Loader section checksum
    uint32_t objtab;               // Object table offset
    uint32_t objcnt;               // Number of objects in module
    uint32_t objtabpos;            // actual fseek position
    uint32_t objtabsize;           // * calculated resorce block size
    struct LXOBJECTS *objrec;      // processed object linked list
    uint32_t objmap;               // Object page map offset
    uint32_t objmapcnt;            // * calculated obj page count
    uint32_t objmappos;            // * actual map offset ref file start
    uint32_t objmapsize;           // * calculated obj page size
    struct LXOBJPAGE *objpagrec;   // processed object linked list
    uint32_t rsrctab;              // Offset of Resource Table
    uint32_t rsrccnt;              // Number of resource entries
    uint32_t rsrcpos;              // * actual resource offset ref file start
    uint32_t rsrcsize;             // * calculated resorce block size
    uint32_t restab;               // Offset of resident name table
    uint32_t residentpos;          // * actual resident offset ref file start
    uint32_t ressize;              // * calculated resident block size
    uint32_t enttab;               // Offset of Entry Table
    uint32_t entrytabpos;          // * actual entry tab offset ref file start
    uint32_t entsize;              // calculated table size
    struct ENTRYLIST *entrylist;   // processed entry linked list
    uint32_t dirtab;               // Offset of Module Directive Table
    uint32_t dirpos;               // * actual directives offset ref file start
    uint32_t dircnt;               // Number of module directives
    uint32_t dirsize;              // * calculated mod dir block size
    uint32_t pagesum;              // Offset of Per-Page Checksum Table
    uint32_t pagesumpos;           // * actual pagesum offset ref file start
    uint32_t fixupsize;            // Fixup section size
    uint32_t fixupsum;             // Fixup section checksum
    uint32_t fpagetab;             // Offset of Fixup Page Table
    uint32_t fpagetabpos;          // * actual fpagetab offset ref file start
    uint32_t fpagetabsize;         // * calculated fpagetab block size
    uint32_t frectab;              // Offset of Fixup Record Table
    uint32_t frectabpos;           // * actual frectab offset ref file start
    uint32_t frectabsize;          // * calculated frectab block size
    uint32_t impmod;               // Offset of Import Module Name Table
    uint32_t impmodcnt;            // Number of entries in Import Module Name Table
    uint32_t importpos;            // * actual impmod offset ref file start
    uint32_t importcount;          //
    uint32_t importsize;           // * calculated impmod block size
    struct IMPORTMODS *importlist; // processed imports linked list
    uint32_t impproc;              // Offset of Import Procedure Name Table
    uint32_t impprocpos;           // * actual impproc offset ref file start
    uint32_t impprocsize;          // * calculated impproc block size
    uint32_t datapage;             // Offset of Enumerated Data Pages
    uint32_t preload;              // Number of preload pages
    uint32_t itermap;              // Object iterated data map offset
    uint32_t nrestab;              // Offset of Non-resident Names Table
    uint32_t cbnrestab;            // Size of Non-resident Name Table
    uint32_t restabcount;          // number of resident entries
    uint32_t nressum;              // Non-resident Name Table Checksum
    uint32_t nrestabcount;         // number of non-resident entries
    uint32_t restabrecs;           // keep track of num res tab records - easier for me
    uint32_t nrestabsize;          // non res tab size
    struct RESTABLE *restable;     // processed res/non-res linked list

    // Resident and Non-Resident Name Tables
    char desc1[256]; // this will be the module name
    char desc2[256]; // this will be the description if exists

    uint32_t nrestabcksum; // seems always 0 - might save for check

    uint32_t autodata;    // Object # for automatic data object
    uint32_t debuginfo;   // Offset of the debugging information
    uint32_t debuglen;    // The length of the debugging info. in bytes
    uint32_t instpreload; // Number of instance pages in preload section
    uint32_t instdemand;  // Number of instance pages in demand load section
    uint32_t heapsize;    // Size of heap - for 16-bit apps
    uint32_t stacksize;   // Size of stack

    // 20 bytes that I have not observed being used,
    // might be a good place to pass stuff so save it
    uint8_t res3[E32RESBYTES3];

} LXHDRINFO;

#endif
