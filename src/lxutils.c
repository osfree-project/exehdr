#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>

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

void processlx(EXEHDRINFO *exehdrinfo);
int getlxinfo(LXHDRINFO *lxhdrinfo, struct e32_exe *lxinfo);

extern void displaylx(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);
extern void dumprawlx(EXEHDRINFO *exehdrinfo);
extern int exehdrmsg(unsigned long msgnum, int hdrdisp, int num_args, ...);

/*************************************************************************
 * Function:  processlx( )
 *
 *
 * Return:    returns error code or 0 for all good
 *************************************************************************/

void processlx(EXEHDRINFO *exehdrinfo)
{
    // display dumped raw header
    if (exehdrinfo->dumpraw)
    {
        dumprawlx(exehdrinfo);
        return;
    }

    // *******************************************************************
    // NOTE - once everything is loaded in LXHDRINFO, this needs to move
    // to get getlxinfo

    // buffer to read in header memory block
    struct e32_exe *lxinfo = {0};

    char *lxheader = (char *)calloc(sizeof(struct e32_exe), sizeof(char));
    if (lxheader == NULL)
    {
        exehdrmsg(MEMALLOCERR, 1, 1, __LINE__);
        exit(1);
    }
    lxinfo = (struct e32_exe *)lxheader;
    // *******************************************************************

    // structure to hold all the LX info
    LXHDRINFO lxhdrinfo = {0};

    // ** decouple from EXEHDRINFO stucture from getlxinfo **
    lxhdrinfo.exthdroffset = exehdrinfo->exthdroffset; // set location of LX header from start of file
    strcpy(lxhdrinfo.infile, exehdrinfo->infile);      // set inputfile
    getlxinfo(&lxhdrinfo, lxinfo);                     // read and process LX header info
    displaylx(&lxhdrinfo, exehdrinfo, lxinfo);         // display processed info or just raw header

    free(lxheader); // need to do mem cleanup

    // return (0);
}

/*************************************************************************
 * Function:  getlxinfo( )
 *
 * The is the main LX processing function.
 *
 * So my intent here is to have a LXHDRINFO stucture passed with input
 * file name and LX header offset then return with LXHDRINFO loaded
 * with everything needed for display or whatever else needs to be done.
 *
 * Return:    returns error code or 0 for all good
 *************************************************************************/

/*
    Loader Section (Resident)
    Calculated size (lxhdrinfo->fpagetab - lxhdrinfo->objtab) ==  lxhdrinfo->ldrsize

               +------------------+  <--+ = lxhdrinfo->objtab (lxhdrinfo->objtabpos)
               |   Object Table   |     | = (lxhdrinfo->objtab - lxhdrinfo->objtab) (size)
               +------------------+     | = lxhdrinfo->objmap (*lxhdrinfo->objmappos)
               | Object Page Table|     | = *lxhdrinfo->objmapsize
               +------------------+     | = lxhdrinfo->rsrctab (lxhdrinfo->rsrcpos)
               |  Resource Table  |     | = lxhdrinfo->rsrccnt * 12 sizeof (size)
               +------------------+     | = lxhdrinfo->restab (lxhdrinfo->residentpos)
               |  Resident Name   |     | = lxinfo->enttab - lxhdrinfo->restab (size)
               |      Table       |     | think lxinfo->enttab - lxhdrinfo->restab
               +------------------+     | = lxinfo->enttab (lxhdrinfo->entrytabpos)
               |   Entry Table    |     | --
               +------------------+     | = lxinfo-> get fpos last read of entry routine
               |   Module Format  |     |
               | Directives Table |     |
               |    (Optional)    |     |
               +------------------+     | = lxinfo->
               |     Resident     |     |
               | Directives Data  |     |
               |    (Optional)    |     |
               |                  |     |
               |  (Verify Record) |     |
               +------------------+     | = lxhdrinfo->
               |     Per-Page     |     |
               |     Checksum     |     |
               +------------------+  <--+ (lxhdrinfo->fpagetab - 1)

*/

