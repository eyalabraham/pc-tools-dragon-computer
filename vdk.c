/*
 * VDK.c
 *
 * VDK disk image file parsing functions
 *
 */

#include    <stdint.h>
#include    <string.h>
#include    <assert.h>

#include    "utils.h"
#include    "vdk.h"

/*
 * Definitions
 */

/* Diskette geometry
 * Single-side, normal density.
 */
#define     TRACK_PER_DISK      40          // 0 to 39
#define     SEC_PER_TRACK       18          // 1 to 18
#define     SECTOR_SIZE         256         // Bytes
#define     BYTES_PER_TRACK     (SEC_PER_TRACK * SECTOR_SIZE)
#define     MAX_IMAGE_SIZE      (MAX_VDK_HEADER + (TRACK_PER_DISK * SEC_PER_TRACK * SECTOR_SIZE))
#define     MAX_VDK_HEADER      256
#define     FILE_NAME           8
#define     FILE_EXT            3

#define     LSN(t,s)            ((t * SEC_PER_TRACK) + (s - 1))

#define     DIR_TRACK           20
#define     DIR_BITMAP_SEC      1
#define     DIR_SEC             3
#define     DIR_BLOCKS          160         // Directory entries (0-159)

#define     CONT_BLOCK          0x01
#define     PROTECTED           0x02
#define     END_OF_DIR          0x08
#define     CONTINUED           0x20
#define     DELETED             0x80

/*
 * Types
 */
typedef struct __attribute__((packed))
{
    uint8_t     char_d;
    uint8_t     char_k;
    uint16_t    header_size;
    uint8_t     vdk_version;
    uint8_t     vdk_version_old;
    uint8_t     source_id;
    uint8_t     source_version;
    uint8_t     tracks;
    uint8_t     sides;
    uint8_t     flags;
    uint8_t     compression;
} disk_header_t;

typedef struct __attribute__((packed))
{
    uint16_t    logical_sector_num;
    uint8_t     contiguous_sectors;
} sector_allocation_tuple_t;

typedef struct
{
    int     lsn;
    int     bytes;
} sector_tuple_t;

/* When flags.0 == 0
 * The 25-byte block is a directory header for a file
 */
typedef struct __attribute__((packed))
{
    /* bit 7 Deleted - this entry may be reused
	 * bit 6 Unused
	 * bit 5 Continued - byte at offset 0x18 gives next entry number
	 * bit 4 Unused
	 * bit 3 End of Directory - no further entries need to be scanned
	 * bit 2 Unused
	 * bit 1 Protect Flag - file should not be overwritten
	 * bit 0 Continuation record - this entry is a Continuation Block
     */
    uint8_t     flags;
    char        file_name[FILE_NAME];
    char        file_ext[FILE_EXT];
    sector_allocation_tuple_t list[4];

    /* Bytes used in last sector (0x00 == 256 bytes) (flags.5==0) or
     * next directory entry num (0-159) (flags.5==1)
     */
    uint8_t     continued;
} directory_header_record_t;

/* When flags.0 == 1
 * The 25-byte block is a continuation list of file sector list
 */
typedef struct __attribute__((packed))
{
    /* bit 7 Deleted - this entry may be reused
	 * bit 6 Unused
	 * bit 5 Continued - byte at offset 0x18 gives next entry number
	 * bit 4 Unused
	 * bit 3 End of Directory - no further entries need to be scanned
	 * bit 2 Unused
	 * bit 1 Protect Flag - file should not be overwritten
	 * bit 0 Continuation record - this entry is a Continuation Block
     */
    uint8_t     flags;
    sector_allocation_tuple_t list[7];

    uint16_t    padding;

    /* Bytes used in last sector (0x00 == 256 bytes) (flags.5==0) or
     * next directory entry num (0-159) (flags.5==1)
     */
    uint8_t     continued;
} directory_list_record_t;

typedef struct __attribute__((packed))
{
    uint8_t     marker_55;
    uint8_t     file_type;
    uint16_t    load_addr;
    uint16_t    length;
    uint16_t    exec_addr;
    uint8_t     marker_aa;
} file_header_t;

/*
 * Static functions
 */
static int      load_disk_image(FILE *vdk_file, uint8_t *buffer);
static uint8_t *get_lsn_addr(int lsn);
static int      get_next_tuple(void **current_directory_record, int *lsn, int *contiguous_lsn_count);
static int      get_next_record(void **current_directory_record);
static int      get_lsn(void *directory_record, int tuple_index, int is_header_record);
static int      get_lsn_count(void *directory_record, int tuple_index, int is_header_record);
static int      dump_sector(int lsn, int bytes, int skip_seek);
static uint16_t swap_endian(uint16_t number);

