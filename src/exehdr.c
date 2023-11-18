/****************************************************************************
 *
 *  exehdr.c -- Executable File Header Utility (EXEHDR) Clone
 *
 *  ========================================================================
 *
 *    Version 1.0       Michael K Greene <mikeos2@mail.com>
 *                      September 2023
 *
 *  ========================================================================
 *
 *  Description: Displays and modifies the contents of an executable-file
 *               header for OS/2 - ArcaOS files.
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
 ***************************************************************************
 *
 * exehdr flow:
 * 1. Get program args with some checks
 * 2. findfiletype( ) get header and file format
 * 3. display type of file (i.e. LX, PE, NE, MZ, ...)
 * 4. call header type routines
 * 5. the end
 *
 * exehdrmsg( ) gobal error routine
 *
 */

#define INCL_DOSMISC

#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include "version.h"
#include "exemisc.h"
#include "exeerr.h"

void findfiletype(EXEHDRINFO *exehdrinfo);
extern void processlx(EXEHDRINFO *exehdrinfo); // handles LX files

// global error display routine
int exehdrmsg(unsigned long msgnum, int hdrdisp, int num_args, ...);

void prgheading(void); // program main banner
void usagemsg(void);   // simple usage
void helpmsg(void);    // full help

int main(int argc, char *argv[])
{
    // int rc = 0; // return code
    int ch = 0; // getopt variable

    EXEHDRINFO exehdrinfo = {0};

    exehdrinfo.verbose = 0;
    exehdrinfo.dumpraw = 0;

    // no args - print usage and exit
    if (argc == 1)
    {
        prgheading(); // display program heading
        usagemsg();
        // helpshort();
        exit(1);
    }

    // Get program arguments using getopt()
    while ((ch = getopt(argc, argv, "?h:H:dDn:m:M:N:p:P:r:R:s:S:vV")) != -1)
    {
        switch (ch)
        {
        case 'v':
        case 'V':
            exehdrinfo.verbose += 1;
            break;

        case 'm':
        case 'M':
            // handle pmtype option - p option alone not supported
            if (strncmp(_strupr(optarg), "AX", 2) == 0)
            {
                printf("MAX\n");
                break;
            }

            // handle pmtype option - p option alone not supported
            if (strncmp(_strupr(optarg), "IN", 2) == 0)
            {
                printf("MIN\n");
                break;
            }

            exehdrmsg(1123, 1, 0);
            exit(1);

        case 'd':
        case 'D':
            exehdrinfo.dumpraw += 1;
            break;

        case 'n':
        case 'N':
            // handle nologo option
            if (strncmp(_strupr(optarg), "O", 2) == 0 ||
                strncmp(_strupr(optarg), "OLOGO", 5) == 0)
            {
                printf("NOLOGO\n");
                break;
            }

            // handle newfiles option
            if (strncmp(_strupr(optarg), "EWFILES", 7) == 0)
            {
                printf("NEWFILES\n");
                break;
            }

            exehdrmsg(1123, 1, 0);
            exit(1);

        case 'p':
        case 'P':
            // handle pmtype option
            if (strncmp(_strupr(optarg), "MTYPE", 5) == 0 ||
                strncmp(_strupr(optarg), ":", 1) == 0)
            {
                printf("PMTYPE\n");
                break;
            }

            exehdrmsg(1123, 1, 0);
            exit(1);

        case 'r':
        case 'R':
            // handle RESETERROR option
            if (strncmp(_strupr(optarg), "ESETERROR", 9) == 0 ||
                strncmp(_strupr(optarg), "E", 1) == 0)
            {
                printf("RESETERROR\n");
                break;
            }

            exehdrmsg(1123, 1, 0);
            exit(1);

        case 's':
        case 'S':
            // the old exehdr says not to use stack, but if
            // you do it is the same as stackdos
            if (strncmp(_strupr(optarg), "TACKDOS", 7) == 0 ||
                strncmp(_strupr(optarg), "TACK ", 5) == 0)
            {
                printf("STACKDOS\n");
                break;
            }

            if (strncmp(_strupr(optarg), "TACKOS2", 7) == 0)
            {
                printf("STACKOS2\n");
                break;
            }

            exehdrmsg(1123, 1, 0);
            exit(1);

        case 'h':
        case 'H':
            // handle heap option
            if (strncmp(_strupr(optarg), "EA", 2) == 0 ||
                strncmp(_strupr(optarg), "EAP ", 3) == 0)
            {
                printf("HEAP\n");
                break;
            }

            if (strncmp(_strupr(optarg), "ELP", 3) != 0)
            {
                exehdrmsg(1123, 1, 0);
                exit(1);
            }

        case '?':
            // to make things easier - if not heap then help
            prgheading(); // display program heading
            usagemsg();   // short usage message
            helpmsg();    // full option help

            exit(0);

        default:
            exehdrmsg(1123, 1, 0);
            exit(1);
        }
    }

    if (optind == 1 || optind == 2)
    {
        // optind 1 should be input file
        strncpy(exehdrinfo.infile, argv[optind], strlen(argv[optind]));

        if (access(exehdrinfo.infile, F_OK) != 0)
        {
            exehdrmsg(1130, 1, 0);
            exit(1);
        }

        _splitpath(exehdrinfo.infile,
                   exehdrinfo.indrive, // will be 0 if not provided
                   exehdrinfo.indir,   // will be 0 if not provided
                   exehdrinfo.infname,
                   exehdrinfo.inext);

        optind++;

        if (optind != argc)
            // provide output file
            strncpy(exehdrinfo.outfile, argv[optind], strlen(argv[optind]));
        else
            // need to make an output file -- !!! template - do I need output file?
            sprintf(exehdrinfo.outfile, "%s%s", exehdrinfo.infname, ".txt");
    }
    else
    {
        prgheading(); // display program heading
        usagemsg();

        exit(1); // better exh ?
    }

    // check input == output file
    if (!strcmp(exehdrinfo.infile, exehdrinfo.outfile))
        exit(1);

    // ************ done with args ************

    // determine file type processing - any error exits from
    // function so return void
    findfiletype(&exehdrinfo); // need error catch

    prgheading(); // display program heading

    // print LX header in display module
    if (exehdrinfo.hdrexttype != LXHEADER)
    {
        printf("Module:                         %s\n", exehdrinfo.infname);

        printf("Header type:                    ");
    }

    switch (exehdrinfo.hdrexttype)
    {

    case ELHEADER:
        printf("ELF header, not supported\n");
        exit(0);
        break; // just for looks

    case LEHEADER:
        printf("LE header, not supported\n");
        exit(0);
        break; // just for looks

    case PEHEADER:
        printf("PE header, not supported\n");
        exit(0);
        break; // just for looks

    case NEHEADER:
        if (exehdrinfo.NEOnly)
            printf("NE header without DOS stub\n");
        else
            printf("NE header with DOS stub (MZ)\n");
        break;

    case LXHEADER:
        // print LX header in display module
        break;

    case MZHEADER:
        if (exehdrinfo.MZOnly)
            printf("MZ header, DOS file\n");
        break;

    case UKHEADER:
        printf("Unknown header type (%d)\n", exehdrinfo.hdrexttype);
        exehdrmsg(1124, 1, 0); // unknown file type
        exit(1);

    // just catchall in case I screwed up
    default:
        printf("Something went wrong");
        exit(1);
    }

    // Enough of the playing around

    // *** perform LX header stuff
    if (exehdrinfo.hdrexttype == LXHEADER)
        processlx(&exehdrinfo);

    // *** perform NE header stuff
    if (exehdrinfo.hdrexttype == NEHEADER)
        printf("\nhere is where I will do NE stuff\n");

    // *** perform MZ header stuff
    if (exehdrinfo.hdrexttype == MZHEADER)
        printf("\nhere is where I may do MZ stuff\n");

    printf("\nDone\n");

    return (0);
}

