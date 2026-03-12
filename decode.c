#include <stdio.h>
#include <unistd.h>   // for usleep()
#include "decode.h"
#include "types.h"
#include <string.h>
#include"common.h"
d_Status open_decode_files(decodeInfo *decInfo)
{
    decInfo->fptr_stego_image = fopen(decInfo->stego_image_fname, "r");// Open stego image file in read mode
    if (decInfo->fptr_stego_image == NULL) // Do Error handling
    {
        perror("fopen");
        fprintf(stderr, "\33[31;1mERROR: Unable to open file %s\n\33[0m", decInfo->stego_image_fname); //print the error message
        return d_failure;
    }
   // printf("Decoding file: %s\n", decInfo->stego_image_fname);
    return d_success;
}
d_Status read_and_validate_decode_args(int argc, char *argv[], decodeInfo *decInfo)
{
    if(argc<3 || argc>4)
    {
        printf("\33[31;1mERROR: Insufficient arguments\n\33[0m");
        return d_failure;
    }
    else
    {
        if (argv[2] == NULL)
        {
            printf("\33[31;1mERROR:Stego image not provided\n\33[0m");
            return d_failure;
        }
        if(strstr(argv[2],".bmp")==NULL)
        {
            printf("\33[31;1mERROR: Invalid Stego Image File Format, Only .bmp files are supported\n\33[0m");
            return d_failure;
        }
        else
        {
            decInfo->stego_image_fname=argv[2]; //stego image file name
            if(argc==4)
            {
                decInfo->op_secret_fname=argv[3];//output secret file name
            }
            else
            {
                decInfo->op_secret_fname="dec_secret"; //default output secret file name
            }
        }
    }
    return e_success;
}
d_Status Skip_copy_bmp_header(FILE *fptr_stego_image)
{
    if(fseek(fptr_stego_image,54,SEEK_SET)!=0) //move the file pointer by 54 bytes
    {
        return d_failure;
    }
    else
    {
        return d_success;
    }
}
d_Status decode_lsb_to_byte(char *data, char *image_buffer)
{
    *data=0; //initialize data to 0
    for(int i=0;i<8;i++)
    {
        *data = (*data << 1) | (image_buffer[i] & 1u); //get the lsb of image_buffer and store it in data
    }
    return d_success;
}
d_Status decode_image_into_data(char *data, int size,FILE *fptr_stego_image)
{
    char d_buffer[8];
    for(int i=0;i<size;i++) //loop size times
    {
        if (fread(d_buffer,1,8, fptr_stego_image) != 8) //read 8 bytes from stego image
        {
            printf("\33[31;1mERROR: Unexpected end of stego image\n\33[0m");
            return d_failure;
        }
        decode_lsb_to_byte(&data[i],d_buffer); //function call to decode lsb to byte to store the byte in data[i]
    }
    return d_success;
}
d_Status decode_magic_string(decodeInfo *decInfo)
{
    char input_magic_string[10];
    printf("\33[34;1mEnter the password [MAGIC STRING] to decode the secret data: \33[0m");
    scanf("%8[^\n]",input_magic_string); //read the input magic string from user
    if(decode_image_into_data(decInfo->magic_string,strlen(MAGIC_STRING),decInfo->fptr_stego_image)==d_failure) //function call to decode image into data
    {
        printf("\33[31;1mERROR: Failed to decode magic string\n\33[0m");
        return d_failure;
    }
    decInfo->magic_string[strlen(MAGIC_STRING)]='\0'; //null terminate the magic string
    if(strcmp(decInfo->magic_string,MAGIC_STRING)==0 && strcmp(input_magic_string,decInfo->magic_string)==0 ) //compare the decoded magic string with the input magic string
    {
        printf("\33[32;1mSUCCESS: Password [MAGIC STRING] Matched\n\33[0m");
    }
    else
    {
        printf("\33[31;1mERROR: Password [MAGIC STRING] is Incorrect\n\33[0m");
        return d_failure;
    }  
  return d_success;
}


d_Status decode_lsb_to_size(int *data, char *image_buffer)
{
    *data = 0; //initialize data to 0

    for (int i = 0; i < 32; i++) //loop for 32 bits
    {
        *data = (*data << 1) | (image_buffer[i] & 1u); //get the lsb of image_buffer and store it in data
    }

    return d_success;
}

d_Status decode_secret_file_extn_size(decodeInfo *decInfo)
{
    //printf("Offset before extn size = %ld\n",ftell(decInfo->fptr_stego_image));
    char buffer[32];
    if(fread(buffer,1,32,decInfo->fptr_stego_image) != 32) //read 32 bytes from stego image
    {
        printf("\33[31;1mERROR: Unexpected end of stego image\n\33[0m");
        return d_failure;
    }
    decode_lsb_to_size(&decInfo->extn_size, buffer); //function call to decode lsb to size
   // printf("Decoded extn_size = %d\n", decInfo->extn_size);
   if (decInfo->extn_size <= 0 || decInfo->extn_size > 10) //validate extension size
    {
        printf("\33[31;1mERROR: Invalid extension size detected\n\33[0m");
        return d_failure;
    }

    return d_success;
}

