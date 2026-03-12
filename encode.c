#include <stdio.h>
#include "encode.h"
#include "types.h"
#include <string.h>
#include"common.h"
/* Function Definitions */

/* Get image size
 * Input: Image file ptr
 * Output: width * height * bytes per pixel (3 in our case)
 * Description: In BMP Image, width is stored in offset 18,
 * and height after that. size is 4 bytes
 */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height; 
    // Seek to 18th byte
    fseek(fptr_image, 18, SEEK_SET); //move the file pointer to 18th byte

    // Read the width (an int)
    fread(&width, sizeof(int), 1, fptr_image); //read 4 bytes of width
    printf("\33[32;1mwidth =\33[0m %u\n", width);

    // Read the height (an int)
    fread(&height, sizeof(int), 1, fptr_image);
    printf("\33[32;1mheight =\33[0m %u\n", height);
    if (width == 0 || height == 0) //invalid dimensions
    {
        printf("\33[31;1mERROR: Invalid BMP dimensions\n\33[0m");
        return 0;
    }
     // Return image capacity
    return width * height * 3; //3 bytes per pixel
}

/* 
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */
Status open_files(EncodeInfo *encInfo)
{
    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "r"); // Open source image file in read mode
    if (encInfo->fptr_src_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open Source file %s\n", encInfo->src_image_fname); //print the error message

    	return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "r"); // Open secret file in read mode
    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open Secret file %s\n", encInfo->secret_fname); //print the error message

    	return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "w"); // Open stego image file in write mode
    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
    	perror("fopen");
    	fprintf(stderr, "ERROR: Unable to open Stego file %s\n", encInfo->stego_image_fname); //print the error message

    	return e_failure;
    }

    // No failure return e_success
    return e_success;
}
Status read_and_validate_encode_args(int argc,char *argv[],EncodeInfo *EncodeInfo) //function definition
{
    /*check the argc is less than 4 or argc is greater than 5
    return e_failure
    check the argv[2] is not having a".bmp" or not
    if TRUE->return e_failure
    if False -> store the argv[2] into encInfo ->src_image_fname;
    
    check the argv[3] is not having a "." or not
    return e_failure
    if false-> store the argv[3] file name into the structure encInfro->secret_fname;
    
    
    check the argv[4] is NULL or not
    if YES->NULL,  store the  default file name into the encInfo->stego_image_fname
    if NO->
    check if it is a ".bmp" file or not
    if NOT -> return e_failure
    if YES-> store the argv[4] into the encInfo->stego_image_fname
    
    
    
    at last return e_success*/
    if(argc>5 || argc<4)
    {
        printf("\33[31;1mERROR: Insufficient arguments\n\33[0m");
        return e_failure;
    }
    if(strstr(argv[2],".bmp")==NULL) //check for .bmp file
    {
        printf("\33[31;1mERROR: Source image must be .bmp File\n\33[0m");
        return e_failure;
    }
    else
    {
        EncodeInfo->src_image_fname=argv[2]; //store the source image file name
    }
    if(strchr(argv[3],'.')==NULL)
    {
        printf("\33[31;1mERROR: Secret file has no extension\n\33[0m");
        return e_failure;
    }
    else
    {
        EncodeInfo->secret_fname=argv[3]; //store the secret file name
        strcpy(EncodeInfo->extn_secret_file,strchr(EncodeInfo->secret_fname,'.')); 
        //extract the extension from the secret file name and store it into the structure member
    }
    if(argv[4]==NULL)
    {
        EncodeInfo->stego_image_fname="stego.bmp"; //default stego image file name
    }
    else
    {
        if(strstr(argv[4],".bmp")==NULL) //check for .bmp file
        {
            printf("\33[31;1mERROR: Stego image must be .bmp File\n\33[0m");
            return e_failure;
        }
        else
        {
            EncodeInfo->stego_image_fname=argv[4];//store the stego image file name
        }
    }
    return e_success;


}
uint get_file_size(FILE *fptr)
{
    fseek(fptr,0,SEEK_END); //move the file pointer to end of the file
    if (fptr == NULL)
    {
        return 0;
    }
    return ftell(fptr); //return the current position of the file pointer
}
Status check_capacity(EncodeInfo *encInfo)
{
    //check .bmp size
    /*
    (header file 54+magic string 16 bytes
    extension 32 bytes
    secret file size(int only) 32 bytes
    secret file data )*8 (number of characters *8) */
    encInfo->image_capacity = get_image_size_for_bmp(encInfo->fptr_src_image);// get the image size
    encInfo->size_secret_file=get_file_size(encInfo->fptr_secret);// get the secret file size
    rewind(encInfo->fptr_src_image);// move the file pointer to the beginning of the file
    if(encInfo->image_capacity > (54+16+32+32+32+(encInfo->size_secret_file*8)))//check for capacity
    {
        
        return e_success;
    }
    else
    {
        printf("\33[31;1mERROR: Insufficient Image Capacity\n\33[0m");//insufficient capacity
        return e_failure;
    }
}
Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_stego_image) //function definition
{
     /*read a 54 bytes from fptr_src_image and store the data into buffer
     if reading not done successfully return failure
     write a 54 bytes of buffer into the fptr_stego_image
     
     return e_success*/
    char buffer[54];
    uint read_bytes=fread(buffer,1,54,fptr_src_image);// read 54 bytes from source image
    if(read_bytes!=54)
    {
        printf("\33[31;1mERROR: Failed to read BMP header from source image\n\33[0m");
        return e_failure;           
    }
    if(fwrite(buffer,1,54,fptr_stego_image) != 54) // write 54 bytes to stego image
    {
        printf("\33[31;1mERROR: Failed to write BMP header to stego image\n\33[0m");
        return e_failure;
    }
    //printf("%ld\n",ftell(fptr_src_image));
    //printf("%ld\n",ftell(fptr_stego_image));
    return e_success;
}