/*
 * Globals
 */
static uint8_t          disk_image_buffer[MAX_IMAGE_SIZE];
static disk_header_t    disk_image_header;

/*
 * vdk_list()
 *
 * List files stored on the VDK disk image.
 * Output goes to stdout, errors to stderr.
 * 
 * Param:  Pointer to byte stream open file handle.
 * Return: Total number of file records found
 *
 */
int vdk_list(FILE *vdk_file, int show_errors)
{
    static char    *file_type_str[] = {"???", "BAS", "BIN", "???"};

    int     sector;
    int     dir_block;
    int     done;
    int     file_count = 0;
    char    file_name[FILE_NAME+1];
    directory_header_record_t  *file_directory_header;
    file_header_t              *file_header;

    print_err("loaded %d bytes\n", load_disk_image(vdk_file, disk_image_buffer));

    memcpy(&disk_image_header, disk_image_buffer, sizeof(disk_header_t));

    if ( disk_image_header.char_d != 'd' || 
         disk_image_header.char_k != 'k' || 
         disk_image_header.sides != 1 )
    {
        print_err("Bad VDK file format.\n");
        return -1;
    }

    //print_err("bitmap track 0x%04x\n", (disk_image_header.header_size + SECTOR_SIZE * ((VDK_DIR_TRACK * SEC_PER_TRACK) + (VDK_DIR_BITMAP_SEC - 1))));
    //print_err("directory track 0x%04x\n", (disk_image_header.header_size + SECTOR_SIZE * ((VDK_DIR_TRACK * SEC_PER_TRACK) + (VDK_DIR_SEC - 1))));
    //print_err("bitmap track 0x%04x\n", (SECTOR_SIZE * ((VDK_DIR_TRACK * SEC_PER_TRACK) + (VDK_DIR_BITMAP_SEC - 1))));
    //print_err("directory track 0x%04x\n", (SECTOR_SIZE * ((VDK_DIR_TRACK * SEC_PER_TRACK) + (VDK_DIR_SEC - 1))));

    done = 0;
    for ( sector = DIR_SEC; !done && sector <= SEC_PER_TRACK; sector++ )
    {
        file_directory_header = (directory_header_record_t *) get_lsn_addr(LSN(DIR_TRACK, sector));

        for ( dir_block = 0; dir_block < DIR_BLOCKS; dir_block++ )
        {
            if ( ((file_directory_header + dir_block)->flags & END_OF_DIR) )
            {
                done = 1;
                break;
            }

            if ( ((file_directory_header + dir_block)->flags & CONT_BLOCK) ||
                 ((file_directory_header + dir_block)->flags & DELETED)    )
                continue;

            /* File name and extension
             */
            file_count++;
            strncpy(file_name, (file_directory_header + dir_block)->file_name, FILE_NAME);
            file_name[FILE_NAME] = 0;
            print_out("VDK %-8s.", file_name);
            strncpy(file_name, (file_directory_header + dir_block)->file_ext, FILE_EXT);
            file_name[FILE_EXT] = 0;
            print_out("%-3s ", file_name);

            /* Get first LSN of file,
             * output file info
             */
            file_header = (file_header_t *) get_lsn_addr(swap_endian((file_directory_header + dir_block)->list[0].logical_sector_num));

            if ( file_header->file_type > 2 )
                file_header->file_type = 3;
            
            print_out("%s $%04x $%04x %5d ", file_type_str[file_header->file_type],
                                             swap_endian(file_header->load_addr),
                                             swap_endian(file_header->exec_addr),
                                             swap_endian(file_header->length));

            if ( ((file_directory_header + dir_block)->flags & PROTECTED) )
            {
                print_out("Protected");
            }

            print_out("\n");
        }
    }

    return file_count;
}

/*
 * vdk_extract()
 *
 * Search for file name stored on disk image and if found stream content to stdout.
 * Output errors to stderr.
 * 
 * Param:  Pointer to byte stream open file handle.
 * Return: Error (-1) or total number of file's bytes output.
 *
 */
