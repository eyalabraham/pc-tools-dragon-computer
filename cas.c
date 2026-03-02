/*
 * cas.c
 *
 * CAS file parsing functions
 *
 */

#include    <stdint.h>
#include    <string.h>

#include    "utils.h"
#include    "cas.h"

/*
 * Definitions
 */
#define     CAS_LEADER_BYTE         0x55
#define     CAS_TRAILER_BYTE        CAS_LEADER_BYTE
#define     CAS_SYNC_BYTE           0x3c

#define     CAS_BLOCK_NAME          0x00
#define     CAS_BLOCK_DATA          0x01
#define     CAS_BLOCK_EOF           0xff

#define     CAS_FILE_NAME_LENGTH    8
#define     CAS_FILE_TYPE_BASIC     0
#define     CAS_FILE_TYPE_DATA      1
#define     CAS_FILE_TYPE_CODE      2
#define     CAS_FILE_ASCII          0x00
#define     CAS_FILE_BINARY         0xff
#define     CAS_FILE_CONT           0x01
#define     CAS_FILE_GAPS           0xff

#define     CAS_MAX_BLOCK_LEN       255
#define     CAS_FILENAME_LEN        8

/*
 * Types
 */
typedef enum
{
    CAS_IDLE,
    CAS_LEADER,
    CAS_GET_BLOCK_TYPE,
    CAS_GET_BLOCK_LENGTH,
    CAS_GET_BLOCK_DATA,
    CAS_VERIFY_CHECKSUM,
    CAS_TRAILER,
} process_state_t;

typedef enum
{
    CAS_NAME_BLOCK,
    CAS_DATA_BLOCK,
} cas_block_state_t;

typedef enum
{
    CAS_PARSE_UNDEF = 99,
    CAS_PARSE_OK = 0,
    CAS_PARSE_EOF = -1,
    CAS_PARSE_ERR = -2,
} cas_parse_result_t;

typedef struct __attribute__((packed))
{
    char        cas_file_name[CAS_FILENAME_LEN];
    uint8_t     cas_file_id;        // 0=BASIC program, 1=Data file, 2=Binary file
    uint8_t     cas_ascii_flag;     // 0=Binary, 255=ASCII
    uint8_t     cas_gap_ind;        // 0=Continuous file, 255=file with gaps
    uint16_t    cas_exec_address;   // EXEC address of a binary file
    uint16_t    cas_load_address;   // load address of a binary file
} cas_name_block_t;

/*
 * Static functions
 */
static cas_parse_result_t cas_get_tape_block(FILE *cas_file, int *block_type, int *block_length, uint8_t *data, uint8_t *checksum);
static int cas_verify_checksum(uint8_t *data, int block_length, int block_type, uint8_t checksum);

/*
 * Globals
 */
static uint8_t  data[CAS_MAX_BLOCK_LEN];
static char    *file_type_str[] = {"BAS", "DAT", "BIN", "???"};

/*
 * cas_list()
 *
 * List files stored on CAS tape file.
 * Output goes to stdout, errors to stderr.
 * 
 * Param:  Pointer to byte stream open file handle.
 * Return: Total number of file records found
 *
 */
