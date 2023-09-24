
#define INCL_DOSMISC

#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <unistd.h>
#include <malloc.h>
#include "version.h"

// not correct in exe386.h and not defined in basedev.h
// bug report submitted 16 Sep 23
#ifndef DWORD
typedef unsigned long WORD;
typedef unsigned short DWORD;
#endif
#include "exe386.h"
#include "exemisc.h"
#include "exeerr.h"

void findfiletype(EXEHDRINFO *exehdrinfo);
int getlxinfo(EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);
int exehdrmsg(unsigned long msgnum, int hdrdisp, int num_args, ...);

void prgheading(void);
void usagemsg(void);
void helpmsg(void);

extern void displaylx(EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);
extern int getlxinfo(EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo);

int main(int argc, char *argv[])
{
    int rc = 0; // return code
    int ch = 0; // getopt variable

    EXEHDRINFO exehdrinfo = {0};

    exehdrinfo.verbose = 0;

    // no args - print usage and exit
    if (argc == 1)
    {
        prgheading(); // display program heading
        usagemsg();
        // helpshort();
        exit(1);
    }

    /*
    Usage: EXEHDR [options] filename...
    Valid options are:
            /?
            /HEAP:(0H - ffffH)
            /HELP
            /MAX:(0H - ffffH)
            /MIN:(0H - ffffH)
            /NEWFILES
            /NOLOGO
            /PMTYPE:(PM | VIO | NOVIO | WINDOWAPI | WINDOWCOMPAT | NOTWINDOWCOMPAT)
            /RESETERROR
            /STACKDOS:(0H - ffffH)
            /STACKOS2:(0H - ffffffffH)
            /VERBOSE
    */

    // Get program arguments using getopt()
    while ((ch = getopt(argc, argv, "?h:H:n:m:M:N:p:P:r:R:s:S:vV")) != -1)
    {
        switch (ch)
        {
        case 'v':
        case 'V':
            exehdrinfo.verbose += 1;
            printf("VERBOSE\n");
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
    printf("Module:                         %s\n", exehdrinfo.infname);

    if (exehdrinfo.MZHeader)
        printf("\nMZ Signature Found [e_lfarlc]: 0x%02x\n",
               exehdrinfo.e_lfarlc);
    else
        printf("MZ Signature Not Found\n");

    if (exehdrinfo.hdrexttype)
    {
        if (exehdrinfo.MZHeader && exehdrinfo.hdrexttype == UKHEADER)
            printf("Probably a 16 bit DOS executable [e_lfarlc]: 0x%02X\n",
                   exehdrinfo.e_lfarlc);

        if (exehdrinfo.hdrexttype == LXHEADER)
        {
            printf("LX File type\n");
            if (exehdrinfo.LXOnly)
                printf("LX and no MZ\n");
        }

        // not supported - yet if ever
        if (exehdrinfo.hdrexttype == NEHEADER)
        {
            printf("NE File type\n");
            if (exehdrinfo.NEOnly)
                printf("NE and no MZ\n");
        }

        if (exehdrinfo.hdrexttype == PEHEADER)
            printf("PE File type\n");
        if (exehdrinfo.hdrexttype == LEHEADER)
            printf("LE File type\n");
        if (exehdrinfo.hdrexttype == ELHEADER)
            printf("ELF File type\n");
    }
    else
    {
        exehdrmsg(1124, 1, 0); // unknown file type
        exit(1);
    }

    // Enough of the playing around - I want to work on LX files
    if (exehdrinfo.hdrexttype == LXHEADER)
    {
        struct e32_exe *lxinfo = {0};

        // buffer to read in header
        char *lxheader = (char *)calloc(sizeof(struct e32_exe), sizeof(char));
        if (lxheader == NULL)
        {
            exehdrmsg(MEMALLOCERR, 1, 1, __LINE__);
            exit(1);
        }

        lxinfo = (struct e32_exe *)lxheader;

        getlxinfo(&exehdrinfo, lxinfo);

        displaylx(&exehdrinfo, lxinfo);
    }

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

    // set the structure to the memory buffer
    headermz = (struct exe_hdr *)header;

    exehdrinfo->LXOnly = 0; // yeah, going to use this later, make sure 0

    if (headermz->e_magic == MZHDRID || headermz->e_magic == ZMHDRID)
        exehdrinfo->MZHeader = 1;
    else
    {
        // I have not seen a LX file without MZ stub but the docs (rev 11)
        // states: "The LX module header may optionally be preceded by a DOS 2
        // compatible module header." Therefore, I assume an LX file can start
        // without MZ. So ... just in case:
        // set the header type, flag that it is LX only, and set an offset to
        // 0 for future stuff.
        if (headermz->e_magic == LXHDRID)
        {
            exehdrinfo->hdrexttype = LXHEADER;
            exehdrinfo->LXOnly = 1;
            exehdrinfo->exthdroffset = 0;

            // close up and get out
            fclose(fp);
            free(header);

            return;
        }

        // Okay, this is a bit odd because I cannot find it in any
        // docs, but the pmdll sources checks from NE being at the head
        // of the file implying no MZ stub? Anyway, no harm - no foul,
        // I will track it for reference because I probably will not
        // play with NE files
        if (headermz->e_magic == NEHDRID)
        {
            exehdrinfo->hdrexttype = NEHEADER;
            exehdrinfo->NEOnly = 1;
            exehdrinfo->exthdroffset = 0;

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
    // at the e_lfanew off set

    // So ... in the INF: Executable-File Header Format doc it reads:
    //
    // The word at offset 18h [e_lfarlc in structure] in the old-style .EXE
    // header contains the relative byte offset to the stub program's
    // relocation table. If this offset is 40h, then the double word at
    // offset 3Ch is assumed to be the relative byte offset from the
    // beginning of the file to the beginning of the segmented executable
    // header.
    //
    // I am going to track it just for reference
    exehdrinfo->e_lfarlc = headermz->e_lfarlc;

    unsigned long typeid = 0; // holds the type for read

    fseek(fp, headermz->e_lfanew, SEEK_SET);
    if (ferror(fp))
    {
        exehdrmsg(FILESEEKERR, 1, 1, __LINE__);
        exit(1);
    }

    fread(&typeid, sizeof(unsigned long), 1, fp);
    if (ferror(fp))
    {
        exehdrmsg(FILEREADERR, 1, 1, __LINE__);
        exit(1);
    }

    switch (typeid)
    {
    case LXHDRID:
        exehdrinfo->hdrexttype = LXHEADER;
        break;

    case NEHDRID:
        exehdrinfo->hdrexttype = NEHEADER;
        break;

    case PEHDRID:
        exehdrinfo->hdrexttype = PEHEADER;
        break;

    case LEHDRID:
        exehdrinfo->hdrexttype = LEHEADER;
        break;

    default:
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

    char dataarea[MSG_BUFFER];

    int *ivtable[9]; // plan for max
    unsigned long msglen;

    int val = 0;
    va_list ap;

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