int getlxinfo(LXHDRINFO *lxhdrinfo, struct e32_exe *lxinfo)
{
    // open input file
    FILE *fp = fopen(lxhdrinfo->infile, "rb");
    if (fp == NULL)
        return (1);

    // seek to LX header offset at start or extended
    fseek(fp, lxhdrinfo->exthdroffset, SEEK_SET);

    // read in LX header
    fread(lxinfo, sizeof(char), sizeof(struct e32_exe), fp);

    // *************************************************************
    // ************* Move header values to  lxhdrinfo **************
    // *************************************************************

    // transfer values
    lxhdrinfo->magic[0] = lxinfo->e32_magic[0]; // Magic number E32_MAGIC
    lxhdrinfo->magic[1] = lxinfo->e32_magic[1]; // E32_MAGIC
    lxhdrinfo->border = lxinfo->e32_border;     // The byte ordering for the .EXE
    lxhdrinfo->worder = lxinfo->e32_worder;     // The word ordering for the .EXE
    lxhdrinfo->level = lxinfo->e32_level;       // The EXE format level for now = 0
    lxhdrinfo->cpu = lxinfo->e32_cpu;           // The CPU type
    lxhdrinfo->os = lxinfo->e32_os;             // The OS type
    lxhdrinfo->ver = lxinfo->e32_ver;           // Module version
    lxhdrinfo->mflags = lxinfo->e32_mflags;     // Module flags
    lxhdrinfo->mpages = lxinfo->e32_mpages;     // Module # pages

    // process and store mflag results
    lxhdrinfo->noextfix =
        (lxinfo->e32_mflags & E32NOEXTFIX) ? 1 : 0;
    lxhdrinfo->nointfix =
        (lxinfo->e32_mflags & E32NOINTFIX) ? 1 : 0;
    lxhdrinfo->sysdll =
        (lxinfo->e32_mflags & E32SYSDLL) ? 1 : 0;
    lxhdrinfo->procinit =
        (lxinfo->e32_mflags & E32LIBINIT) ? 1 : 0;
    lxhdrinfo->procterm =
        (lxinfo->e32_mflags & E32LIBTERM) ? 1 : 0;
    lxhdrinfo->noload =
        (lxinfo->e32_mflags & E32NOLOAD) ? 1 : 0;
    lxhdrinfo->mpunsafe =
        (lxinfo->e32_mflags & E32MPUNSAFE) ? 1 : 0;

    unsigned long modtype = lxinfo->e32_mflags & E32MODMASK;
    lxhdrinfo->moduletype = (uint8_t)(modtype >> 15);

    unsigned long pmcomp = lxinfo->e32_mflags & E32APPMASK;
    lxhdrinfo->pmcompat = (uint8_t)(pmcomp >> 8);

    lxhdrinfo->startobj = lxinfo->e32_startobj;       // Object # for instruction pointer
    lxhdrinfo->eip = lxinfo->e32_eip;                 // Extended instruction pointer
    lxhdrinfo->stackobj = lxinfo->e32_stackobj;       // Object # for stack pointer
    lxhdrinfo->esp = lxinfo->e32_esp;                 // Extended stack pointer
    lxhdrinfo->pagesize = lxinfo->e32_pagesize;       // .EXE page size
    lxhdrinfo->pageshift = lxinfo->e32_pageshift;     // Page alignment shift in .EXE
    lxhdrinfo->instpreload = lxinfo->e32_instpreload; // Number of instance pages in preload section of .EXE file
    lxhdrinfo->instdemand = lxinfo->e32_instdemand;   // Number of instance pages in demand load section of .EXE file

    // Loader section
    lxhdrinfo->ldrsize = lxinfo->e32_ldrsize;         // Loader section size
    lxhdrinfo->ldrsum = lxinfo->e32_ldrsum;           // Loader section checksum
    lxhdrinfo->objtab = lxinfo->e32_objtab;           // Object table offset
    lxhdrinfo->objcnt = lxinfo->e32_objcnt;           // Number of objects in module
    lxhdrinfo->objtabpos = lxhdrinfo->objtab +        //
                           lxhdrinfo->exthdroffset;   // Actual Object Table position
    lxhdrinfo->objtabsize = lxhdrinfo->objcnt *       //
                            sizeof(struct o32_obj);   // Object Table size
    lxhdrinfo->objmap = lxinfo->e32_objmap;           // Object page map offset
    lxhdrinfo->objmappos = lxhdrinfo->objmap +        //
                           lxhdrinfo->exthdroffset;   // Actual Object Map position
    lxhdrinfo->rsrctab = lxinfo->e32_rsrctab;         // Offset of Resource Table
    lxhdrinfo->rsrccnt = lxinfo->e32_rsrccnt;         // Number of resource entries
    if (lxhdrinfo->rsrctab)                           // actual position
        lxhdrinfo->rsrcpos = lxhdrinfo->rsrctab +     // Actual Resources position
                             lxhdrinfo->exthdroffset; //   if exists
    else                                              //
        lxhdrinfo->rsrcpos = lxhdrinfo->rsrctab;      // Actual Resources position
    lxhdrinfo->rsrcsize = sizeof(struct rsrc32) *     //   if empty
                          lxhdrinfo->rsrccnt;         // Resource count
    lxhdrinfo->restab = lxinfo->e32_restab;           // Offset of resident name table
    lxhdrinfo->residentpos = lxinfo->e32_restab +     //
                             lxhdrinfo->exthdroffset; // set position for res table read

    // calculate Object Page Table size after Resources and Resident
    if (lxhdrinfo->rsrccnt)
        lxhdrinfo->objmapsize =
            lxhdrinfo->rsrctab - lxhdrinfo->objmap;
    else
        lxhdrinfo->objmapsize =
            lxhdrinfo->restab - lxhdrinfo->objmap;

    lxhdrinfo->enttab = lxinfo->e32_enttab; // Offset of Entry Table
    lxhdrinfo->entrytabpos =
        lxinfo->e32_enttab + lxhdrinfo->exthdroffset; // Entry Table actual offset

    // if there is a table set position variable to real offset
    lxhdrinfo->pagesum = lxinfo->e32_pagesum; // Offset of Per-Page Checksum Table
    if (lxhdrinfo->pagesum)                   // actual position
        lxhdrinfo->pagesumpos =
            lxhdrinfo->pagesum + lxhdrinfo->exthdroffset;
    else
        lxhdrinfo->pagesumpos = lxhdrinfo->pagesum;

    lxhdrinfo->dirtab = lxinfo->e32_dirtab; // Offset of Module Directive Table
    lxhdrinfo->dircnt = lxinfo->e32_dircnt; // Number of module directives
    if (lxhdrinfo->dircnt)
    {
        lxhdrinfo->dirpos =
            lxhdrinfo->dirtab + lxhdrinfo->exthdroffset; // Directive Table actual offset
        // using lxinfo->e32_fpagetab here just to keep things in order
        // not defined till a couple lines from here
        lxhdrinfo->dirsize =
            lxinfo->e32_fpagetab - lxhdrinfo->dirtab;
    }
    else
    {
        lxhdrinfo->dirpos = lxhdrinfo->dirtab;
        lxhdrinfo->dirsize = 0;
    }

    // Fixup section parameters

    lxhdrinfo->fixupsize = lxinfo->e32_fixupsize; // Fixup section size
    lxhdrinfo->fixupsum = lxinfo->e32_fixupsum;   // Fixup section checksum

    // Fixup Page Table offset, actual position, and size
    lxhdrinfo->fpagetab = lxinfo->e32_fpagetab;
    lxhdrinfo->fpagetabpos =
        lxhdrinfo->fpagetab + lxhdrinfo->exthdroffset;
    lxhdrinfo->fpagetabsize =
        lxinfo->e32_frectab - lxhdrinfo->fpagetab;

    // Fixup Record Table offset, actual position, and size
    lxhdrinfo->frectab = lxinfo->e32_frectab;
    lxhdrinfo->frectabpos =
        lxhdrinfo->frectab + lxhdrinfo->exthdroffset;
    lxhdrinfo->frectabsize =
        lxinfo->e32_impmod - lxhdrinfo->frectab;

    // Import Module Name Table
    lxhdrinfo->impmod = lxinfo->e32_impmod;       // Offset
    lxhdrinfo->impmodcnt = lxinfo->e32_impmodcnt; // Number of entries

    // To determine the length of the import procedure name table add
    // the fixup section size to the fixup page table offset, this computes
    // the offset to the end of the fixup section, then subtract the import
    // procedure name table offset. These values are located in the linear
    // EXE header. The import procedure name table is followed by the data
    // pages section.
    lxhdrinfo->impproc = lxinfo->e32_impproc;
    lxhdrinfo->impprocpos =
        lxhdrinfo->impproc + lxhdrinfo->exthdroffset;
    lxhdrinfo->impprocsize =
        (lxhdrinfo->fixupsize + lxhdrinfo->fpagetab) - lxhdrinfo->impproc;

    // Data Section
    lxhdrinfo->datapage = lxinfo->e32_datapage;       // Offset of Enumerated Data Pages
    lxhdrinfo->preload = lxinfo->e32_preload;         // Number of preload pages
    lxhdrinfo->itermap = lxinfo->e32_itermap;         // Object iterated data map offset
    lxhdrinfo->nrestab = lxinfo->e32_nrestab;         // Offset of Non-resident Names Table
    lxhdrinfo->nressum = lxinfo->e32_nressum;         // Non-resident Name Table Checksum
    lxhdrinfo->cbnrestab = lxinfo->e32_cbnrestab;     // Size of Non-resident Name Table
    lxhdrinfo->autodata = lxinfo->e32_autodata;       // Object # for automatic data object
    lxhdrinfo->debuginfo = lxinfo->e32_debuginfo;     // Offset of the debugging information
    lxhdrinfo->debuglen = lxinfo->e32_debuglen;       // The length of the debugging info. in bytes
    lxhdrinfo->instpreload = lxinfo->e32_instpreload; // Number of instance pages in preload section
    lxhdrinfo->instdemand = lxinfo->e32_instdemand;   // Number of instance pages in demand load section
    lxhdrinfo->heapsize = lxinfo->e32_heapsize;       // Size of heap - for 16-bit apps
    lxhdrinfo->stacksize = lxinfo->e32_stacksize;     // Size of stack

    for (int x = 0; x < E32RESBYTES3; x++) // 196 bytes padding
        lxhdrinfo->res3[x] = lxinfo->e32_res3[x];

    // *************************************************************
    // *********************** Import Table ************************
    // *************************************************************

    // The import module name table defines the module name strings
    // imported through dynamic link references. These strings are referenced
    // through the imported relocation fixups.
    lxhdrinfo->importpos = lxhdrinfo->impmod + lxhdrinfo->exthdroffset;
    lxhdrinfo->importcount = lxinfo->e32_impmodcnt;
    lxhdrinfo->importsize = lxinfo->e32_impproc - lxinfo->e32_impmod;

    // head to linked list of imports
    lxhdrinfo->importlist = calloc(sizeof(struct IMPORTMODS), sizeof(uint8_t));

    // seek to start of imports
    fseek(fp, lxhdrinfo->importpos, SEEK_SET);

    struct IMPORTMODS *tmpimport = lxhdrinfo->importlist;

    for (int i = 0; i < lxhdrinfo->importcount; i++)
    {
        // read in an import record and setup local import block variables
        fread(&tmpimport->recnum, sizeof(uint8_t), 1, fp);
        fread(&tmpimport->importname, sizeof(uint8_t), tmpimport->recnum, fp);
        tmpimport->importname[tmpimport->recnum] = 0;

        // get next import mem block and set tmp ptr to block
        tmpimport->importnext = calloc(sizeof(struct IMPORTMODS), sizeof(uint8_t));
        tmpimport = tmpimport->importnext;
    }
    // set last pointer to NULL (end), should already be NULL since using calloc
    tmpimport->importnext = NULL;

    // *************************************************************
    // *********************** Object Table ************************
    // *************************************************************

    // The number of entries in the Object Table is given by the # Objects
    // in Module field in the linear EXE header. Entries in the Object Table
    // are numbered starting from one.

    lxhdrinfo->objrec = calloc(sizeof(struct LXOBJECTS), sizeof(uint8_t));
    lxhdrinfo->objmapcnt = 0;

    // seek to start of objects
    fseek(fp, lxhdrinfo->objtabpos, SEEK_SET);

    struct LXOBJECTS *tmpobject = lxhdrinfo->objrec;

    struct o32_obj tmpobj = {0};

    for (int i = 0; i < lxhdrinfo->objcnt; i++)
    {
        // read in an object record
        fread(&tmpobj, sizeof(struct o32_obj), 1, fp);

        // setup local object block variables
        tmpobject->o32_size = tmpobj.o32_size;
        tmpobject->o32_base = tmpobj.o32_base;
        tmpobject->o32_flags = tmpobj.o32_flags;
        tmpobject->o32_pagemap = tmpobj.o32_pagemap;
        tmpobject->o32_mapsize = tmpobj.o32_mapsize;
        tmpobject->o32_reserved = tmpobj.o32_reserved;

        lxhdrinfo->objmapcnt += tmpobject->o32_mapsize;

        // get next object mem block and set tmp ptr to block
        tmpobject->nextobject = calloc(sizeof(struct LXOBJECTS), sizeof(uint8_t));
        tmpobject = tmpobject->nextobject;
    }
    // set last pointer to NULL (end), should already be NULL since using calloc
    tmpobject->nextobject = NULL;

    // This is just in case current fp read position should be
    // actual object page table offset
    if (ftell(fp) != lxhdrinfo->objmappos)
        printf("Object page table offset does not match!!!\n");

    // *************************************************************
    // *********************** Object Maps  ************************
    // *************************************************************

    // The structure of the object page table in conjunction with the
    // structure of the object table allows for efficient access of a
    // page when a page fault occurs, while still allowing the physical
    // page data to be located in the preload page, demand load page or
    // iterated data page sections in the linear EXE module.

    if (lxhdrinfo->objmapcnt)
    {
        lxhdrinfo->objpagrec = calloc(sizeof(struct LXOBJPAGE), sizeof(uint8_t));

        // seek to start of objects
        fseek(fp, lxhdrinfo->objmappos, SEEK_SET);

        struct LXOBJPAGE *tmpmaprec = lxhdrinfo->objpagrec;

        struct o32_map tmpmap = {0};

        for (int i = 0; i < lxhdrinfo->objmapcnt; i++)
        {
            // read in an object page record
            fread(&tmpmap, sizeof(struct o32_map), 1, fp);

            // setup local object page block variables
            tmpmaprec->o32_objpageindex = (i + 1);
            tmpmaprec->o32_pagedataoffset = tmpmap.o32_pagedataoffset;
            tmpmaprec->o32_physicaladdress =
                lxhdrinfo->datapage +
                (tmpmaprec->o32_pagedataoffset << lxhdrinfo->pageshift);
            tmpmaprec->o32_pagesize = tmpmap.o32_pagesize;
            tmpmaprec->o32_pageflags = tmpmap.o32_pageflags;

            // get next object mem block and set tmp ptr to block
            tmpmaprec->nextobjpage = calloc(sizeof(struct LXOBJPAGE), sizeof(uint8_t));
            tmpmaprec = tmpmaprec->nextobjpage;
        }

        // set last pointer to NULL (end), should already be NULL since using calloc
        tmpmaprec->nextobjpage = NULL;
    }

    // *************************************************************
    // ***********************  Entry Table  ***********************
    // *************************************************************

    /* This processes the entry table into a single linked list of type
     * ENTRYLIST.
     */

    int16_t eordinal = 0;  // ordinal counter
    int16_t entobject = 0; // current bundle object num
    int16_t firstrun = 1;  // set mem for the first run through

    struct bundlehdr currentbundle = {0}; // struct to read count and type

    lxhdrinfo->entrylist = NULL; // set head in LXHDRINFO

    struct ENTRYLIST *tmpenttable = NULL;
    struct ENTRYLIST *entrylist = NULL;

    // seek to start of objects
    fseek(fp, lxhdrinfo->entrytabpos, SEEK_SET);

    // just read what could be a bundle header
    // read count and type
    for (fread(&currentbundle, sizeof(struct bundlehdr), 1, fp);
         currentbundle.b32_cnt != 0;
         fread(&currentbundle, sizeof(struct bundlehdr), 1, fp))
    {
        if (currentbundle.b32_cnt) // if count then have a bundle
        {
            uint16_t offsetword = 0; 

            // things to do if this is not an EMPTY bundle
            if (currentbundle.b32_type != EMPTY)
                fread(&entobject, sizeof(uint16_t), 1, fp); // need to read the object field

            switch (currentbundle.b32_type)
            {
            case EMPTY:
                eordinal += currentbundle.b32_cnt;
                break;

            case ENTRY16:
                for (int x = 0; x < currentbundle.b32_cnt; x++)
                {
                    // get a block of memory
                    entrylist = calloc(sizeof(struct ENTRYLIST), sizeof(uint8_t));

                    // if first run set head to first block
                    if (firstrun)
                    {
                        lxhdrinfo->entrylist = entrylist;
                        firstrun = 0;
                    }
                    else
                        // not first run, tmpenttable points to previous block
                        // so set previous struct next to current block
                        tmpenttable->nextentry = entrylist;

                    entrylist->ordinal = ++eordinal;
                    entrylist->object = entobject;
                    entrylist->type = currentbundle.b32_type;
                    fread(&entrylist->flags, sizeof(uint8_t), 1, fp);
                    fread(&offsetword, sizeof(uint16_t), 1, fp);
                    entrylist->offset = (uint32_t)offsetword;

                    tmpenttable = entrylist;
                }
                break;

            case GATE16:
                for (int x = 0; x < currentbundle.b32_cnt; x++)
                {
                    // get a block of memory
                    entrylist = calloc(sizeof(struct ENTRYLIST), sizeof(uint8_t));

                    // if first run set head to first block
                    if (firstrun)
                    {
                        lxhdrinfo->entrylist = entrylist;
                        firstrun = 0;
                    }
                    else
                        // not first run, tmpenttable points to previous block
                        // so set previous struct next to current block
                        tmpenttable->nextentry = entrylist;

                    entrylist->ordinal = ++eordinal;
                    entrylist->object = entobject;
                    entrylist->type = currentbundle.b32_type;
                    fread(&entrylist->flags, sizeof(uint8_t), 1, fp);
                    fread(&offsetword, sizeof(uint16_t), 1, fp);
                    entrylist->offset = (uint32_t)offsetword;
                    fread(&offsetword, sizeof(uint16_t), 1, fp);
                    entrylist->offset = (entrylist->offset << 16) | offsetword;

                    tmpenttable = entrylist;
                }
                break;

            case ENTRY32:
                for (int x = 0; x < currentbundle.b32_cnt; x++)
                {
                    // get a block of memory
                    entrylist = calloc(sizeof(struct ENTRYLIST), sizeof(uint8_t));

                    // if first run set head to first block
                    if (firstrun)
                    {
                        lxhdrinfo->entrylist = entrylist;
                        firstrun = 0;
                    }
                    else
                        // not first run, tmpenttable points to previous block
                        // so set previous struct next to current block
                        tmpenttable->nextentry = entrylist;

                    entrylist->ordinal = ++eordinal;
                    entrylist->object = entobject;
                    entrylist->type = currentbundle.b32_type;
                    fread(&entrylist->flags, sizeof(uint8_t), 1, fp);
                    fread(&entrylist->offset, sizeof(uint32_t), 1, fp);

                    tmpenttable = entrylist;
                }
                break;

            case ENTRYFWD:
                for (int x = 0; x < currentbundle.b32_cnt; x++)
                {
                    // get a block of memory
                    entrylist = calloc(sizeof(struct ENTRYLIST), sizeof(uint8_t));

                    // if first run set head to first block
                    if (firstrun)
                    {
                        lxhdrinfo->entrylist = entrylist;
                        firstrun = 0;
                    }
                    else
                        // not first run, tmpenttable points to previous block
                        // so set previous struct next to current block
                        tmpenttable->nextentry = entrylist;

                    entrylist->ordinal = ++eordinal;
                    entrylist->object = entobject;
                    entrylist->type = currentbundle.b32_type;
                    fread(&entrylist->flags, sizeof(uint8_t), 1, fp);
                    fread(&entrylist->fwmodord, sizeof(uint16_t), 1, fp);
                    fread(&entrylist->offset, sizeof(uint32_t), 1, fp);

                    tmpenttable = entrylist;
                }
                break;
            }
        }
    } // remember, using calloc so last struct next pointer is NULL

    // just play as an additional check. After processing the entry table
    // we should be able to grab the read position which will acount for the
    // table end zero byte ... !!! but wait there is more !!! the final read
    // is struct bundlehdr so we over read by 1 byte - need to subtract 1
    lxhdrinfo->entsize = (ftell(fp) - 1) - lxhdrinfo->entrytabpos;

    // *************************************************************
    // ************ Resident or Non-resident Name Table ************
    // *************************************************************

    /* ASCII names and ordinal numbers for exported entries
     * in the module
     *
     * Format:
     * DB - len (max 255)   DB char name  DW (int) ordinal
     * ordinals range from 1 to n ...
     * The first slot: "the first entry in the resident name table contains
     * the module name"
     *
     * Well yes and no ... speaking from OW, wlink description option stuffs
     * the string here.
     * e32_nrestab offset to table ** from exe/dll start **
     * e32_cbnrestab - size of table
     * e32_nressum - table checksum - I have only seen this be 0
     *
     * !!! Remember table ends with a 00 byte:
     * "A zero length indicates there are no more entries in table."
     */

    /* So let's talk the resindent and non-resident table first slot
     * The first slot in the resident table is the module name for every file
     * I have looked at (DLL, EXE, ...). The first slot in the non-resident
     * table is where the linker stuffs the description provided. Given
     * this I assume there will always be a resident table?
     */

    // if nres or res table not zero then something is there - duh
    // no matter exe or dll check first position for description
    if (lxinfo->e32_restab != 0 | lxinfo->e32_nrestab != 0)
    {
        uint8_t recsize = 0;
        uint16_t ordinal = 0;

        lxhdrinfo->nrestabcksum = lxinfo->e32_nressum; // save curious about this one
        lxhdrinfo->restable = NULL;                    // intialize RESTABLE pointer
        struct RESTABLE *tmprestable = NULL;

        // res table is empty (no desc or exports) null the description string
        lxhdrinfo->desc1[0] = 0; // res table 0 slot
        lxhdrinfo->desc2[0] = 0; // non-res table 0 slot

        // resident table processing
        // To the best of my knowledge, lxinfo->e32_restab should never be zero because
        // it will always contain the module name -- BUT just in case an old file does
        // not do this check it
        if (lxinfo->e32_restab != 0) // should always be true for first record, see above
        {
            // set position for res table read
            // lxhdrinfo->residentpos = lxinfo->e32_restab + lxhdrinfo->exthdroffset;

            // get the description from the res table -- should always be mod name
            fseek(fp, lxhdrinfo->residentpos, SEEK_SET);            // set postion
            fread(&recsize, sizeof(uint8_t), 1, fp);                // read size
            fread(&lxhdrinfo->desc1, sizeof(uint8_t), recsize, fp); // read module name
            lxhdrinfo->desc1[recsize] = 0;                          // terminate the string
            fread(&ordinal, sizeof(uint16_t), 1, fp);               // read to move pos - will be 0

            // res size counter byte + string + word
            lxhdrinfo->ressize = 3 + recsize;

            // both res and non-res tables end with a zero byte so fread of recsize
            // will be zero when all records are read
            for (lxhdrinfo->restabcount = 0; recsize != 0; lxhdrinfo->restabcount++)
            {
                // on entry into the for loop the next read will pull in the
                // record size - if zero then no records
                fread(&recsize, sizeof(uint8_t), 1, fp);

                // if recsize true then capture the data
                if (recsize)
                {
                    lxhdrinfo->ressize = lxhdrinfo->ressize + 3 + recsize;

                    // if this is the first pass calloc the first mem block
                    if (lxhdrinfo->restabcount == 0)
                    {
                        lxhdrinfo->restable = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
                        tmprestable = lxhdrinfo->restable;
                    }
                    else
                    {
                        // if not the first pass allocate next pointer to next mem blockin in
                        // current structure then swap tmp pointer to new block
                        tmprestable->nextrestab = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
                        tmprestable = tmprestable->nextrestab;
                    }

                    // read in a record and setup local restab block variables
                    fread(&tmprestable->resname, sizeof(uint8_t), recsize, fp); // res name
                    tmprestable->resname[recsize] = 0;                          // null term name
                    fread(&tmprestable->ordinal, sizeof(uint16_t), 1, fp);      // ordinal num
                    tmprestable->type = RESENTRY;                               // type of mod entry

                    struct ENTRYLIST *entrylist = lxhdrinfo->entrylist;

                    while (entrylist != NULL)
                    {
                        if (entrylist->ordinal == tmprestable->ordinal)
                        {
                            tmprestable->entryinfo = entrylist;
                            break;
                        }
                        entrylist = entrylist->nextentry;
                    }
                }
            }
            // why the below - the table ends in 0 if no more records, but I run through as
            // though it could be a real record which makes my record count +1 from reality.
            // So, if restabcount is greater than 0 then -1 to make the count reflect reality
            if (lxhdrinfo->restabcount > 0)
                lxhdrinfo->restabcount -= 1; // just get rid of the blank ending record

            // correct res table size by adding 1 which is the zero end table byte
            lxhdrinfo->ressize += 1;
        }
        // end res  processing

        // non-resident table processing
        // To the best of my knowledge, lxinfo->e32_restab should never be zero because
        // it will always contain the module name -- BUT just in case an old file does
        // not do this check it
        if (lxinfo->e32_nrestab != 0)
        {
            // !!! remember e32_nrestab is referenced to the exe/dll file start
            // unlike the resident table - no position correction required

            // get the description from the non-res table
            fseek(fp, lxinfo->e32_nrestab, SEEK_SET);               // set postion
            fread(&recsize, sizeof(uint8_t), 1, fp);                // read size
            fread(&lxhdrinfo->desc2, sizeof(uint8_t), recsize, fp); // read module name
            lxhdrinfo->desc2[recsize] = 0;                          // terminate the string
            fread(&ordinal, sizeof(uint16_t), 1, fp);               // read to move pos - will be 0

            // res size counter byte + string + word
            lxhdrinfo->nrestabsize = 3 + recsize;

            // BULLSHIT ALERT - While the docs say the first slot in the nres table will
            // hold the module name, or with others the linker passed description, not always true.
            // I have found some DLLs that the first slot is a real record! (ex INST32.DLL)
            // Here is my work around:
            if (ordinal != 0)
            {
                lxhdrinfo->desc2[0] = 0;                  // kill the description field
                fseek(fp, lxinfo->e32_nrestab, SEEK_SET); // reset postion
            }

            // here is were shit gets real - sort of - if there was a resident table then
            // tmprestable is still setting on the last structure and tmprestable->nextrestab
            // is stiil hanging out there.

            for (lxhdrinfo->nrestabcount = 0; recsize != 0; lxhdrinfo->nrestabcount++)
            {
                // on entry into the for loop the next read will pull in the
                // record size - if zero then no records
                fread(&recsize, sizeof(uint8_t), 1, fp);

                // if recsize true then capture the data
                if (recsize)
                {
                    lxhdrinfo->nrestabsize = lxhdrinfo->nrestabsize + 3 + recsize;

                    // if this is the first pass calloc the first mem block
                    if (lxhdrinfo->nrestabcount == 0)
                    {
                        // but wait - what if we processed a resident table? Better check it
                        if (lxhdrinfo->restabcount > 0)
                        {
                            // Ah we did do a resident table which means tmprestable is still
                            // pointing at the last structure, so use it and add to the list
                            tmprestable->nextrestab = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
                            tmprestable = tmprestable->nextrestab;
                        }
                        else
                        {
                            // okay - there was no res table, so start from ground zero
                            lxhdrinfo->restable = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
                            tmprestable = lxhdrinfo->restable;
                        }
                    }
                    else
                    {
                        // if not the first pass allocate next pointer to next mem blockin in
                        // current structure then swap tmp pointer to new block
                        tmprestable->nextrestab = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
                        tmprestable = tmprestable->nextrestab;
                    }

                    // read in a record and setup local restab block variables
                    fread(&tmprestable->resname, sizeof(uint8_t), recsize, fp); // res name
                    tmprestable->resname[recsize] = 0;                          // null term name
                    fread(&tmprestable->ordinal, sizeof(uint16_t), 1, fp);      // ordinal num
                    tmprestable->type = NRESENTRY;                              // type of mod entry

                    struct ENTRYLIST *entrylist = lxhdrinfo->entrylist;

                    while (entrylist != NULL)
                    {
                        if (entrylist->ordinal == tmprestable->ordinal)
                        {
                            tmprestable->entryinfo = entrylist;
                            break;
                        }
                        entrylist = entrylist->nextentry;
                    }
                }
            }
            // rehash - see above in res
            if (lxhdrinfo->nrestabcount > 0)
                lxhdrinfo->nrestabcount -= 1; // just get rid of the blank ending record

            // end non-res  processing
        }

        // if a res or non-res table was processed - do the right thing and NULL the
        // next pointer so I don't do something stupid later - should already be NULL
        // and I have the count so ... just in case
        if (lxhdrinfo->restabcount | lxhdrinfo->nrestabcount > 0)
            tmprestable->nextrestab = NULL;

        // correct res table size by adding 1 which is the zero end table byte
        lxhdrinfo->nrestabsize += 1;

    } // end res and nres processing

    // Fixup Record Table
    // By this time I found Stangl Roman's LX2Dump which helped, so at
    // this point I had an example to judge by

    /* Stangl comments:
       The Fixup record is a variable size record that
       can best be interpreted as a stream of bytes.
       We thus use a common structure that gets filled
       from the stream step by step, while the stream
       pointer points to the next byte to read from stream
    */

    /* DB Source type
     *
     * NRSRCMASK  0Fh = Source mask
     *
     * NRSBYT     00h = Byte fixup (8-bits) (lo byte (8-bits))
     *            01h = (undefined)
     * NRSSEG     02h = 16-bit Selector fixup (16-bits) (16-bit segment)
     * NRSPTR     03h = 16:16 Pointer fixup (32-bits) (16:16 pointer)
     *            04h = (undefined)
     * NRSOFF     05h = 16-bit Offset fixup (16-bits)
     * NRPTR48    06h = 16:32 Pointer fixup (48-bits)
     * NROFF32    07h = 32-bit Offset fixup (32-bits)
     * NRSOFF32   08h = 32-bit Self-relative offset fixup (32-bits)
     * NRALIAS    10h = Fixup to Alias Flag
     * NRCHAIN    20h = Source List Flag
     *
     * DB Flags:
     *
     * NRRTYP     03h = Fixup target type mask
     *
     * NRRINT     00h = Internal reference                  - Internal Fixup Record
     * NRRORD     01h = Imported reference by ordinal       - Import by Ordinal Fixup Record
     * NRRNAM     02h = Imported reference by name          - Import by Name Fixup Record
     * NRRENT     03h = Internal reference via entry table  - Internal Entry Table Fixup Record
     * NRADD      04h = Additive Fixup Flag
     * NRICHAIN   08h = Internal Chaining Fixup Flag        - Internal Chaining Fixups
     * NR32BITOFF 10h = 32-bit Target Offset Flag
     * R32BITADD  20h = 32-bit Additive Fixup Flag
     * NR16OBJMOD 40h = 16-bit Object Number/Module Ordinal Flag
     * NR8BITORD  80h = 8-bit Ordinal Flag
     *
     * From exe386 header
     *   7 6 5 4 3 2 1 0  - bit no
     *               ---    Fixup target type mask
     *   | | | | | | | +--- Imported reference by ordinal
     *   | | | | | | +----- Imported reference by name
     *   | | | | | | ***  - Internal reference via entry table
     *   | | | | | |
     *   | | | | | +------- Additive fixup
     *   | | | | +--------- Internal Chaining Fixup Flag
     *   | | | |
     *   | | | +----------- 32-bit Target Offset Flag (1 - 32-bit; 0 - 16-bit)
     *   | | +------------- 32-bit Additive Flag (1 - 32-bit; 0 - 16-bit)
     *   | +--------------- 16-bit Object/Module ordinal (1 - 16-bit; 0 - 8-bit)
     *   +----------------- 8-bit import ordinal (1 - 8-bit;
     *                                                0 - NR32BITOFF toggles
     *                                                    between 16 and 32 bit
     *                                                    ordinal)
     *
     * Read source and flags
     *  - if source & NRCHAIN then SRCOFF uint8_t
     *    else SRCOFF uint16_t
     * Note - SRCOFF stored in FIXUPREC as uint16_t in either case
     *
     *  - if NR16OBJMOD read 16 bit
     *    else read 8 bit
     *
     *
     */
    if (lxhdrinfo->frectab != 0) // if there is a table, process it
    {
        uint8_t ftsource = 0;
        uint8_t ftflags = 0;
        uint16_t srcoff = 0;
        uint16_t targdata = 0;

        // set to read at start of table
        fseek(fp, lxhdrinfo->frectabpos, SEEK_SET);

        // read DB Source type and flags
        fread(&ftsource, sizeof(uint8_t), 1, fp);
        fread(&ftflags, sizeof(uint8_t), 1, fp);

        // 'Source List' Flag (NRCHAIN) is set, the SRCOFF field is
        // compressed to a byte else is word
        if (ftsource & NRCHAIN)
        {
            uint8_t fttmp = 0;
            fread(&fttmp, sizeof(uint8_t), 1, fp);
            srcoff = (uint16_t)fttmp;
            printf("1 %d\n", fttmp);
        }
        else
        {
            uint16_t fttmp = 0;
            fread(&fttmp, sizeof(uint16_t), 1, fp);
            srcoff = fttmp;
            printf("2 %d\n", fttmp);
        }

        // When NR16OBJMOD set, the object number or module ordinal
        // number is 16-bits, otherwise it is 8-bits.
        if (ftsource & NR16OBJMOD)
        {
            uint16_t fttmp = 0;
            fread(&fttmp, sizeof(uint16_t), 1, fp);
            targdata = fttmp;
            printf("NR16OBJMOD 1 %d\n", fttmp);
        }
        else
        {
            uint8_t fttmp = 0;
            fread(&fttmp, sizeof(uint8_t), 1, fp);
            targdata = (uint16_t)fttmp;
            printf("NR16OBJMOD 2 %d\n", fttmp);
        }

        printf("XXX %08lx   %08lx   %08lx   %08lx\n", ftsource, ftflags, srcoff, targdata);
    }

    if (lxhdrinfo->fpagetabsize)
    {
        uint16_t numptabentries = lxhdrinfo->fpagetabsize / 4;
        uint32_t ptabentry = 0;

        fseek(fp, lxhdrinfo->fpagetabpos, SEEK_SET);

        for (int x = 0; x < numptabentries; x++)
        {
            fread(&ptabentry, sizeof(uint32_t), 1, fp);
            printf("%d   %08lx\n", x + 1, ptabentry);
        }
    }


    fclose(fp);

    return 0;
}
