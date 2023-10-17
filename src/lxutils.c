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

int processlx(EXEHDRINFO *exehdrinfo);
int getlxinfo(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);

extern void displaylx(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);
extern int exehdrmsg(unsigned long msgnum, int hdrdisp, int num_args, ...);

/*************************************************************************
 * Function:  processlx( )
 *
 */
int processlx(EXEHDRINFO *exehdrinfo)
{

    struct e32_exe *lxinfo = {0};

    LXHDRINFO lxhdrinfo = {0};

    // buffer to read in header
    char *lxheader = (char *)calloc(sizeof(struct e32_exe), sizeof(char));
    if (lxheader == NULL)
    {
        exehdrmsg(MEMALLOCERR, 1, 1, __LINE__);
        exit(1);
    }

    lxinfo = (struct e32_exe *)lxheader;

    getlxinfo(&lxhdrinfo, exehdrinfo, lxinfo);
    displaylx(&lxhdrinfo, exehdrinfo, lxinfo);

    // need to do mem cleanup

    return (0);
}

/*************************************************************************
 * Function:  getlxinfo( )
 *
 * Do a quick check of the input file to make sure it can be processed
 *
 * 1. Read in the file header
 * 2. Seek to correct header position
 * 3. Read LX header into buffer
 *
 * Return:    returns error code or 0 for all good
 *************************************************************************/

