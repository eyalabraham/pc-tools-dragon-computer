/*
 * drext.c
 *
 * Extract a listing or a specific file given by <name> from a CAS or VDK disk image file.
 * The utility reads stdin and outputs the result to stdout with errors output to stderr.
 *
 * Usage: drext -l|-f <name>  -c|-d  [-e]
 *
 */

#include    <stdio.h>
#include    <stdlib.h>
#include    <string.h>
#include    <getopt.h>

#include    "utils.h"
#include    "cas.h"
#include    "vdk.h"

/*
 * Definitions
 */
#define     USAGE               "Usage: drext -l|-f <name>  -c|-d  [-e]"
#define     ARGC                3

#define     OPT_NONE            0
#define     OPT_LIST            1
#define     OPT_EXTRACT         2
#define     OPT_CAS             3
#define     OPT_VDK             4
#define     FILE_NAME_LEN       8
#define     FILE_EXTENSION      3
#define     NAME_EXT_SEP        1
#define     FILE_NAME_STRING    (FILE_NAME_LEN+NAME_EXT_SEP+FILE_EXTENSION)

/*
 * main()
 *
 */
int main(int argc, char *argv[])
{
    int     opt;
    int     source_type = OPT_NONE;
    int     action      = OPT_NONE;
    int     show_errors = 0;
    int     bad_args    = 0;
    char    filename[FILE_NAME_STRING+1] = {0};

    while ((opt = getopt(argc, argv, "elcdf:")) != -1 )
    {
        switch (opt)
        {
            case 'l':
                if ( action == OPT_NONE )
                    action = OPT_LIST;
                else
                    bad_args = 1;
                break;

            case 'f':
                if ( action == OPT_NONE )
                {
                    action = OPT_EXTRACT;
                    strncpy(filename, optarg, FILE_NAME_STRING);
                }
                else
                    bad_args = 1;
                break;

            case 'c':
                if ( source_type == OPT_NONE )
                    source_type = OPT_CAS;
                else
                    bad_args = 1;
                break;

            case 'd':
                if ( source_type == OPT_NONE )
                    source_type = OPT_VDK;
                else
                    bad_args = 1;
                break;
            
            case 'e':
                show_errors = 1;
                break;

            default:
                bad_args = 1;
        }
    }

    if ( bad_args || source_type == OPT_NONE || action == OPT_NONE || optind != argc )
    {
        print_err("%s\n", USAGE);
        return 1;
    }
    
    //print_err("source_type=%d (CAS=3, VDK=4)\n", source_type);
    //print_err("action=%d (LIST=1, EXTRACT=2)\n",action);
    //print_err("filename=%s\n", filename);
    //print_err("show_errors=%d\n", show_errors);

    if ( action == OPT_LIST && source_type == OPT_CAS )
        print_err("cas_list()=%d\n", cas_list(stdin, show_errors));
    else if ( action == OPT_EXTRACT && source_type == OPT_CAS )
        print_err("cas_extract()=%d\n", cas_extract(stdin, filename, show_errors));
    else if ( action == OPT_LIST && source_type == OPT_VDK )
        print_err("vdk_list()=%d\n", vdk_list(stdin, show_errors));
    else if ( action == OPT_EXTRACT && source_type == OPT_VDK )
        print_err("vdk_extract()=%d\n", vdk_extract(stdin, filename, show_errors));
    else
        print_err("Option error\n");

    return 0;
}
