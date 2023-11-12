
// This displays a raw dump of a LX header
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

// not correct in exe386.h and not defined in basedev.h
// bug report submitted 16 Sep 23
#ifndef DWORD
typedef unsigned long WORD;
typedef unsigned short DWORD;
#endif
#include "exe386.h"
#include "exemisc.h"
#include "exeerr.h"
#include "lxmisc.h"

void dumprawlx(EXEHDRINFO *exehdrinfo)
{
    /* Read in the LX header */

    // buffer to read in header memory block
    struct e32_exe *lxinfo = {0};

    char *lxheader = (char *)calloc(sizeof(struct e32_exe), sizeof(char));
    /*    if (lxheader == NULL)
        {
            exehdrmsg(MEMALLOCERR, 1, 1, __LINE__);
            exit(1);
        } */
    lxinfo = (struct e32_exe *)lxheader;

    // open input file
    FILE *fp = fopen(exehdrinfo->infile, "rb");
    // if (fp == NULL)
    //     return (1);

    // seek to LX header offset at start or extended
    fseek(fp, exehdrinfo->exthdroffset, SEEK_SET);

    // read in LX header
    fread(lxinfo, sizeof(char), sizeof(struct e32_exe), fp);

    fclose(fp);

    /* Display header values */

    printf("\nRaw LX Header Dump:\n");
    printf("Signature word (e32_magic)                       %c %c\n", lxinfo->e32_magic[0], lxinfo->e32_magic[1]);
    printf("Byte Ordering (e32_border)                       %#02lx\n", lxinfo->e32_border);
    printf("Word Ordering (e32_worder)                       %#02lx\n", lxinfo->e32_worder);
    printf("EXE format level (e32_level)                     %#010lx\n", lxinfo->e32_level);
    printf("Module CPU Type (e32_cpu)                        %#06lx\n", lxinfo->e32_cpu);
    printf("Module OS Type (e32_os)                          %#06X\n", lxinfo->e32_os);
    printf("Module version (e32_ver)                         %#010lx\n", lxinfo->e32_ver);
    printf("Module flags (e32_mflags)                        %#010lx\n", lxinfo->e32_mflags);
    printf("Module number of pages (e32_mpages)              %#010lx (%lu)\n",
           lxinfo->e32_mpages, lxinfo->e32_mpages);
    printf("Object # for instruction pointer(e32_startobj)   %#010lx\n", lxinfo->e32_startobj);
    printf("Extended instruction pointer (e32_eip            %#010lx\n", lxinfo->e32_eip);
    printf("Object # for stack pointer (e32_stackobj         %#010lx\n", lxinfo->e32_stackobj);
    printf("Extended stack pointer (e32_esp)                 %#010lx\n", lxinfo->e32_esp);
    printf("EXE page size (e32_pagesize)                     %#010lx (%lu)\n",
           lxinfo->e32_pagesize, lxinfo->e32_pagesize);
    printf("Page alignment shift in .EXE (e32_pageshift)     %#010lx\n", lxinfo->e32_pageshift);
    printf("Fixup section size (e32_fixupsize)               %#010lx (%lu)\n",
           lxinfo->e32_fixupsize, lxinfo->e32_fixupsize);
    if (lxinfo->e32_fixupsum)
        printf("Fixup section checksum (e32_fixupsum)            %#010lx\n", lxinfo->e32_fixupsum);
    else
        printf("Fixup section checksum (e32_fixupsum)            No checksum\n");
    printf("Loader section size (e32_ldrsize)                %#010lx (%lu)\n",
           lxinfo->e32_ldrsize, lxinfo->e32_ldrsize);
    if (lxinfo->e32_ldrsum)
        printf("Loader section checksum (e32_ldrsum)             %#010lx\n", lxinfo->e32_ldrsum);
    else
        printf("Loader section checksum (e32_ldrsum)             No checksum\n");
    printf("Object table offset (e32_objtab)                 %#010lx\n", lxinfo->e32_objtab);
    printf("Number of objects in module (e32_objcnt)         %#010lx\n", lxinfo->e32_objcnt);
    printf("Object page map offset (e32_objmap)              %#010lx\n", lxinfo->e32_objmap);
    printf("Object iterated data map offset (e32_itermap)    %#010lx\n", lxinfo->e32_itermap);
    printf("Offset of Resource Table (e32_rsrctab)           %#010lx\n", lxinfo->e32_rsrctab);
    printf("Number of resource entries (e32_rsrccnt)         %#010lx\n", lxinfo->e32_rsrccnt);
    printf("Offset of resident name table (e32_restab)       %#010lx\n", lxinfo->e32_restab);
    printf("Offset of Entry Table (e32_enttab)               %#010lx (actual offset %#010lx)\n",
           lxinfo->e32_enttab, lxinfo->e32_enttab + exehdrinfo->exthdroffset);
    printf("Offset of Module Directive Table (e32_dirtab)    %#010lx\n", lxinfo->e32_dirtab);
    printf("Number of module directives (e32_dircnt)         %#010lx\n", lxinfo->e32_dircnt);
    printf("Offset of Fixup Page Table (e32_fpagetab)        %#010lx\n", lxinfo->e32_fpagetab);
    printf("Offset of Fixup Record Table (e32_frectab)       %#010lx\n", lxinfo->e32_frectab);
    printf("Offset of Import Module Name Table (e32_impmod)  %#010lx\n", lxinfo->e32_impmod);
    printf("Import Module Name Table Count (e32_impmodcnt)   %#010lx\n", lxinfo->e32_impmodcnt);
    printf("Offset Import Procedure Name Table (e32_impproc) %#010lx\n", lxinfo->e32_impproc);
    printf("Offset of Per-Page Checksum Table (e32_pagesum)  %#010lx\n", lxinfo->e32_pagesum);
    printf("Offset of Enumerated Data Pages (e32_datapage)   %#010lx\n", lxinfo->e32_datapage);
    printf("Number of preload pages (e32_preload)            %#010lx\n", lxinfo->e32_preload);
    printf("Offset of Non-resident Names Table (e32_nrestab) %#010lx\n", lxinfo->e32_nrestab);
    printf("Size of Non-resident Name Table (e32_cbnrestab)  %#010lx\n", lxinfo->e32_cbnrestab);
    if (lxinfo->e32_nressum)
        printf("Non-resident Name Table Checksum (e32_nressum)   %#010lx\n", lxinfo->e32_nressum);
    else
        printf("Non-resident Name Table Checksum (e32_nressum)   No checksum\n");
    printf("Object # automatic data object (e32_autodata)    %#010lx (16-bit use only)\n", lxinfo->e32_autodata);
    printf("Offset of debugging information (e32_debuginfo)  %#010lx\n", lxinfo->e32_debuginfo);
    printf("The length debugging info (bytes) (e32_debuglen) %#010lx\n", lxinfo->e32_debuglen);
    printf("EXE instance pages in preload (e32_instpreload)  %#010lx\n", lxinfo->e32_instpreload);
    printf("EXE instance pages in demand (e32_instdemand)    %#010lx\n", lxinfo->e32_instdemand);
    printf("Size of heap - for 16-bit apps (e32_heapsize)    %#010lx (16-bit use only)\n", lxinfo->e32_heapsize);
    printf("Size of stack (e32_stacksize)                    %#010lx\n", lxinfo->e32_stacksize);

    // need to do mem cleanup
    free(lxheader);
}