int cas_list(FILE *cas_file, int show_errors)
{
    cas_block_state_t   state = CAS_NAME_BLOCK;

    int         block_count = 0;
    int         byte_count = 0;
    int         file_count = 0;
    int         checksum_err = 0;

    int         block_type;
    int         block_length;
    uint8_t     checksum;

    cas_name_block_t *cas_name_block;

    cas_name_block = (cas_name_block_t *) data;

    while ( cas_get_tape_block(cas_file, &block_type, &block_length, data, &checksum) == CAS_PARSE_OK )
    {
        if ( !cas_verify_checksum(data, block_length, block_type, checksum) )
        {
            checksum_err = 1;
            //print_err("checksum_err in %d\n", block_count);
        }

        block_count++;
        switch ( state )
        {
            case CAS_NAME_BLOCK:
                if ( block_type == CAS_BLOCK_NAME )
                {
                    print_out("\n");

                    if ( cas_name_block->cas_file_id > 2 )
                        cas_name_block->cas_file_id = 3;
                    
                    print_out("CAS %8s --- %s $%04x $%04x ", cas_name_block->cas_file_name,
                                                             file_type_str[cas_name_block->cas_file_id],
                                                             cas_name_block->cas_load_address,
                                                             cas_name_block->cas_exec_address);
                    //print_err("block_type=%d '%s'\n", block_type, cas_name_block->cas_file_name);

                    byte_count = 0;
                    state = CAS_DATA_BLOCK; // next block expected is data or EOF
                }
                else
                {
                    if ( show_errors )
                        print_err("Skipped block=%d, block_type=%d\n", block_count, block_type);
                }
                break;
            
            case CAS_DATA_BLOCK:
                if ( block_type == CAS_BLOCK_DATA )
                {
                    byte_count += block_length;
                    //print_err("block_type=%d DATA\n", block_type);
                }
                else if ( block_type == CAS_BLOCK_NAME )
                {
                    print_out("%5d no EOF\n", byte_count); // 'no EOF' overrides Checksum error

                    if ( cas_name_block->cas_file_id > 2 )
                        cas_name_block->cas_file_id = 3;
                    
                    print_out("CAS %-8s --- %s $%04x $%04x ", cas_name_block->cas_file_name,
                                                           file_type_str[cas_name_block->cas_file_id],
                                                           cas_name_block->cas_load_address,
                                                           cas_name_block->cas_exec_address);
                    //print_err("block_type=%d '%s'\n", block_type, cas_name_block->cas_file_name);

                    byte_count = 0;
                    checksum_err = 0;
                    file_count++;
                    state = CAS_DATA_BLOCK;
                }
                else if ( block_type == CAS_BLOCK_EOF )
                {
                    print_out("%5d", byte_count);
                    //print_err("block_type=%d EOF\n", block_type);
                    if ( checksum_err )
                        print_out(" Checksum!\n");
                    
                    checksum_err = 0;
                    file_count++;
                    state = CAS_NAME_BLOCK;
                }
                else
                {

                }
                break;

            default:
                break;
        }
    }

    //print_err("result=%d\n", result);

    print_out("\n");
    return file_count;
}

/*
 * cas_extract()
 *
 * Search for file name stored on CAS file and if found stream content to stdout.
 * Output errors to stderr.
 * TODO: If file name string is of NULL length then output the first file found.
 * 
 * Param:  Pointer to byte stream open file handle.
 * Return: Error (-1) or total number of file's bytes output.
 *
 */
int cas_extract(FILE *cas_file, const char *file_name, int show_errors)
{
    cas_block_state_t   state = CAS_NAME_BLOCK;

    int         block_count = 0;
    int         byte_count = 0;
    int         done = 0;
    int         i;

    int         block_type;
    int         block_length;
    uint8_t     data[CAS_MAX_BLOCK_LEN];
    uint8_t     checksum;

    cas_name_block_t *cas_name_block;

    cas_name_block = (cas_name_block_t *) data;

    while ( !done && cas_get_tape_block(cas_file, &block_type, &block_length, data, &checksum) == CAS_PARSE_OK )
    {
        if ( !cas_verify_checksum(data, block_length, block_type, checksum) )
        {
            /* TODO: checksum error handling */
        }

        block_count++;
        //print_err("----- %d -----\n", block_count);

        switch ( state )
        {
            case CAS_NAME_BLOCK:
                if ( block_type == CAS_BLOCK_NAME )
                {
                    if ( strncmp(file_name, cas_name_block->cas_file_name, CAS_FILENAME_LEN) == 0 )
                    {
                        byte_count = 0;
                        state = CAS_DATA_BLOCK;
                    }
                    //print_err("block_type=%d '%s'\n", block_type, cas_name_block->cas_file_name);
                }
                else
                {
                    if ( show_errors )
                        print_err("Skipped block=%d, block_type=%d\n", block_count, block_type);
                }
                break;
            
            case CAS_DATA_BLOCK:
                if ( block_type == CAS_BLOCK_DATA )
                {
                    byte_count += block_length;
                    for ( i = 0; i < block_length; i++ )
                        print_out("%c", data[i]);
                    
                    //print_err("block_type=%d DATA\n", block_type);
                }
                else
                {
                    /* any other block type stops the output */
                    done = 1;
                }
                break;

            default:
                break;
        }
    }

    //print_err("result=%d\n", result);
    //print_err("file_name='%s' bytes=%d\n", file_name, byte_count);

    return byte_count;
}

