#ifndef DECODE_H
#define DECODE_H

#include "types.h" // Contains user defined types

/* 
 * Structure to store information required for
 * encoding secret file to source Image
 * Info about output and intermediate data is
 * also stored
 */

#define MAX_SECRET_BUF_SIZE 1
#define MAX_IMAGE_BUF_SIZE (MAX_SECRET_BUF_SIZE * 8)
#define MAX_FILE_SUFFIX 5
typedef struct _decodeInfo
{
    //source data we dont need thats why we deleted that members of source 
    char *op_secret_fname; //output secret file name
    FILE *fptr_secret;
    char op_extn_secret_file[MAX_FILE_SUFFIX];
    char op_secret_data[MAX_SECRET_BUF_SIZE];
    long size_secret_file;
    int extn_size;
    char magic_string[MAX_FILE_SUFFIX];
    /* Stego Image Info */
    char *stego_image_fname; //stego image file name
    FILE *fptr_stego_image; //file pointer to stego image

} decodeInfo;


/* decoding function prototype */
/* Read and validate Encode args from argv */
d_Status read_and_validate_decode_args(int argc, char *argv[], decodeInfo *decInfo);

/* Perform the encoding */
d_Status do_decoding(decodeInfo *decInfo);

/* Get File pointers for i/p and o/p files */
d_Status open_decode_files(decodeInfo *decInfo); //only one file we will open that is stego.bmp another one we did'nt get the extension name
//after decoding magic string comparison should be performed 
/* skip bmp image header */
d_Status Skip_copy_bmp_header(FILE *fptr_dest_image); //use fseek

/* read Magic String */
d_Status decode_magic_string(decodeInfo *decInfo);//deleted const char*magic string argument 
/* decode secret file extension size*/
d_Status decode_secret_file_extn_size(decodeInfo *decInfo);
/* decode secret file extenstion */
d_Status decode_secret_file_extn(decodeInfo *decInfo);
/*concatinate and open the output file*/

/* decode secret file size */
d_Status decode_secret_file_size(decodeInfo *decInfo);

/* decode secret file data*/
d_Status decode_secret_file_data(decodeInfo *decInfo);
/*using the file pointer i need to read from stego and write the data into output*/

/* decode function, which does the real encoding */
d_Status decode_image_into_data(char *data, int size,FILE *fptr_stego_image); //decode stego 
/*need to check in decode magic string their only
after getting #* going to store data (magic stirng  extn secret)*/

/* decode a LSB of image into byte*/
d_Status decode_lsb_to_byte(char *data, char *image_buffer); //cgar decode_lsb_to_byter(char *image buffer)
/*going to store the lsb to a char byte of data 
return particular character
 */

d_Status decode_lsb_to_size(int *data, char *image_buffer);
/*decode a LSB of image into size*/
void close_decode_files(decodeInfo *decInfo);
/*close files if any one of function fails*/
void reveal_secret_message(const char *filename);
#endif