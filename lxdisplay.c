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

void displaylx(EXEHDRINFO *exehdrinfo, struct e32_exe *lxinfo)
{
    printf("\nLX Information:\n\n");

    printf("Operating System:         ");
    switch (lxinfo->e32_os)
    {
    case OS_UNKNOWN:
        printf("Unknown\n");
        break;

    case OS_IBMOS2:
        printf("OS/2\n");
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

    printf("CPU Type:                 ");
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

    printf("Byte Order:               ");
    switch (lxinfo->e32_border)
    {
    case E32LEBO:
        printf("Little Endian\n");
        break;

    case E32BEBO:
        printf("Big Endian\n");
        break;
    }

    printf("Word Order:               ");
    switch (lxinfo->e32_worder)
    {
    case E32LEWO:
        printf("Little Endian\n");
        break;

    case E32BEWO:
        printf("Big Endian\n");
        break;
    }

    printf("The EXE format level      %lu\n", lxinfo->e32_level);
    printf("Module version            %lu\n", lxinfo->e32_ver);

    /*
     *  Format of E32_MFLAGS(x):
     *
     *  Low word has the following format:
     *
     *  15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
     *   |     |          | |     | | | |
     *   |     |          | |     | | | +------- Per-Process Library Initialization
     *   |     |          | |     | | +--------- SystemDLL (internal fixups discarded)
     *   |     |          | |     | +----------- No Internal Fixups for Module in .EXE
     *   |     |          | |     +------------- No External Fixups for Module in .EXE
     *   |     |          | +------------------- Incompatible with PM Windowing
     *   |     |          +--------------------- Compatible with PM Windowing
     *   |     |                                 Uses PM Windowing API
     *   |     +-------------------------------- Module not Loadable
     *   +-------------------------------------- Library Module
     */
    /*
     *  Format of E32_MFLAGS(x):
     *
     *  High word has the following format:
     *
     *  15 14 13 12 11 10 9 8 7 6 5 4 3 2 1 0  - bit no
     *                                    | |
     *                                    | +--- Protected memory library module
     *                                    +----- Device driver
     */

    printf("\nModule flags:  (0x%x)\n", lxinfo->e32_mflags);

    if (E32NOTP & lxinfo->e32_mflags)
        printf(" -Library Module - used as NENOTP\n");

    if (E32NOLOAD & lxinfo->e32_mflags)
        printf(" -Module not Loadable\n");

    if (E32PMAPI & lxinfo->e32_mflags)
        printf(" -Uses PM Windowing API\n");

    if (E32PMW & lxinfo->e32_mflags)
        printf(" -Compatible with PM Windowing\n");

    if (E32NOPMW & lxinfo->e32_mflags)
        printf(" -Incompatible with PM Windowing\n");

    if (E32NOEXTFIX & lxinfo->e32_mflags)
        printf(" -NO External Fixups in .EXE\n");

    if (E32NOINTFIX & lxinfo->e32_mflags)
        printf(" -NO Internal Fixups in .EXE\n");

    if (E32SYSDLL & lxinfo->e32_mflags)
        printf(" -System DLL, Internal Fixups discarded\n");

    if (E32LIBINIT & lxinfo->e32_mflags)
        printf(" -Per-Process Library Initialization\n");

    if (E32LIBTERM & lxinfo->e32_mflags)
        printf(" -Per-Process Library Termination\n");

    if (E32APPMASK & lxinfo->e32_mflags)
        printf(" -Application Type Mask\n");

    if (E32PROTDLL & lxinfo->e32_mflags)
        printf(" -Protected memory library module (1)\n");

    if (E32DEVICE & lxinfo->e32_mflags)
        printf(" -Device driver\n");

    if (E32MODEXE & lxinfo->e32_mflags)
        printf(" -EXE type file\n");

    if (E32MODDLL & lxinfo->e32_mflags)
        printf(" -DLL type file\n");

    if (E32MODPROTDLL & lxinfo->e32_mflags)
        printf(" -Protected memory library module (2)\n");

    if (E32MODPDEV & lxinfo->e32_mflags)
        printf(" -Physical device driver\n");

    if (E32MODVDEV & lxinfo->e32_mflags)
        printf(" -Virtual device driver\n");

    if (E32MODMASK & lxinfo->e32_mflags)
        printf(" -Module type mask\n");


    return;
}