int vdk_extract(FILE *vdk_file, const char *file_name, int show_errors)
{
    int     start_lsn, slsn;
    int     contiguous_lsn_count, clsn;
    int     bytes;
    int     done;
    int     sector;
    int     dir_block;
    int     skip_seek = sizeof(file_header_t);
    int     result = 0;
    char    file_spec[FILE_NAME+1+FILE_EXT+1] = {0};
    void   *directory_record;

    /* load VDK file  into buffer
     */
    print_err("loaded %d bytes\n", load_disk_image(vdk_file, disk_image_buffer));
    memcpy(&disk_image_header, disk_image_buffer, sizeof(disk_header_t));

    if ( disk_image_header.char_d != 'd' || 
         disk_image_header.char_k != 'k' || 
         disk_image_header.sides != 1 )
    {
        print_err("Bad VDK file format.\n");
        return -1;
    }

    /* Loop on directory records to find requested file
     */
    done = 0;
    for ( sector = DIR_SEC; !done && sector <= SEC_PER_TRACK; sector++ )
    {
        directory_record = (void *) get_lsn_addr(LSN(DIR_TRACK, sector));

        for ( dir_block = 0; dir_block < DIR_BLOCKS; dir_block++ )
        {
            if ( ((((directory_header_record_t *) directory_record) + dir_block)->flags & END_OF_DIR) )
            {
                done = 1;
                break;
            }

            if ( ((((directory_header_record_t *) directory_record) + dir_block)->flags & CONT_BLOCK) ||
                 ((((directory_header_record_t *) directory_record) + dir_block)->flags & DELETED)    )
                continue;

            /* Combine file name and extension
             */
            strncpy(file_spec, (((directory_header_record_t *) directory_record) + dir_block)->file_name, FILE_NAME);
            strncat(file_spec, ".", 1);
            strncat(file_spec, (((directory_header_record_t *) directory_record) + dir_block)->file_ext, FILE_EXT);

            /* If file was found then output bytes to stdout
             */
            if ( strncmp(file_spec, file_name, (FILE_NAME+1+FILE_EXT)) == 0 )
            {
                directory_record = (void *) ((directory_header_record_t *) directory_record + dir_block);
                
                result = get_next_tuple(&directory_record, &start_lsn, &contiguous_lsn_count);

                while ( result )
                {
                    slsn = start_lsn;
                    clsn = contiguous_lsn_count;

                    for ( int i = 0; i < clsn; i++ )
                    {
                        if ( i < (clsn - 1) )
                        {
                            bytes = SECTOR_SIZE;
                        }
                        else
                        {
                            result = get_next_tuple(&directory_record, &start_lsn, &contiguous_lsn_count);

                            if ( result || (((directory_list_record_t*) directory_record)->flags & CONTINUED) )
                            {
                                bytes = SECTOR_SIZE;
                            }
                            else
                            {
                                bytes = (int) ((directory_list_record_t*) directory_record)->continued;
                            }
                        }

                        //print_err("lsn=%d, bytes=%d\n", (slsn + i), bytes);

                        if ( dump_sector((slsn + i), bytes, skip_seek) == 0 )
                        {
                            print_err("Something wrong with lsn=%d, bytes=%d\n", (slsn + i), bytes);
                        }

                        skip_seek = 0;
                    }
                }

                done = 1;
            }
        }
    }

    return result;
}

/*
 * load_disk_image()
 *
 * read byte stream and load into disk image buffer
 * 
 * Param:  Pointer to byte stream open file handle, disk image buffer.
 * Return: Number of file's bytes loaded.
 *
 */
static int load_disk_image(FILE *vdk_file, uint8_t *buffer)
{
    int     bytes_loaded = 0;
    uint8_t byte;

    while ( bytes_loaded < MAX_IMAGE_SIZE )
    {
        if( fread(&byte, 1, 1, vdk_file) == 0 )
        {
            break;
        }

        buffer[bytes_loaded] = byte;
        bytes_loaded++;
    }

    return bytes_loaded;
}

/*
 * get_lsn_addr()
 *
 * Return pointer to a logical sector in disk image buffer
 * referenced by the logical sector number (LSN)
 * 
 * Param:  LSN number
 * Return: Pointer to first byte in LSN, '0' if error
 *
 */
static uint8_t *get_lsn_addr(int lsn)
{
    if ( lsn > (disk_image_header.tracks * SEC_PER_TRACK) )
        return 0;
    
    return &disk_image_buffer[(disk_image_header.header_size + SECTOR_SIZE * lsn)];
}

/*
 * get_next_tuple()
 *
 * Get the next 'start LSN' and 'LSN count' tuple from the directory record.
 * 
 * Param:  Pointer to file's directory record,
 *         pointer to tuple's LSN number and count of contiguous LSNs
 * Return: '0' if no more tuples, 'non-0' if valid tuple returned.
 *
 */
