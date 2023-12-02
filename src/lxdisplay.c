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
#include "lxmisc.h"

void displaylx(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);

void displaylx(LXHDRINFO *lxhdrinfo, EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo)
{
    /*
        if (exehdrinfo->verbose)
        {
            printf(".EXE size (bytes)         \n");
            printf("Magic number:             \n");
            printf("Bytes on last page:       \n");
            printf("Pages in file:            \n");
            printf("Relocations:              \n");
            printf("Paragraphs in header:     \n");
            printf("Extra paragraphs needed:  \n");
            printf("Extra paragraphs wanted:  \n");
            printf("Initial stack location:   \n");
            printf("Entry point:              \n");
            printf("Relocation table address: \n");
            printf("Reserved words:\n\n");
            printf("New executable header address:  \n");
            printf("Memory needed:            \n");
        }
    */
    /***********************************************************
     *
     * Non verbose display
     *
     ***********************************************************/

    printf("Module:                         %s\n", lxhdrinfo->desc1);
    printf("Header type:                    ");
    if (exehdrinfo->LXOnly)
        printf("LX header without DOS stub\n");
    else
        printf("LX header with DOS stub (MZ)\n");
    printf("Description:                    %s\n", lxhdrinfo->desc2);

    // verbose output
    if (exehdrinfo->verbose)
    {
        printf("Executable format level:        %d\n", lxhdrinfo->level);

        // CPU compatability
        printf("CPU Type:                       ");
        switch (lxhdrinfo->cpu)
        {
        case E32CPU286:
            printf("Intel 80286 or upwardly compatibile\n");
            break;

        case E32CPU386:
            printf("Intel 80386 or upwardly compatibile\n");
            break;

        case E32CPU486:
            printf("Intel 80486 or upwardly compatibile\n");
            break;
        }

        // display OS type
        printf("Operating System:               ");
        switch (lxhdrinfo->os)
        {
        case OS_UNKNOWN:
            printf("Unknown\n");
            break;

        case OS_IBMOS2:
            printf("Operating Sysytem/2\n");
            break;

        case OS_WINDOWS:
            printf("Windows\n");
            break;

        case OS_DOS40X:
            printf("DOS 4.0x\n");
            break;

        case OS_WIN386:
            printf("Windows 386\n");
            break;
        }
    }

    // printf("Header type:                    ");
    printf("\nModule type: (%d)                ", lxhdrinfo->moduletype);

    switch (lxhdrinfo->moduletype)
    {
    // not sure about this one
    case LXPROT1:
        printf("Protected memory library module (1)\n");
        break;

    // not sure about this one
    case LXPROT2:
        printf("Protected memory library module (2)\n");
        break;

    case LXEXE:
        printf("Program module (EXE)\n");
        break;

    case LXDLL:
        printf("Library module (DLL)\n");
        break;

    case LXPDD:
        printf("Physical Device Driver module\n");
        break;

    case LXVDD:
        printf("Virtual Device Driver module\n");
        break;

    case LXDLD:
        printf("DLD module\n");
        break;

    default:
        printf("Module type: something went wrong\n");
    }

    if (lxhdrinfo->noextfix)
        printf("                                NO external fixups in executable image\n");
    if (lxhdrinfo->nointfix)
        printf("                                NO internal fixups in executable image\n");
    if (lxhdrinfo->sysdll)
        printf("                                System DLL, Internal Fixups discarded\n");
    if (lxhdrinfo->procinit)
        printf("                                Per-process initialization\n");
    if (lxhdrinfo->procterm)
        printf("                                Per-process termination\n");
    if (lxhdrinfo->noload)
        printf("                                Module is not loadable\n");
    if (lxhdrinfo->mpunsafe)
        printf("                                MP-unsafe\n");

    // verbose output
    if (exehdrinfo->verbose)
    {
        // display PMTYPE - exe only? I am going to filter on
        // not being a dll to verify a PDD/VDD/DLD if I find one
        if (lxhdrinfo->moduletype != LXDLL)
        {
            printf("PM Type:                        ");
            switch (lxhdrinfo->pmcompat)
            {
            case PMNONE:
                printf("Incompatible with PM windowing\n");
                break;

            case PMCOMP:
                printf("Compatible with PM windowing\n");
                break;

            case PMAPI:
                printf("Uses PM windowing API\n");
                break;

            default:
                printf("PM Error -- better check this Mike\n");
            }
        }
    }

    printf("Number of memory pages:         %#08lX (%lu)\n",
           lxhdrinfo->mpages, lxhdrinfo->mpages);
    printf("Initial CS:EIP:                 object %d  offset %#08lX\n",
           lxinfo->e32_startobj, lxinfo->e32_eip);
    printf("Initial SS:ESP:                 object %d  offset %#08lX\n",
           lxinfo->e32_stackobj, lxinfo->e32_esp);
    printf("Automatic data object:          %x (%lu)\n",
           lxhdrinfo->autodata, lxhdrinfo->autodata);
    if (lxinfo->e32_heapsize)
        printf("Extra heap allocation:          %#08lX (%lu) bytes\n",
               lxhdrinfo->heapsize, lxhdrinfo->heapsize);
    if (lxinfo->e32_stacksize)
        printf("Stack allocation:               %#08lX (%lu) bytes\n",
               lxhdrinfo->stacksize, lxhdrinfo->stacksize);

    // verbose output
    if (exehdrinfo->verbose)
    {
        // word order - pretty sure we know this one
        printf("Word Order:                     ");
        switch (lxinfo->e32_worder)
        {
        case E32LEWO:
            printf("Little Endian\n");
            break;

        case E32BEWO:
            printf("Big Endian\n");
            break;
        }

        // byte order - pretty sure we know this one
        printf("Byte Order:                     ");
        switch (lxinfo->e32_border)
        {
        case E32LEBO:
            printf("Little Endian\n");
            break;

        case E32BEBO:
            printf("Big Endian\n");
            break;
        }

        printf("Memory page size:               %#08lX (%lu) bytes\n",
               lxhdrinfo->pagesize, lxhdrinfo->pagesize);
        printf("Page shift alignment:           %#08lX (%lu)\n",
               lxhdrinfo->pageshift, lxhdrinfo->pageshift);
        printf("Number preload instance pages:  %#08lX (%lu)\n",
               lxhdrinfo->instpreload, lxhdrinfo->instpreload);
        printf("Number demand instance pages:   %#08lX (%lu)\n",
               lxhdrinfo->instdemand, lxhdrinfo->instdemand);
        printf("LX header offset from start     %#08lX (%lu)\n\n",
               lxhdrinfo->exthdroffset, lxhdrinfo->exthdroffset);

        uint32_t ldrcalc = lxhdrinfo->objtabsize + lxhdrinfo->objmapsize +
                           lxhdrinfo->rsrcsize + lxhdrinfo->ressize +
                           lxhdrinfo->entsize + lxhdrinfo->dirsize;

        uint32_t fixupcalc = lxhdrinfo->fpagetabsize + lxhdrinfo->frectabsize +
                             lxhdrinfo->importsize + lxhdrinfo->impprocsize;

        // ******** Start of Loader Section ********

        /* Just a quick check of header size.
         * 1. lxhdrinfo->ldrsize element
         * 2. Offset between lxhdrinfo->fpagetab - lxhdrinfo->objtab
         * 3. Add up all my calculation
         *
         * They should all be the same --- what I have observed is that
         * lxhdrinfo->ldrsize is wrong but offset and calc numbers match
         */

        // add up all my sections -- note, I do not use Offset of Per-Page
        // Checksum Table because I have not seen it used in all the OS/2
        // files I have scanned
        printf("-- Loader Section --\n");

        printf("Loader section size:            %#08lX (%lu) ",
               lxhdrinfo->ldrsize, lxhdrinfo->ldrsize);
        if (((lxhdrinfo->fpagetab - lxhdrinfo->objtab) - lxhdrinfo->ldrsize) == 0 &
            ldrcalc == lxhdrinfo->ldrsize)
            printf("Loader size matches\n");
        else
        {
            printf("!!!!! Loader size *mis-match* !!!!!\n");
            printf("!!!! ldrsize: %#08lX  offset: %#08lX  calc: %#08lX\n",
                   lxhdrinfo->ldrsize,
                   (lxhdrinfo->fpagetab - lxhdrinfo->objtab),
                   ldrcalc);
        }

        // end loader size check

        printf("Loader section checksum:        ");
        if (lxhdrinfo->ldrsum)
            printf("%#010lX\n", lxhdrinfo->ldrsum);
        else
            printf("No checksum\n");

        printf("Object Table:                   %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->objtabpos, lxhdrinfo->objtab, lxhdrinfo->objtabsize, lxhdrinfo->objtabsize);
        printf("Object Table Entries:           %#08lX (%lu)\n",
               lxhdrinfo->objcnt, lxhdrinfo->objcnt);

        printf("Object Page Table:              %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->objmappos, lxhdrinfo->objmap,
               lxhdrinfo->objmapcnt * sizeof(struct o32_map),
               lxhdrinfo->objmapcnt * sizeof(struct o32_map));
        printf("Object Page Table Entries:      %#08lX (%lu)\n",
               lxhdrinfo->objmapcnt, lxhdrinfo->objmapcnt);

        printf("Resource Table:                 %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->rsrcpos, lxhdrinfo->rsrctab,
               lxhdrinfo->rsrcsize, lxhdrinfo->rsrcsize);
        printf("Resource Table Entries:         %#08lX (%lu)  ",
               lxhdrinfo->rsrccnt, lxhdrinfo->rsrccnt);
        if (!lxhdrinfo->rsrccnt)
            printf("** No resource table.\n");
        else
            printf("\n");

        printf("Resident Names Table:           %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->residentpos, lxhdrinfo->restab,
               lxhdrinfo->ressize, lxhdrinfo->ressize);
        printf("Resident Table Entries          %#08lX (%lu) (module name not included)\n",
               lxhdrinfo->restabcount, lxhdrinfo->restabcount);

        printf("Entry Table:                    %#08lX (%#08lX) length %#08lX (%lu)\n",
               (lxhdrinfo->enttab ? lxhdrinfo->entrytabpos : lxhdrinfo->enttab),
               lxhdrinfo->enttab, lxhdrinfo->entsize, lxhdrinfo->entsize);

        printf("Module Directives Table:        %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->dirpos, lxhdrinfo->dirtab,
               lxhdrinfo->dirsize, lxhdrinfo->dirsize);
        printf("Module Directives Entries:      %#08lX (%lu)  ",
               lxhdrinfo->dircnt, lxhdrinfo->dircnt);
        if (!lxhdrinfo->dircnt)
            printf("** No directives table.\n");
        else
            printf("\n");

        printf("Per-Page Checksum Table:        %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->pagesumpos, lxhdrinfo->pagesum, 0, 0);

        printf("\n");

        // ******** Start of Fixup Section ********

        /* The Fixup Section must immediately follow the Loader Section in the
         * executable file. Although they are defined as two separate sections,
         * the OS/2 loader currently treats these two sections as one section
         */
        // Fixup Page Table  e32_fpagetab;   /* Offset of Fixup Page Table */
        // Fixup Record Table e32_frectab;    /* Offset of Fixup Record Table */
        // Import Module Name Table
        // Import Procedure Name Table
        printf("-- Fixup Section --\n");

        printf("Fixup section size:             %#08lX (%lu) ",
               lxhdrinfo->fixupsize, lxhdrinfo->fixupsize);
        if (fixupcalc == lxhdrinfo->fixupsize)
            printf("Fixup size matches\n");
        else
        {
            printf("!!!!! Fixup size *mis-match* !!!!!\n");
            printf("!!!! fixupsize: %#08lX  calc: %#08lX\n",
                   lxhdrinfo->fixupsize, fixupcalc);
        }

        printf("Fixup section checksum:         ");
        if (lxhdrinfo->fixupsum)
            printf("%#010lX\n", lxhdrinfo->fixupsum);
        else
            printf("No checksum\n");

        printf("Offset of Fixup Page Table:     %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->fpagetabpos, lxhdrinfo->fpagetab,
               lxhdrinfo->fpagetabsize, lxhdrinfo->fpagetabsize);

        printf("Offset of Fixup Record Table:   %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->frectabpos, lxhdrinfo->frectab,
               lxhdrinfo->frectabsize, lxhdrinfo->frectabsize);

        // Import modules -->
        printf("Imported Modules Name Table:    %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->importpos, lxhdrinfo->impmod,
               lxhdrinfo->importsize, lxhdrinfo->importsize);
        printf("Imported Modules:               %#08lX (%lu)\n",
               lxhdrinfo->impmodcnt, lxhdrinfo->impmodcnt);

        struct IMPORTMODS *tmpimport = lxhdrinfo->importlist;

        for (int i = 0; i < lxhdrinfo->importcount; i++)
        {
            printf("  %d - %s\n", (i + 1), tmpimport->importname);
            tmpimport = tmpimport->importnext;
        }
        // <-- end Import modules

        printf("Import Procedure Name Table:    %#08lX (%#08lX) length %#08lX (%lu)\n\n",
               lxhdrinfo->impprocpos, lxhdrinfo->impproc,
               lxhdrinfo->impprocsize, lxhdrinfo->impprocsize);

        printf("-- Data Section --\n");

        printf("Data Pages:                     %#08lX (%lu)\n",
               lxhdrinfo->datapage, lxhdrinfo->datapage);

        printf("Iterated Pages:                 %#08lX (%lu)\n",
               lxhdrinfo->itermap, lxhdrinfo->itermap);

        printf("Number of preload pages:        %#08lX (%lu)\n",
               lxhdrinfo->preload, lxhdrinfo->preload);

        printf("Non-resident Names Table:       %#08lX (%#08lX) length %#08lX (%lu)\n",
               lxhdrinfo->nrestab, lxhdrinfo->nrestab,
               lxhdrinfo->nrestabsize, lxhdrinfo->nrestabsize);
        printf("Non-resident Names checksum:    ");
        if (lxhdrinfo->nressum)
            printf("%#010lX\n", lxhdrinfo->nressum);
        else
            printf("No checksum\n");
        // restabcount

        printf("\n-- Debug Section --\n");
        printf("*Debug Information:             %#08lX length %#08lX (%lu)\n\n",
               lxhdrinfo->debuginfo, 0, 0);

        printf("Reserved words:\n");
        for (int x = 0; x < E32RESBYTES3; x++)
            printf(" %#02lX", lxhdrinfo->res3[x]);
        printf("\n");
    }

    if (lxhdrinfo->objcnt != 0)
    {
        struct LXOBJECTS *tmpobject = lxhdrinfo->objrec;

        printf("\nno.  virtual  virtual  map      map      flags\n");
        printf("     address  size     index    size\n");

        for (int x = 0; x < lxhdrinfo->objcnt; x++)
        {
            printf("%04x %08lx %08lx %08lx %08lx ",
                   x + 1,                   // number
                   tmpobject->o32_base,     // virtual address o32_base
                   tmpobject->o32_size,     // virtual size  o32_size
                   tmpobject->o32_pagemap,  // map index o32_pagemap
                   tmpobject->o32_mapsize); // map size o32_mapsize

            /*
             *  Format of O32_FLAGS(x)
             *
             *  High word of dword flag field is not used for now.
             *  Low word has the following format:
             *
             *               OBJTYPEMASK
             *                 0x0700
             *                 ------
             *  15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
             *   |  |  |  |     | | | | | | | | | | |
             *   |  |  |  |     | | | | | | | | | | +--- Readable Object
             *   |  |  |  |     | | | | | | | | | +----- Writeable Object
             *   |  |  |  |     | | | | | | | | +------- Executable Object
             *   |  |  |  |     | | | | | | | +--------- Resource Object
             *   |  |  |  |     | | | | | | +----------- Object is Discardable
             *   |  |  |  |     | | | | | +------------- Object is Shared
             *   |  |  |  |     | | | | +--------------- Object has preload pages
             *   |  |  |  |     | | | +----------------- Object has invalid pages
             *   |  |  |  |     | | +------------------- Object is permanent and swappable      X  8
             *   |  |  |  |     | +--------------------- Object is permanent and resident       X  9
             *   |  |  |  |     +----------------------- Object is permanent and long lockable  X 10
             *   |  |  |  +----------------------------- 16:16 alias required (80x86 specific)
             *   |  |  +-------------------------------- Big/Default bit setting (80x86 specific)
             *   |  +----------------------------------- Object is conforming for code (80x86 specific)
             *   +-------------------------------------- Object I/O privilege level (80x86 specific)
             */

            uint8_t indexobjflag = 0;

            char *tmpobjflag[15];

            if (tmpobject->o32_flags & NSEXRD)
                tmpobjflag[indexobjflag++] = "EXECUTABLE";

            if (tmpobject->o32_flags & OBJREAD)
                tmpobjflag[indexobjflag++] = "READABLE";

            if (tmpobject->o32_flags & OBJWRITE)
                tmpobjflag[indexobjflag++] = "WRITEABLE";

            if (tmpobject->o32_flags & OBJRSRC)
                tmpobjflag[indexobjflag++] = "RESOURCE";

            if (tmpobject->o32_flags & NSDISCARD)
                tmpobjflag[indexobjflag++] = "DISCARDABLE";

            if (tmpobject->o32_flags & NSSHARED)
                tmpobjflag[indexobjflag++] = "SHARED"; // X

            if (tmpobject->o32_flags & NSPRELOAD)
                tmpobjflag[indexobjflag++] = "PRELOAD";

            if (tmpobject->o32_flags & OBJINVALID)
                tmpobjflag[indexobjflag++] = "INVALID-PAGES";

            /** Took me a bit to figure below, know why? Because the OS/2 exehdr.exe is F'd up
             *
             * OBJTYPE
             *
             * 10  9  8
             *             OBJNONPERM     0x0000 NONPERMANENT zero in the .EXE but LINK386 uses 6
             *        X    OBJPERM        0x0100 PERMANENT
             *     X       OBJRESIDENT    0x0200 RESIDENT
             *     X  X    OBJCONTIG      0x0300 CONTIGUOUS
             *  X          OBJDYNAMIC     0x0400 DYNAMIC
             *  X  X       LNKNONPERM     0x0600 NONPERMANENT
             */

            uint32_t objtypeflg = (tmpobject->o32_flags & OBJTYPEMASK);

            switch (objtypeflg)
            {
            case OBJNONPERM:
                if (exehdrinfo->verbose)
                {
                    tmpobjflag[indexobjflag++] = "NONPERMANENT";
                }
                break;
            case OBJPERM:
                tmpobjflag[indexobjflag++] = "PERMANENT";
                break;
            case OBJRESIDENT:
                tmpobjflag[indexobjflag++] = "RESIDENT";
                break;
            case OBJCONTIG:
                tmpobjflag[indexobjflag++] = "CONTIGUOUS";
                break;
            case OBJDYNAMIC:
                tmpobjflag[indexobjflag++] = "DYNAMIC";
                break;
            case LNKNONPERM:
                if (exehdrinfo->verbose)
                {
                    tmpobjflag[indexobjflag++] = "NONPERMANENT";
                }
                break;
            } // end object type

            if (tmpobject->o32_flags & OBJMICRO)
                tmpobjflag[indexobjflag++] = "MICROKERNEL";

            if (tmpobject->o32_flags & OBJALIAS16)
                tmpobjflag[indexobjflag++] = "16:16 ALIAS";

            if (tmpobject->o32_flags & OBJBIGDEF)
                tmpobjflag[indexobjflag++] = "32-bit";

            if (tmpobject->o32_flags & OBJIOPL)
                tmpobjflag[indexobjflag++] = "CONFORMING";

            if (tmpobject->o32_flags & OBJIOPL)
                tmpobjflag[indexobjflag++] = "IOPL";

            for (int i = 0; i < indexobjflag; i++)
            {
                printf("%s", tmpobjflag[i]);
                if (i != (indexobjflag - 1))
                    printf(", ");
            }
            printf("\n");

            if (tmpobject->o32_mapsize != 0 & exehdrinfo->verbose)
            {
                char *indent_space = "          ";
                
                // dump obj page
                struct LXOBJPAGE *objpaglist = lxhdrinfo->objpagrec;

                printf("\n");
                printf("%s  map                physical    page\n", indent_space);
                printf("%s entry     offset     page @     size     flags\n", indent_space);

                for (int ii = 0; ii < tmpobject->o32_mapsize; ii++)
                {

                    printf("%s %04d %d\n", indent_space, ii + 1, tmpobject->o32_mapsize);
                }
                printf("\n");
            }

            tmpobject = tmpobject->nextobject;
        }

        // dump obj page
        struct LXOBJPAGE *objpaglist = lxhdrinfo->objpagrec;

        char *indent_space = "          ";
        printf("\n");
        printf("%s  map                physical    page\n", indent_space);
        printf("%s entry     offset     page @     size     flags\n", indent_space);

        for (int i = 0; i < lxhdrinfo->objmapcnt; i++)
        {
            printf("%s %04d     %#08lX   %#08lX  %#08lX  %#08lX\n",
                   indent_space,
                   objpaglist->o32_objpageindex,
                   objpaglist->o32_pagedataoffset,
                   objpaglist->o32_physicaladdress,
                   objpaglist->o32_pagesize,
                   objpaglist->o32_pageflags);

            objpaglist = objpaglist->nextobjpage;
        }

        printf("Diff: %lu\n", lxhdrinfo->frectab - lxhdrinfo->fpagetab);

    } // end object

    // just sum res and non-res entries
    int restotal = lxhdrinfo->restabcount + lxhdrinfo->nrestabcount;

    // remove verbose at final
    if (!exehdrinfo->verbose & restotal > 0)
    {
        struct RESTABLE *tmpobject = lxhdrinfo->restable;

        printf("\nExports:\n ord  type res  obj   offset   name\n");

        for (int x = 0; x < restotal; x++)
        {
            char *restype;
            unsigned long _offset;

            switch (tmpobject->entryinfo->type)
            {
            case ENTRY16:
                restype = "16";
                _offset = tmpobject->entryinfo->offset;
                break;
            case 2:
                restype = "CG";
                _offset = tmpobject->entryinfo->offset >> 16;
                break;
            case 3:
                restype = "32";
                _offset = tmpobject->entryinfo->offset;
                break;
            case ENTRYFWD:
                restype = "FW";
                _offset = tmpobject->entryinfo->offset;
                break;
            }

            // use 4, still figuring out the flags
            uint8_t indexentflag = 0;
            char *tmpentflag[4];

            if (tmpobject->entryinfo->flags & E32EXPORT) // exported entry
                if (tmpobject->entryinfo->type == ENTRYFWD)
                {
                    char fwdto[40];
                    char *importname;

                    struct IMPORTMODS *tmpimport = lxhdrinfo->importlist;

                    // go through import list to get forward mod
                    for (int i = 0; i < tmpobject->entryinfo->fwmodord; i++)
                    {
                        importname = tmpimport->importname;
                        tmpimport = tmpimport->importnext;
                    }

                    sprintf(fwdto, "forwarded to %s.%d",
                            importname,
                            tmpobject->entryinfo->offset);
                    _offset = 0; // FW offset 0
                    tmpentflag[indexentflag++] = fwdto;
                }
                else
                    tmpentflag[indexentflag++] = "exported";

            if (tmpobject->entryinfo->flags & E32SHARED) // uses shared data
                tmpentflag[indexentflag++] = "shared data";

            if (tmpobject->entryinfo->flags & E32PARAMS) // parameter word count
            {
                char wordparms[25];

                sprintf(wordparms, "%d parm wds", (tmpobject->entryinfo->flags >> 3));
                tmpentflag[indexentflag++] = wordparms;
            }

            printf(" %04d  %s  %s  %03d  %08lx  %-25s  ",
                   tmpobject->ordinal,
                   restype,
                   (tmpobject->type ? " N " : " R "),
                   tmpobject->entryinfo->object,
                   _offset,
                   tmpobject->resname);

            for (int x = 0; x < indexentflag; x++)
            {
                printf("%s", tmpentflag[x]);
                if (x != (indexentflag - 1))
                    printf(", ");
            }
            printf("\n");

            tmpobject = tmpobject->nextrestab;
        }
    }

    /*
        struct ENTRYLIST *entrylist = lxhdrinfo->entrylist;

        while (entrylist != NULL)
        {
            printf("ord: %d  obj: %d  type: %d  flags: %d  off: %#08lX",
                   entrylist->ordinal,
                   entrylist->object,
                   entrylist->type,
                   entrylist->flags,
                   entrylist->offset);
            if (entrylist->type == ENTRYFWD)
                printf("  FW: %d\n", entrylist->fwmodord);
            else
                printf("\n");

            entrylist = entrylist->nextentry;
        }
    */
    return;
}