/*************************************************************************
 * Function:  findfiletype( )
 *
 * Do a quick check of the input file to make sure it can be processed
 *
 * 1. Read in the file header
 * 2. Check for MZ header/stub
 * 3. Get offset to header type
 * 4. Determine actual file type
 *
 * Return:    returns error code or 0 for all good
 *************************************************************************/

// Note: WLO 1.0 DLLs magic is 0x5A4F - OZ

void findfiletype(EXEHDRINFO *exehdrinfo)
{
    struct exe_hdr *headermz = {0};

    // open input file
    FILE *fp = fopen(exehdrinfo->infile, "rb");
    if (fp == NULL)
    {
        exehdrmsg(FILEOPENERR, 1, 1, __LINE__);
        exit(1);
    }

    // buffer to read in header
    char *header = (char *)calloc(sizeof(struct exe_hdr), sizeof(char));
    if (header == NULL)
    {
        exehdrmsg(MEMALLOCERR, 1, 1, __LINE__);
        exit(1);
    }

    fread(header, sizeof(char), sizeof(struct exe_hdr), fp);
    if (ferror(fp))
    {
        exehdrmsg(FILEREADERR, 1, 1, __LINE__);
        exit(1);
    }

    // set the exe_hdr structure to the memory buffer
    headermz = (struct exe_hdr *)header;

    // yeah, going to use these later, make sure 0
    exehdrinfo->MZOnly = 0;
    exehdrinfo->LXOnly = 0;
    exehdrinfo->NEOnly = 0;

    // okay, check position 0x0000 for the magic num
    // 1. check for MZ which means DOS or DOS stub
    // 2. No MZ, check for straight LX or NE - for fun ELF
    //
    // To the best of my knowledge - PE always starts with stub

    if (headermz->e_magic == MZHDRID || headermz->e_magic == ZMHDRID)
        exehdrinfo->MZHeader = 1; // have DOS or DOS stub
    else
    {
        // No MZ, see if we are straight LX
        if (headermz->e_magic == LXHDRID)
        {
            exehdrinfo->hdrexttype = LXHEADER;
            exehdrinfo->LXOnly = 1;
            exehdrinfo->exthdroffset = 0; // LX header offset 0

            // close up and get out
            fclose(fp);
            free(header);

            return;
        }

        // No MZ or LX, see if we are straight NE
        if (headermz->e_magic == NEHDRID)
        {
            exehdrinfo->hdrexttype = NEHEADER;
            exehdrinfo->NEOnly = 1;
            exehdrinfo->exthdroffset = 0; // NE header offset 0

            // close up and get out
            fclose(fp);
            free(header);

            return;
        }

        // Just for fun - is it ELF?
        if (headermz->e_magic == ELHDRID &&
            header[2] == 'L' && header[2] == 'F')
        {
            exehdrinfo->hdrexttype = ELHEADER;

            // close up and get out
            fclose(fp);
            free(header);

            return;
        }
    }

    // the following reads in the actual type magic number
    // at the e_lfanew offset

    // So ... in the INF: Executable-File Header Format doc it reads:
    //
    // The word at offset 18h [e_lfarlc in structure] in the old-style .EXE
    // header contains the relative byte offset to the stub program's
    // relocation table. If this offset is 40h, then the double word at
    // offset 3Ch is assumed to be the relative byte offset from the
    // beginning of the file to the beginning of the segmented executable
    // header.

    // going to use this for MZ only files and try to avoid
    // some issues I have read about
    exehdrinfo->e_lfarlc = headermz->e_lfarlc; // "should be 0x40 if extended"

    uint16_t typeid = 0; // holds the type for read

    // seek to what should be start of extended header
    fseek(fp, headermz->e_lfanew, SEEK_SET);
    if (ferror(fp))
    {
        exehdrmsg(FILESEEKERR, 1, 1, __LINE__);
        exit(1);
    }

    // read what should be the magic of the extended header
    fread(&typeid, sizeof(uint16_t), 1, fp);
    if (ferror(fp))
    {
        exehdrmsg(FILEREADERR, 1, 1, __LINE__);
        exit(1);
    }

    // figure out the type of header
    switch (typeid)
    {
    case LXHDRID:
        exehdrinfo->hdrexttype = LXHEADER; // extended header LX
        break;

    case NEHDRID:
        exehdrinfo->hdrexttype = NEHEADER; // extended header NE
        break;

    case PEHDRID:
        exehdrinfo->hdrexttype = PEHEADER; // extended header PE
        break;

    case LEHDRID:
        exehdrinfo->hdrexttype = LEHEADER; // extended header LE
        break;

    default:
        // going to just
        if (exehdrinfo->MZHeader & (exehdrinfo->e_lfarlc == 0x40))
        {
            exehdrinfo->hdrexttype = MZHEADER;
            exehdrinfo->MZOnly = 1;
            exehdrinfo->exthdroffset = 0; // MZ header offset 0

            // close up and get out
            fclose(fp);
            free(header);

            return;
        }
        else
            exehdrinfo->hdrexttype = UKHEADER;

        break;
    }

    // save header offset
    exehdrinfo->exthdroffset = headermz->e_lfanew;

    // close up and get out
    fclose(fp);
    free(header);

    return;
}

