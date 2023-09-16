
#include <os2.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


#include "exe.h"
#include "newexe.h"
#include "exe386.h"

#include "exemisc.h"

int main(int argc, char *argv[])
{
    int rc = 0; // return code
    int ch = 0; // getopt variable

    EXEHDRINFO exehdrinfo = {0};

    struct exe_hdr *headermz = {0};

    // no args - print usage and exit
    if (argc == 1)
    {
        // prgheading(); // display program heading
        // helpshort();
        exit(1);
    }

    // Get program arguments using getopt()
    while ((ch = getopt(argc, argv, "vV")) != -1)
    {
        switch (ch)
        {
        case 'v':
            break;

        case 'V':
            break;

        default:
            printf("Bad args\n");
            exit(1);
            // ProgError(MKMSG_GETOPT_ERROR, "MKMSGD: Syntax error unknown option");
            break;
        }
    }

    if (optind == 1 || optind == 2)
    {
        // optind 1 should be input file
        strncpy(exehdrinfo.infile, argv[optind], strlen(argv[optind]));

        if (access(exehdrinfo.infile, F_OK) != 0)
            exit(1);

        _splitpath(exehdrinfo.infile,
                   exehdrinfo.indrive,
                   exehdrinfo.indir,
                   exehdrinfo.infname,
                   exehdrinfo.inext);

        optind++;

        if (optind != argc)
            // provide output file
            strncpy(exehdrinfo.outfile, argv[optind], strlen(argv[optind]));
        else
            // need to make an output file
            sprintf(exehdrinfo.outfile, "%s%s", exehdrinfo.infname, ".txt");
    }
    else
    {
        // prgheading(); // display program heading
        // helpshort();
        exit(1);
    }

    // check input == output file
    if (!strcmp(exehdrinfo.infile, exehdrinfo.outfile))
        exit(1);

    // ************ done with args ************

    printf("Input file       %s\n", exehdrinfo.infile);
    printf("Output file      %s\n", exehdrinfo.outfile);









    // open input file
    FILE *fp = fopen(exehdrinfo.infile, "rb");
    if (fp == NULL)
        return (1);

    // buffer to read in header
    char *header = (char *)calloc(sizeof(struct exe_hdr), sizeof(char));
    if (header == NULL)
        return (1);

    int read = fread(header, sizeof(char), sizeof(struct exe_hdr), fp);

    headermz = (struct exe *)header;

    if (headermz->e_magic == MZHDRID1 || headermz->e_magic == MZHDRID2)
        exehdrinfo.MZHeader = 1;

    if (exehdrinfo.MZHeader)
        printf("MZ Found\n");
    else
        printf("MZ Not Found\n");

    // close up and get out
    fclose(fp);
    free(header);

    return (0);
}
