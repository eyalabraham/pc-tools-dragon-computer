/*
 * drdtok.c
 *
 * Dragon BASIC de-token'izer.
 * Convert tokenized BASIC file to plain ASCII
 * 
 * Basic program stored format:
 * <link><line number><statement>EOL
 * 
 *   <link>: 16-bit address of next line in memory
 *   <line number>: 16-bit line number
 *   <statement>: ASCII text and BASIC command tokens
 *   EOL: end-of-line 0x00
 *   EOP: end-of-program 0x0000
 *
 */

#include    <stdio.h>
#include    <stdlib.h>
#include    <stdint.h>
#include    <string.h>
#include    <getopt.h>

#include    "utils.h"
#include    "tokens.h"

/*
 * Definitions
 */
#define     TOK_END_OF_LINE     0x00
#define     TOK_IS_TOKEN        0x80
#define     TOK_FUNCTION_TOKEN  0xff

/*
 * Types
 */
typedef enum
{
    TOK_IDLE,
    TOK_ADDR,
    TOK_LINE_NUM,
    TOK_TEXT,
    TOK_FUNCTION,
} process_state_t;

 /*
 * main()
 *
 */
int main(int argc, char *argv[])
{
    uint8_t         byte;
    uint16_t        address = 0;
    uint16_t        line_num = 0;
    int             i = 0;

    process_state_t state = TOK_IDLE;

    for (;;)
    {
        if( fread(&byte, 1, 1, stdin) == 0 )
        {
            break;
        }

        switch ( state )
        {
            case TOK_IDLE:
                address = byte << 8;
                state = TOK_ADDR;
                break;

            case TOK_ADDR:
                address += byte;
                //print_err("address=0x%04x\n", address);
                i = 8;
                line_num = 0;
                state = TOK_LINE_NUM;
                break;

            case TOK_LINE_NUM:
                line_num += byte << i;
                i -= 8;
                if ( i < 0 )
                {
                    //print_err("line_num=%d\n", line_num);
                    print_out("%d ", line_num);
                    state = TOK_TEXT;
                }
                break;

            case TOK_TEXT:
                if ( byte == TOK_END_OF_LINE )
                {
                    /* End of Line
                     */
                    print_out("\n");
                    state = TOK_IDLE;
                }
                else if ( byte < TOK_IS_TOKEN )
                {
                    /* Plain ASCII test
                     */
                    print_out("%c", byte);
                }
                    /* Dragon BASIC token
                     */
                else if ( byte == TOK_FUNCTION_TOKEN )
                {
                    state = TOK_FUNCTION;
                }
                else
                {
                    if ( byte < (WORD_TOKENS + TOK_IS_TOKEN) )
                        print_out("%s", reserved_words[(byte-TOK_IS_TOKEN)]);
                }
                break;

            case TOK_FUNCTION:
                if ( byte < (FUNCTION_TOKENS + TOK_IS_TOKEN) )
                    print_out("%s", reserved_function[(byte-TOK_IS_TOKEN)]);
                
                state = TOK_TEXT;
                break;

            default:
                break;
        }
    }

    return 0;
}