/*
 * Program header - version info in version.h
 */

void prgheading(void)
{
    printf("\nOperating System/2 Executable File Header Utility (EXEHDR) Clone\n");
    printf("Version %s  Michael Greene <mikeos2@gmail.com>\n", SYSLVERSION);
    printf("Compiled with Open Watcom %d.%d  %s\n\n", OWMAJOR, OWMINOR, __DATE__);
}

/*
 * The simple usage message
 */

void usagemsg(void)
{
    printf("Usage: EXEHDR [options] filename...\n");
}

/*
 * Help message - matches original exehdr
 */

void helpmsg(void)
{
    printf("Valid options are:\n");
    printf("        /?\n");
    printf("        /HEAP:(0H - ffffH)\n");
    printf("        /HELP\n");
    printf("        /MAX:(0H - ffffH)\n");
    printf("        /MIN:(0H - ffffH)\n");
    printf("        /NEWFILES\n");
    printf("        /NOLOGO\n");
    printf("        /PMTYPE:(PM | VIO | NOVIO | WINDOWAPI | WINDOWCOMPAT | NOTWINDOWCOMPAT)\n");
    printf("        /RESETERROR\n");
    printf("        /STACKDOS:(0H - ffffH)\n");
    printf("        /STACKOS2:(0H - ffffffffH)\n");
    printf("        /VERBOSE\n");
}

/*************************************************************************
 * Function:  exehdrmsg( )
 *
 * So, I went to all that trouble fixing and updating mkmsgf and mkmsgd
 * why not use them?
 *
 * Return:    returns error code or 0 for all good
 *************************************************************************/

#define MSG_BUFFER 256

int exehdrmsg(unsigned long msgnum, int hdrdisp, int num_args, ...)
{
    unsigned long rc;

    char dataarea[MSG_BUFFER] = {0};

    //   int *ivtable[9]; // plan for max
    unsigned long msglen;

    //   int val = 0;
    //   va_list ap;

    // need check >9 num_args ?
    /*
        va_start(ap, num_args);
        for (int i = 0; i < num_args; i++)
        {
            printf("%d\n", va_arg(ap, int));
        }
        va_end(ap);
    */
    rc = DosGetMessage(0, (unsigned long)num_args, dataarea, MSG_BUFFER,
                       msgnum, "exh.msg", &msglen);

    if (hdrdisp)
        prgheading();

    if (rc == 0)
        printf("%s\n", dataarea);

    return 0;
}