int getlxinfo(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo)
{
    // open input file
    FILE *fp = fopen(exehdrinfo->infile, "rb");
    if (fp == NULL)
        return (1);

    // seek to LX header offset at start or extended
    if (exehdrinfo->LXOnly)
        // seek for LX only
        fseek(fp, 0L, SEEK_SET);
    else
        // seek for LX with MZ stub
        fseek(fp, exehdrinfo->exthdroffset, SEEK_SET);

    // read in LX header
    fread(lxinfo, sizeof(char), sizeof(struct e32_exe), fp);

    // exehdrinfo->ostype = (uint8_t)(lxinfo->e32_os);
    // exehdrinfo->cpureq = (uint8_t)(lxinfo->e32_cpu);

    exehdrinfo->noextfix =
        (lxinfo->e32_mflags & E32NOEXTFIX) ? 1 : 0;
    exehdrinfo->nointfix =
        (lxinfo->e32_mflags & E32NOINTFIX) ? 1 : 0;
    exehdrinfo->sysdll =
        (lxinfo->e32_mflags & E32SYSDLL) ? 1 : 0;
    exehdrinfo->procinit =
        (lxinfo->e32_mflags & E32LIBINIT) ? 1 : 0;
    exehdrinfo->procterm =
        (lxinfo->e32_mflags & E32LIBTERM) ? 1 : 0;
    exehdrinfo->noload =
        (lxinfo->e32_mflags & E32NOLOAD) ? 1 : 0;
    exehdrinfo->mpunsafe =
        (lxinfo->e32_mflags & E32MPUNSAFE) ? 1 : 0;

    unsigned long modtype = lxinfo->e32_mflags & E32MODMASK;
    exehdrinfo->moduletype = (uint8_t)(modtype >> 15);

    unsigned long pmcomp = lxinfo->e32_mflags & E32APPMASK;
    exehdrinfo->pmcompat = (uint8_t)(pmcomp >> 8);

    lxhdrinfo->pagesize = lxinfo->e32_pagesize;
    lxhdrinfo->pageshift = lxinfo->e32_pageshift;
    lxhdrinfo->fixupsize = lxinfo->e32_fixupsize;
    lxhdrinfo->fpagetab = lxinfo->e32_fpagetab;
    lxhdrinfo->frectab = lxinfo->e32_frectab;
    // lxhdrinfo->fixupsize = lxinfo->e32_fixupsize;
    lxhdrinfo->autodata = lxinfo->e32_autodata;

    // The import module name table defines the module name strings
    // imported through dynamic link references. These strings are referenced
    // through the imported relocation fixups.
    lxhdrinfo->importpos = lxinfo->e32_impmod + exehdrinfo->exthdroffset;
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
    // set last pointer to NULL (end)
    tmpimport->importnext = NULL;

    // ************** Object Table **************
    //
    // The number of entries in the Object Table is given by the # Objects
    // in Module field in the linear EXE header. Entries in the Object Table
    // are numbered starting from one.
    lxhdrinfo->objtabpos = lxinfo->e32_objtab + exehdrinfo->exthdroffset;
    lxhdrinfo->objtabcount = lxinfo->e32_objcnt;
    lxhdrinfo->objtabsize = lxhdrinfo->objtabcount * sizeof(struct o32_obj);
    lxhdrinfo->objrec = calloc(sizeof(struct LXOBJECTS), sizeof(uint8_t));

    // seek to start of objects
    fseek(fp, lxhdrinfo->objtabpos, SEEK_SET);

    struct LXOBJECTS *tmpobject = lxhdrinfo->objrec;

    struct o32_obj tmpobj = {0};

    for (int i = 0; i < lxhdrinfo->objtabcount; i++)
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

        // get next object mem block and set tmp ptr to block
        tmpobject->nextobject = calloc(sizeof(struct LXOBJECTS), sizeof(uint8_t));
        tmpobject = tmpobject->nextobject;
    }
    // set last pointer to NULL (end)
    tmpobject->nextobject = NULL;

    // Resident or Non-resident Name Table Entry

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
     *
     *  WPCOMET.DLL is oddball - mod name but no offset
     */

    // if res table not zero then something is there - duh
    // no matter exe or dll check first position for description
    if (lxinfo->e32_cbnrestab != 0)
    {
        uint8_t recsize;
        uint16_t ordinal;

        lxhdrinfo->restabsize = lxinfo->e32_cbnrestab;
        lxhdrinfo->restabcksum = lxinfo->e32_nressum; // save curious about this one

        fseek(fp, lxinfo->e32_nrestab, SEEK_SET);
        fread(&recsize, sizeof(uint8_t), 1, fp);
        fread(&lxhdrinfo->desc, sizeof(uint8_t), recsize, fp);
        lxhdrinfo->desc[recsize] = 0;
        fread(&ordinal, sizeof(uint16_t), 1, fp);

        // here is how checking for being done - recsize + len byte + ordinal DW
        // should = table size (e32_cbnrestab) if there are no exports
        if ((recsize + 4) == lxinfo->e32_cbnrestab)
            lxhdrinfo->restable = NULL; // initialize the info struct pointer to null
        else
        {
            char temp[256];

            // we are going to loop based on that final len being zero
            // for end of res table
            for (fread(&recsize, sizeof(uint8_t), 1, fp); recsize != 0;
                 fread(&recsize, sizeof(uint8_t), 1, fp))
            {
                fread(temp, sizeof(uint8_t), recsize, fp);
                temp[recsize] = 0;
                fread(&ordinal, sizeof(uint16_t), 1, fp);

                printf("EX: %s  %d\n", temp, ordinal);
            }
        }

        // head to linked list of restable
        // lxhdrinfo->restable = calloc(sizeof(struct RESTABLE), sizeof(uint8_t));
    }
    else
    {
        // res table is empty (no desc or exports) null the description string
        lxhdrinfo->desc[0] = 0;
    }
    /*
        else
        {

            lxhdrinfo->nrestabpos = (lxinfo->e32_nrestab + exehdrinfo->exthdroffset);
            lxhdrinfo->nrestabcount = lxinfo->e32_cbnrestab;

            fseek(fp, lxhdrinfo->nrestabpos, SEEK_SET);

            printf("POS1 %08lx\n", exehdrinfo->exthdroffset);
            printf("NON-RES    %08lx\n", lxinfo->e32_nrestab);
            printf("NON-RES#   %08lx\n", lxinfo->e32_cbnrestab);
            printf("NON-RESCK  %08lx\n", lxinfo->e32_nressum);
            printf("POS3 %08lx\n", lxhdrinfo->nrestabpos);

            uint8_t temp;
            uint8_t resname[255];
            uint16_t ord;

            for (int x = 0; x < lxhdrinfo->nrestabcount; x++)
            {
                fread(&temp, sizeof(uint8_t), 1, fp);
                fread(resname, sizeof(uint8_t), temp, fp);
                resname[temp] = 0;
                fread(&ord, sizeof(uint16_t), 1, fp);

                // printf("%d   %s   %d\n", temp, resname, ord);
            }
        }
    */
    /*
        printf("DIR:  %lu\n", lxinfo->e32_dirtab);
        printf("DIR:  %lu\n", lxinfo->e32_dircnt);

        printf("ENT:  %lu\n", lxinfo->e32_enttab);

        printf("PRO:  %lu\n", lxinfo->e32_impproc);
    */
    fclose(fp);

    return 0;
}