/*
 * cas_get_tape_block()
 *
 * Parse CAS file data stream and extract blocks of data:
 * - Leader byte 0x55
 * - Sync byte 0x3c
 * - A block type byte: 0x00 = Namefile block, 0x01 = data block, 0xff = end of file block
 * - Block length byte
 * - Data (up to 255 bytes)
 * - Checksum: the sum of all data bytes plus block type and block length bytes
 * - Trailer byte 0x55
 * 
 * Block starts are marked with a Leader byte (0x55) and Sync byte (0x3c),
 * and end with a Trailer byte (0x55) after the checksum.
 * 
 * Param:  Byte stream open file handle, pointers to block parameters
 * Return: Success=0, parse errors<0
 *
 */
static cas_parse_result_t cas_get_tape_block(FILE *cas_file, int *block_type, int *block_length, uint8_t *data, uint8_t *checksum)
{
    static process_state_t state = CAS_IDLE;

    uint8_t             byte;
    int                 j = 0;
    cas_parse_result_t  result = CAS_PARSE_UNDEF;

    *block_type = CAS_BLOCK_EOF;
    *block_length = 0;
    memset(data, 0, CAS_MAX_BLOCK_LEN);
    *checksum = 0;

    for (;;)
    {
        if( fread(&byte, 1, 1, cas_file) == 0 )
        {
            result = CAS_PARSE_EOF;
            break;
        }

        switch ( state )
        {
            case CAS_IDLE:
                if ( byte == CAS_LEADER_BYTE )
                {
                    state = CAS_LEADER;
                }
                else
                {
                    /* Do nothing, discard */
                }
                break;

            case CAS_LEADER:
                if ( byte == CAS_LEADER_BYTE )
                {
                    /* Do nothing, discard */
                }
                else if ( byte == CAS_SYNC_BYTE )
                {
                    state = CAS_GET_BLOCK_TYPE;
                    //print_err("  Found SYNC\n");
                }
                else
                {
                    state = CAS_IDLE;
                }
                break;

            case CAS_GET_BLOCK_TYPE:
                *block_type = (int) byte;
                //print_err("  Block type: %d\n", *block_type);
                state = CAS_GET_BLOCK_LENGTH;
                break;

            case CAS_GET_BLOCK_LENGTH:
                *block_length = (int) byte;
                //print_err("  Block length: %d\n", *block_length);
                               
                if ( *block_length > 0 ) 
                    state = CAS_GET_BLOCK_DATA;
                else
                    state = CAS_VERIFY_CHECKSUM;
                break;

            case CAS_GET_BLOCK_DATA:
                data[j++] = byte;

                if ( j == *block_length )
                {
                    //print_err("  Read data block %d\n", j);
                    state = CAS_VERIFY_CHECKSUM;
                }
                break;

            case CAS_VERIFY_CHECKSUM:
                *checksum = byte;
                state = CAS_TRAILER;
                break;

            case CAS_TRAILER:
                if ( byte == CAS_TRAILER_BYTE )
                    result = CAS_PARSE_OK;
                else
                    result = CAS_PARSE_ERR;

                state = CAS_IDLE;
                break;
        }

        if ( result != CAS_PARSE_UNDEF )
            break;
    }

    return result;
}

/*
 * cas_verify_checksum()
 *
 * Calculate and check block checksum against tape checksum.
 * 
 * Param:  Pointer to data block, block length, and checksum.
 * Return: Checksum error=0, checksum ok=(-1)
 *
 */
static int cas_verify_checksum(uint8_t *data, int block_length, int block_type, uint8_t checksum)
{
    int     i;
    uint8_t check = 0;

    for ( i = 0; i < block_length; i++ )
        check += data[i];

    check += (uint8_t) block_length;
    check += (uint8_t) block_type;

    //print_err("check=0x%02x checksum=0x%02x block_length=%d\n", check, checksum, block_length);

    if ( check != checksum )
        return 0;

    return -1;
}
