#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <ctype.h>
#include <string.h>


enum operator
{
    OP_XOR
};


int gethexdigit(char digit)
{
    if( digit >= '0' && digit <= '9' )
        return digit - '0';
    if( digit >= 'A' && digit <= 'F' )
        return digit - 'A' + 0xA;
    if( digit >= 'a' && digit <= 'f' )
        return digit - 'a' + 0xA;

    return -1;
}


int counthexdigits(const char *str)
{
    int i;

    for( i=0; isxdigit(str[i]); i++ )
        ;
    if( i == 1 && (str[i] == 'x' || str[i] == 'X') )
        i=0;        // skip over "0x" as leading hex identifier

    return i;
}


int gethexbyte(char *str, int *idx)
{
    int result = 0;
    int digits = 0;


    if( !str || ! idx )
        return -1;
    
    if( counthexdigits(str+(*idx)) % 2 )
        digits++;   // insert leading 0 nibble

    while( str[*idx] )
    {
        if( gethexdigit(str[*idx]) >= 0 )
        {
            result *= 0x10;
            result += gethexdigit(str[*idx]);
            digits++;
        }
        else
            break;
        if( digits > 1 )
            return result;
        (*idx)++;
    }
    if( digits )
    {
        if( str[*idx] != 'x' || gethexdigit(str[(*idx)+1]) < 0 )
            return result;
    }

    return -1;
}


int getnexthexbyte(char *str, int *idx)
{
    int result = -1;

    if( !str || !idx )
        return -1;

    while( str[*idx] )
    {
        result = gethexbyte(str, idx);
        if( result >= 0 )
            break;
        (*idx)++;
    }

    return result;
}


int main(int argc, char **argv)
{
    const int alloc_blocksize = 32 * 1024;
    int num_bufs = 0;
    uint8_t **buf = NULL;
    int *buf_len = NULL;
    int *buf_alloced = NULL;
    int byteval;
    enum operator *op = NULL;
    int num_ops = 0;
    int i;
    int n;
    char *tok;
    int retval = -1;
    int tokidx;


    if( argc < 2 )
    {
        printf("usage: %s <hex_bytes> <operator> <hex_bytes>\n", argv[0]);
        printf("operators: XOR ^ (note: must use \"xor\" or \"^^\" in Windows)\n");
        printf("second pattern of hex bytes will be repeated to match length of first pattern.\n");

        goto cleanup_and_exit;
    }

    num_bufs = 1;
    buf = (uint8_t **)malloc(num_bufs * sizeof(uint8_t *));
    buf[num_bufs-1] = NULL;
    buf_len = (int *)malloc(num_bufs * sizeof(int));
    buf_len[num_bufs-1] = 0;
    buf_alloced = (int *)malloc(num_bufs * sizeof(int));
    buf_alloced[num_bufs-1] = 0;

    // read hex values into buffers
    for( i=1; i<argc; i++ )
    {
        tok = argv[i];
        for( tokidx = 0; tokidx<strlen(tok); tokidx++ )
        {
            if( tok[tokidx] == '^' || (tokidx > 1 && tolower(tok[tokidx-2])=='x' && tolower(tok[tokidx-1])=='o' && tolower(tok[tokidx])=='r' ) )
            {
                num_ops++;
                op = (enum operator *)realloc(op, num_ops * sizeof(enum operator));
                if( !op )
                {
                    printf("Error - out of memory allocating %lu bytes - aborting.\n", num_ops * sizeof(enum operator));
                    goto cleanup_and_exit;
                }
                op[num_ops-1] = OP_XOR;
                num_bufs++;
                buf = (uint8_t **)realloc(buf, num_bufs * sizeof(uint8_t *));
                if( !buf )
                {
                    printf("Error - out of memory allocating %lu bytes - aborting.\n", num_bufs * sizeof(uint8_t *));
                    goto cleanup_and_exit;
                }
                buf[num_bufs-1] = NULL;
                buf_len = (int *)realloc(buf_len, num_bufs * sizeof(int));
                if( !buf_len )
                {
                    printf("Error - out of memory allocating %lu bytes - aborting.\n", num_bufs * sizeof(int));
                    goto cleanup_and_exit;
                }
                buf_len[num_bufs-1] = 0;
                buf_alloced = (int *)realloc(buf_alloced, num_bufs * sizeof(int));
                if( !buf_alloced )
                {
                    printf("Error - out of memory allocating %lu bytes - aborting.\n", num_bufs * sizeof(int));
                    goto cleanup_and_exit;
                }
                buf_alloced[num_bufs-1] = 0;
                continue;
            }
            byteval = gethexbyte(tok, &tokidx);
            if( byteval < 0 )
                continue;
            if( buf_len[num_bufs-1] >= buf_alloced[num_bufs-1] )
            {
                buf_alloced[num_bufs-1] += alloc_blocksize;
                buf[num_bufs-1] = (uint8_t *)realloc(buf[num_bufs-1], buf_alloced[num_bufs-1]);
                if( !buf[num_bufs-1] )
                {
                    printf("Error - out of memory allocating %d bytes - aborting.\n", buf_alloced[num_bufs-1]);
                    goto cleanup_and_exit;
                }
            }
            buf[num_bufs-1][buf_len[num_bufs-1]++] = byteval;
        }
    }

    for( n=0; n<num_bufs; n++ )
    {
        printf("buf[%d]:", n);
        for( i=0; i<buf_len[n]; i++ )
        {
            printf(" %02X", buf[n][i]);
        }
        printf("\n");
        if( n < num_ops )
        {
            printf("   ");
            switch( op[n] )
            {
                case OP_XOR:
                    printf("XOR");
                    break;
            }
            printf("\n");
        }
    }

    for( n=0; n<num_bufs-1; n++ )
    {
        if( n >= num_ops )
            break;
        for( i=0; i<buf_len[n]; i++ )
        {
            switch( op[n] )
            {
                case OP_XOR:
                    buf[0][i] ^= buf[n+1][i % buf_len[n+1]];
                    break;
            }            
        }
    }

    printf("result:");
    for( i=0; i<buf_len[0]; i++ )
    {
        printf(" %02X", buf[0][i]);
    }
    printf("\n");


cleanup_and_exit:
    for( i=0; i<num_bufs; i++ )
    {
        if( buf[i] )
            free(buf[i]);
    }
    if( buf_len )
        free(buf_len);
    if( buf_alloced )
        free(buf_alloced);
    if( op )
        free(op);

    return retval;
}