Status encode_byte_to_lsb(char data,char *image_buffer)
{
    /*
    use for loop for 8 times
    step-1 get the bit from data (MSB- LSB) 
    step -2 clear the lsb bit of arr[i]
    step-3 set the getted bit into arr[i]
    
    return e_success*/
    for(int i=0;i<8;i++)
    {
        char bit=(data>>(7-i)) & 1; //getting the bit from data  
        image_buffer[i]=(image_buffer[i] & (~1)) | bit; //clearing the lsb and setting the bit into image_buffer[i]
    }
    return e_success;

}
Status encode_data_to_image(char *data, int size, FILE *fptr_src_image, FILE *fptr_stego_image)
{
    char buffer[8];
    /*
    use for loop size times
    step1= read 8 bytes from the source file(fptr_src_image) then store the data into buffer 
    funciton call -> encode_byte_to_lsb(data[i],buffer)
    step-3 write 8 bytes of buffer into the fptr_stego_image
    
    */
   for(int i=0;i<size;i++)
   {
       if(fread(buffer,1,8,fptr_src_image) != 8)     //read 8 bytes from source image
       {
           printf("\33[31;1mERROR: Unexpected end of source image\n\33[0m");
           return e_failure;
       }
       encode_byte_to_lsb(data[i],buffer); //function call to encode byte to lsb
       if(fwrite(buffer,1,8,fptr_stego_image) != 8) //write 8 bytes to stego image
       {
           printf("\33[31;1mERROR: Failed to write to stego image\n\33[0m");
           return e_failure;
       }
   }
   return e_success;
}
Status encode_magic_string(char *magic_string, EncodeInfo *encInfo) //function definition
{
    //printf("After header copy src offset = %ld\n", ftell(encInfo->fptr_src_image));
    encode_data_to_image(magic_string,strlen(magic_string),encInfo->fptr_src_image,encInfo->fptr_stego_image); //function call to encode data to image
    //printf("%ld\n",ftell(encInfo->fptr_src_image));
    //printf("%ld\n",ftell(encInfo->fptr_stego_image));
//;whatever neccessary
    return e_success;
}

