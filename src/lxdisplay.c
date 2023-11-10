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

    printf("Number of memory pages:         %#08lx (%lu)\n",
           lxinfo->e32_mpages, lxinfo->e32_mpages);
    printf("Initial CS:EIP:                 object %d  offset %#08lx\n",
           lxinfo->e32_startobj, lxinfo->e32_eip);
    printf("Initial SS:ESP:                 object %d  offset %#08lx\n",
           lxinfo->e32_stackobj, lxinfo->e32_esp);
    printf("Automatic data object:          %x (%lu)\n",
           lxhdrinfo->autodata, lxhdrinfo->autodata);
    if (lxinfo->e32_heapsize)
        printf("Extra heap allocation:          %#08lx (%lu) bytes\n",
               lxinfo->e32_heapsize, lxinfo->e32_heapsize);
    if (lxinfo->e32_stacksize)
        printf("Stack allocation:               %#08lx (%lu) bytes\n",
               lxinfo->e32_stacksize, lxinfo->e32_stacksize);


    if (!exehdrinfo->verbose & lxhdrinfo->objtabcount != 0)
    {
        struct LXOBJECTS *tmpobject = lxhdrinfo->objrec;

        printf("\nno.  virtual  virtual  map      map      flags\n");
        printf("     address  size     index    size\n");

        for (int x = 0; x < lxhdrinfo->objtabcount; x++)
        {
            printf("%04x %08lx %08lx %08lx %08lx ",
                   x + 1,
                   tmpobject->o32_base,
                   tmpobject->o32_size,
                   tmpobject->o32_pagemap,
                   tmpobject->o32_mapsize);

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

            for (int x = 0; x < indexobjflag; x++)
            {
                printf("%s", tmpobjflag[x]);
                if (x != (indexobjflag - 1))
                    printf(", ");
            }
            printf("\n");

            tmpobject = tmpobject->nextobject;
        }
    }

    // just sum res and non-res entries
    int restotal = lxhdrinfo->restabcount + lxhdrinfo->nrestabcount;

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

    // *** just extra display only if verbose
    if (exehdrinfo->verbose)
    {
        // display OS type
        printf("Operating System:               ");
        switch (lxinfo->e32_os)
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

        // CPU compatability
        printf("CPU Type:                       ");
        switch (lxinfo->e32_cpu)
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
        printf("Module version                  %lu\n", lxinfo->e32_ver);
        printf("Page size:                      %#08lx (%lu) bytes\n",
               lxhdrinfo->pagesize, lxhdrinfo->pagesize);

        // Import modules -->
        printf("Import modules:\n");

        struct IMPORTMODS *tmpimport = lxhdrinfo->importlist;

        for (int i = 0; i < lxhdrinfo->importcount; i++)
        {
            printf("   %s\n", tmpimport->importname);
            tmpimport = tmpimport->importnext;
        }
        // <-- end Import modules

        printf("e32_pageshift                   %#08lx (%lu)\n",
               lxhdrinfo->fixupsize, lxhdrinfo->fixupsize);

        printf("Fix up section size             %#08lx (%lu)\n",
               lxhdrinfo->pageshift, lxhdrinfo->pageshift);

        printf("Fix up section size             %#08lx (%lu)\n",
               lxhdrinfo->fpagetab, lxhdrinfo->fpagetab);

        printf("Fix up section size             %#08lx (%lu)\n",
               lxhdrinfo->frectab, lxhdrinfo->frectab);

        printf("Import Module Name Table:\n");

        printf("   File Position                %#08lx\n",
               lxhdrinfo->importpos);
        printf("   Name Count                   %#04lx\n",
               lxhdrinfo->importcount);
        printf("   Size (bytes)                 %#04lx (%lu)\n",
               lxhdrinfo->importsize, lxhdrinfo->importsize);

        printf("Object Table:\n");
        printf("   File Position                %#08lx\n",
               lxhdrinfo->objtabpos);
        printf("   Object Count                 %#04lx\n",
               lxhdrinfo->objtabcount);
        printf("   Size (bytes)                 %#04lx (%lu)\n",
               lxhdrinfo->objtabsize, lxhdrinfo->objtabsize);

        printf("The EXE format level      %lu\n", lxinfo->e32_level);

        printf("e32_fixupsize        %#08lx (%lu)\n", lxinfo->e32_fixupsize, lxinfo->e32_fixupsize);
        printf("e32_fixupsum         %#08lx (%lu)\n", lxinfo->e32_fixupsum, lxinfo->e32_fixupsum);

        printf("e32_ldrsize          %#08lx (%lu)\n", lxinfo->e32_ldrsize, lxinfo->e32_ldrsize);
        printf("e32_ldrsum           %#08lx (%lu)\n", lxinfo->e32_ldrsum, lxinfo->e32_ldrsum);

        printf("e32_objmap           %#08lx (%lu)\n", lxinfo->e32_objmap, lxinfo->e32_objmap);
    }
    /*
        struct ENTRYLIST *entrylist = lxhdrinfo->entrylist;

        while (entrylist != NULL)
        {
            printf("ord: %d  obj: %d  type: %d  flags: %d  off: %#08lx",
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
