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

    switch (lxinfo->e32_border)
    {
    case E32LEBO:
        printf("Big Endian Byte Order\n");
        break;

    case E32BEBO:
        printf("Big Endian Byte Order\n");
        break;
    }

    switch (lxinfo->e32_worder)
    {
    case E32LEWO:
        printf("Little Endian Word Order\n");
        break;

    case E32BEWO:
        printf("Big Endian Word Order\n");
        break;
    }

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

    switch (lxinfo->e32_os)
    {
    case OS_UNKNOWN:
        printf("Operating System:  Unknown\n");
        break;

    case OS_OS2:
        printf("Operating System:  OS/2\n");
        break;

    case OS_WINDOWS:
        printf("Operating System:  Windows\n");
        break;

    case OS_DOS40X:
        printf("Operating System:  DOS 4.0x\n");
        break;

    case OS_WIN386:
        printf("Operating System:  Windows 386\n");
        break;
    }

    printf("in display\n");
    return;
}