Status encode_size_to_lsb(int data, char *image_buffer)
{
      /*
    use for loop for 32 times
    step-1 get the bit from data (MSB- LSB) 
    step -2 clear the lsb bit of arr[i]
    step-3 set the getted bit into arr[i]
    */
    
    for(int i=0;i<32;i++) //loop for 32 bits
    {
        char bit=(data>>(31-i)) & 1; //getting the bit from data
        image_buffer[i]=(image_buffer[i] & (~1)) | bit; //clearing the lsb and setting the bit into image_buffer[i]
    }
    
}
Status encode_secret_file_extn_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    /* 
    step1= read 32 bytes from the source file(fptr_src_image) then store the data into buffer 
    funciton call -> encode_size_to_lsb(file_size[i],buffer)
    step-3 write 32 bytes of buffer into the fptr_stego_image
     */
   
    if(fread(buffer,1,32,encInfo->fptr_src_image) != 32) //read 32 bytes from source image
    {
        printf("\33[31;1mERROR: Failed to read from source image\n\33[0m");
        return e_failure;
    }
    encode_size_to_lsb(file_size,buffer);
    if(fwrite(buffer,1,32,encInfo->fptr_stego_image) != 32) //write 32 bytes to stego image
    {
        printf("\33[31;1mERROR: Failed to write to stego image\n\33[0m");
        return e_failure;
    }
    //printf("%ld\n",ftell(encInfo->fptr_src_image));
    //printf("%ld\n",ftell(encInfo->fptr_stego_image));

    return e_success;   
}
Status encode_secret_file_extn( char *file_extn, EncodeInfo *encInfo) //function definition
{
    encode_data_to_image(file_extn,strlen(file_extn),encInfo->fptr_src_image,encInfo->fptr_stego_image); //function call to encode data to image
    //printf("%ld\n",ftell(encInfo->fptr_src_image));
    //printf("%ld\n",ftell(encInfo->fptr_stego_image));
    return e_success;
}
Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    char buffer[32];
    /* 
    step1= read 32 bytes from the source file(fptr_src_image) then store the data into buffer 
    funciton call -> encode_size_to_lsb(file_size[i],buffer)
    step-3 write 32 bytes of buffer into the fptr_stego_image
     */
    
    if(fread(buffer,1,32,encInfo->fptr_src_image) != 32) //read 32 bytes from source image
    {
        printf("\33[31;1mERROR: Failed to read from source image\n\33[0m");
        return e_failure;
    }
    encode_size_to_lsb(file_size,buffer);
    if(fwrite(buffer,1,32,encInfo->fptr_stego_image) != 32) //  write 32 bytes to stego image
    {
        printf("\33[31;1mERROR: Failed to write to stego image\n\33[0m");
        return e_failure;
    }
     //printf("%ld\n",ftell(encInfo->fptr_src_image));
    //printf("%ld\n",ftell(encInfo->fptr_stego_image));
    return e_success;

}
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char buffer[encInfo->size_secret_file]; //buffer to hold the secret file data
    /*
    step-1 = read a (encInfo ->size_secret_file) bytes from fptr_secret
    use fseek because that offset pointing to end 
    then store the data into buffer

    call encode data to image function to store the data into stego image
    (buffer,encInfo->size_secret_file,source,destination)
    return success;
    */
    fseek(encInfo->fptr_secret,0,SEEK_SET); //move the file pointer to the beginning of the secret file
    if(fread(buffer,encInfo->size_secret_file,1,encInfo->fptr_secret) != 1) //read secret file data into buffer
    {
        printf("\33[31;1mERROR: Failed to read from secret file\n\33[0m");
        return e_failure;
    }
    encode_data_to_image(buffer,encInfo->size_secret_file,encInfo->fptr_src_image,encInfo->fptr_stego_image);
    //printf("%ld\n",ftell(encInfo->fptr_src_image));
    //printf("%ld\n",ftell(encInfo->fptr_stego_image));
    return e_success;
}
Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    /*
    loop(EOF)
    copy 1 byte of data from source then copy it to destination
    read 1 byte from fptr_src and store it to buffer
    write 1 byte of buffer info fptr_dest*/
    char buffer;
    while(fread(&buffer,1,1,fptr_src)==1) //loop until end of file
    {
        if(fwrite(&buffer,1,1,fptr_dest) != 1) //write 1 byte to destination
        {
            printf("\33[31;1mERROR: Failed to write to stego image\n\33[0m");
            return e_failure;
        }
    }
    //printf("%ld\n",ftell(fptr_src));
    //printf("%ld\n",ftell(fptr_dest));
    return e_success;
}
void close_encode_files(EncodeInfo *encInfo)
{
    if (encInfo->fptr_src_image)//check for source image file pointer
        fclose(encInfo->fptr_src_image); //close source image file

    if (encInfo->fptr_secret)//check for secret file pointer
        fclose(encInfo->fptr_secret);//close secret file

    if (encInfo->fptr_stego_image)//check for stego image file pointer
        fclose(encInfo->fptr_stego_image);//    close stego image file
}
Status do_encoding(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image = NULL; //initialize file pointers to NULL
    encInfo->fptr_secret = NULL;//initialize file pointers to NULL
    encInfo->fptr_stego_image = NULL;//initialize file pointers to NULL
    if(open_files(encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully opened files\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR: Failed to open files\n\33[0m");
        return e_failure;
    }
    if(check_capacity(encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Check capacity success\n\33[0m");
        rewind(encInfo->fptr_src_image);
        rewind(encInfo->fptr_secret);

    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR: Check capacity failure\n\33[0m");
        return e_failure;
    }
    if(copy_bmp_header(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully copied BMP header\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR:Failed to copy BMP header\n\33[0m");
        return e_failure;
    }
    if(encode_magic_string(MAGIC_STRING,encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully encoded magic string\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR:Failed to encode magic string\n\33[0m");
        return e_failure;
    }
    if(encode_secret_file_extn_size(strlen(encInfo->extn_secret_file),encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully encoded secret file extension size\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR:Failed to encode secret file extension size\n\33[0m");
        return e_failure;
    }
    if(encode_secret_file_extn(encInfo->extn_secret_file,encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully encoded secret file extension\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR: Failed to encode secret file extension\n\33[0m");
        return e_failure;
    }
    if(encode_secret_file_size(encInfo->size_secret_file,encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully encoded secret file size\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR:Failed to encode secret file size\n\33[0m");
        return e_failure;
    }
    if(encode_secret_file_data(encInfo)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully encoded secret file data\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR: Failed to encode secret file data\n\33[0m");
        return e_failure;
    }
    if(copy_remaining_img_data(encInfo->fptr_src_image,encInfo->fptr_stego_image)==e_success)
    {
        printf("\33[32;1mSUCCESS: Successfully copied remaining image data\n\33[0m");
    }
    else
    {
        close_encode_files(encInfo);
        printf("\33[31;1mERROR: Failure in copying remaining image data\n\33[0m");
        return e_failure;
    }
    close_encode_files(encInfo);
    return e_success;

}