static int get_next_tuple(void **current_directory_record, int *lsn, int *contiguous_lsn_count)
{
    static int  tuple_index = 0;

    int     tuple_count;
    int     is_header_record;
    int     result = -1;

    is_header_record = (((directory_list_record_t *)(*current_directory_record))->flags & CONT_BLOCK) ? 0 : 1;

    tuple_count = is_header_record ? 4 : 7;
    *lsn = get_lsn(*current_directory_record, tuple_index, is_header_record);
    *contiguous_lsn_count = get_lsn_count(*current_directory_record, tuple_index, is_header_record);

    if ( *lsn == 0 && *contiguous_lsn_count == 0 )
    {
        result = 0;
    }
    else
    {
        tuple_index++;
        result = -1;

        if ( tuple_index > tuple_count )
        {
            tuple_index = 0;
            result = get_next_record(current_directory_record);
            if ( result )
            {
                *lsn = get_lsn(*current_directory_record, tuple_index, 0);
                *contiguous_lsn_count = get_lsn_count(*current_directory_record, tuple_index, 0);
                tuple_index++;
            }
            else
            {
                *lsn = 0;
                *contiguous_lsn_count = 0;
            }
        }
    }

    return result;
}

/*
 * get_next_record()
 *
 * Get the next directory record.
 * 
 * Param:  Pointer to file's current directory record pointer,
 * Return: '0' if no more records, 'non-0' if valid directory record is returned.
 *
 */
static int get_next_record(void **current_directory_record)
{
    int     result = 0;
    int     next_dir_record;

    if ( ((directory_list_record_t *)(*current_directory_record))->flags & CONTINUED )
    {
        next_dir_record = ((directory_list_record_t *)(*current_directory_record))->continued;
        *current_directory_record = get_lsn_addr(LSN(DIR_TRACK, DIR_SEC)) + next_dir_record * sizeof(directory_list_record_t);
        result = -1;
    }

    return result;
}

/*
 * get_lsn()
 *
 * Extract and return an LSN from the given directory record.
 * 
 * Param:  Pointer directory record, tuple index, header of continuation record indicator
 * Return: '0' if no more records, 'non-0' if valid directory record is returned.
 *
 */
static int get_lsn(void *directory_record, int tuple_index, int is_header_record)
{
    if ( is_header_record )
    {
        return swap_endian(((directory_header_record_t *)(directory_record))->list[tuple_index].logical_sector_num);
    }
    else
    {
        return swap_endian(((directory_list_record_t *)(directory_record))->list[tuple_index].logical_sector_num);
    }
}

/*
 * get_lsn_count()
 *
 * Extract and return the contiguous LSN count from the given directory record.
 * 
 * Param:  Pointer directory record, tuple index, header of continuation record indicator
 * Return: '0' if no more records, 'non-0' if valid directory record is returned.
 *
 */
static int get_lsn_count(void *directory_record, int tuple_index, int is_header_record)
{
    if ( is_header_record )
    {
        return ((directory_header_record_t *)(directory_record))->list[tuple_index].contiguous_sectors;
    }
    else
    {
        return ((directory_list_record_t *)(directory_record))->list[tuple_index].contiguous_sectors;
    }
}

/*
 * dump_sector()
 *
 * Dump sector byte content to 'stdout'.
 * Byte to skip at start of output allows skipping the first 6 bytes of the first LSN of a file,
 * which contain file header information.
 * 
 * Param:  LSN number, total byte count to output from LSN start, byte to skip at start of output
 * Return: Number of bytes output
 *
 */
static int dump_sector(int lsn, int bytes, int skip_seek)
{
    int         i;
    uint8_t    *logical_sector;

    //print_err("lsn=%d, bytes=%d, skip_seek=%d\n", lsn, bytes, skip_seek);

    if ( skip_seek > bytes )
    {
        return 0;
    }

    logical_sector = get_lsn_addr(lsn);

    if ( logical_sector == 0 )
    {
        return 0;
    }

    logical_sector += skip_seek;

    for ( i = 0; i < (bytes - skip_seek); i++)
    {
        print_out("%c", *logical_sector);
        logical_sector++;
    }

    return (bytes - skip_seek);
}
/*
 * swap_endian()
 *
 * Change endianess of 16-bit number
 * 
 * Param:  Number
 * Return: Number with swapped endianess
 *
 */
static uint16_t swap_endian(uint16_t number)
{
    uint16_t     temp;

    temp = (number << 8) & 0xff00;
    temp += (number >> 8) & 0x00ff;

    return temp;
}