d_Status decode_secret_file_extn(decodeInfo *decInfo)
{
    if(decode_image_into_data(decInfo->op_extn_secret_file,decInfo->extn_size,decInfo->fptr_stego_image)==d_success)
    {
        decInfo->op_extn_secret_file[decInfo->extn_size]='\0'; //null terminate the extension string
        return d_success;
    }
}
d_Status decode_secret_file_size(decodeInfo *decInfo)
{
    char buffer[32]; //buffer to hold the size data
    int size; //variable to hold the secret file size

    if(fread(buffer, 1, 32, decInfo->fptr_stego_image) != 32)
    {
        printf("\33[31;1mERROR: Unexpected end of stego image\n\33[0m");
        return d_failure;
    }
    decode_lsb_to_size(&size, buffer); //function call to decode lsb to size
    decInfo->size_secret_file = size; //store the size in decodeInfo structure
   // printf("Decoded secret file size = %ld\n", decInfo->size_secret_file);


    return d_success;
}
d_Status decode_secret_file_data(decodeInfo *decInfo)
{
    char byte; //variable to hold the decoded byte
    char image_buffer[8]; //buffer to hold 8 bytes from stego image

    for (int i = 0; i < decInfo->size_secret_file; i++)
    {
        if(fread(image_buffer, 1, 8, decInfo->fptr_stego_image) != 8) //read 8 bytes from stego image
        {
            printf("\33[31;1mERROR: Unexpected end of stego image\n\33[0m");
            return d_failure;
        }
        decode_lsb_to_byte(&byte, image_buffer); //function call to decode lsb to byte
        if(fwrite(&byte, 1, 1, decInfo->fptr_secret) != 1) //write the decoded byte to secret file
        {
            printf("\33[31;1mERROR: Failed to write to secret file\n\33[0m");
            return d_failure;
        }
    }

    return d_success;
}
void close_decode_files(decodeInfo *decInfo)
{
    if (decInfo->fptr_stego_image) //check for stego image file pointer
        fclose(decInfo->fptr_stego_image); //close stego image file

    if (decInfo->fptr_secret) //check for secret file pointer
        fclose(decInfo->fptr_secret); //close secret file
}
void reveal_secret_message(const char *filename) //function definition
{
    FILE *fp = fopen(filename, "r");

    if (fp == NULL)
    {
        printf("\nERROR: Could not open decoded secret file\n");
        return;
    }

    usleep(400000);// Small delay before printing the message
    printf("\033[1;36m🔓 SECRET MESSAGE:\n\033[0m");

    char ch;
    while ((ch = fgetc(fp)) != EOF)
    {
        printf("%c", ch);
        fflush(stdout);     // force print immediately
        usleep(90000);      // 90 ms delay (typing effect)
    }
    fclose(fp);
}
d_Status do_decoding(decodeInfo *decInfo)
{
    decInfo->fptr_stego_image = NULL; //initialize file pointers to NULL
    decInfo->fptr_secret = NULL; //initialize file pointers to NULL
    if(open_decode_files(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to open files\n\33[0m");
        close_decode_files(decInfo); //close any opened files
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: All files opened successfully\n\33[0m");
    }
    //skip bmp header
    if(Skip_copy_bmp_header(decInfo->fptr_stego_image)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to skip BMP header\n\33[0m");
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Skipped BMP header successfully\n\33[0m");
    } 
    //decode magic string
    if(decode_magic_string(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to decode Magic String\n\33[0m");
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Decoded Magic String successfully\n\33[0m");
    }
    //decode secret file extension size
    if(decode_secret_file_extn_size(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to decode secret file extension size\n\33[0m");
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Decoded secret file extension size successfully\n\33[0m");
    }
    //decode secret file extension
    if(decode_secret_file_extn(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to decode secret file extension\n\33[0m");
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Decoded secret file extension successfully\n\33[0m");
    }
    char outname[100]; //buffer to hold the output secret file name
    strcpy(outname, decInfo->op_secret_fname); //copy the output secret file name
    strcat(outname, decInfo->op_extn_secret_file); //concatenate the extension to the output secret file name
    decInfo->op_secret_fname = outname; //update the output secret file name
    //printf("Output secret file name : %s",decInfo->op_secret_fname);
    if((decInfo->fptr_secret=fopen(decInfo->op_secret_fname,"w"))==NULL) //open the output secret file in write mode
    {
        printf("\33[31;1mERROR: Failed to open output secret file\n\33[0m");   
        close_decode_files(decInfo); //close opened files
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Output secret file opened successfully\n\33[0m");
    }
    //decode secret file size
    if(decode_secret_file_size(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to decode secret file size\n\33[0m");    
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Decoded secret file size successfully\n\33[0m");
    }
    //decode secret file data
    if(decode_secret_file_data(decInfo)==d_failure)
    {
        printf("\33[31;1mERROR: Failed to decode secret file data\n\33[0m");    
        close_decode_files(decInfo);
        return d_failure;
    }
    else
    {
        printf("\33[32;1mSUCCESS: Decoded secret file data successfully\n\33[0m");
        printf("\n\33[32;1mSUCCESS: Decoding completed successfully\n\33[0m\n");
        //printf("DEBUG: Secret file = %s\n", decInfo->op_secret_fname);
        fclose(decInfo->fptr_secret); //close the secret file
        decInfo->fptr_secret=NULL; // Close the secret file before revealing the message
        reveal_secret_message(decInfo->op_secret_fname); //reveal the secret message
    }
    close_decode_files(decInfo); //close opened files
    return d_success;
}