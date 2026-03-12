/*  
    Name: Kontham Jaswanth Kumar  
    Date: 13/01/2026  

    Description of the Project:
        Image Steganography Project is a C-based console application that securely hides 
        a secret file inside a BMP image and later retrieves it without visibly 
        altering the image. The project uses the Least Significant Bit (LSB) technique 
        to embed secret data into image pixel bytes.

        This project supports both encoding and decoding operations through 
        command-line arguments and ensures data security using a MAGIC STRING based 
        verification mechanism.

        The application is implemented using a modular design with separate encoding 
        and decoding modules, making it easy to maintain, test, and extend.

        Below are the functionalities provided by this project:

        Encoding:
            Accepts a source BMP image and a secret file as input.  
            Validates file formats and command-line arguments.  
            Calculates BMP image capacity using width × height × 3 bytes.  
            Ensures sufficient space to store secret data.  
            Copies the BMP header safely to preserve image format.  
            Encodes the following into the image using LSB substitution:
                • MAGIC STRING for authentication  
                • Secret file extension size  
                • Secret file extension  
                • Secret file size  
                • Actual secret file data  
            Copies remaining image data to produce a valid stego image.

        Decoding:
            Accepts a stego BMP image and optional output file name.  
            Skips the BMP header and extracts hidden data from pixel LSBs.  
            Prompts the user to enter the MAGIC STRING for authentication.  
            Validates the decoded MAGIC STRING before proceeding.  
            Decodes:
                • Secret file extension size  
                • Secret file extension  
                • Secret file size  
                • Secret file content  
            Reconstructs the original secret file exactly as it was encoded.

        Security & Validation:
            Prevents decoding of non-stego images using MAGIC STRING verification.  
            Ensures valid BMP format before processing.  
            Verifies secret file extension and size for correctness.  
            Handles file and memory errors safely.

        User Experience:
            Provides a color-coded, menu-driven terminal interface.  
            Displays step-by-step success and error messages.  
            Reveals the decoded secret message with a typing-style animation.

        Modular Design:
            encode.c        → Handles encoding logic  
            decode.c        → Handles decoding and secret extraction  
            test_encode.c  → Main program, UI and command-line handling  
            common.h       → Stores shared definitions (MAGIC_STRING)  
            types.h        → Defines enums, structures and status codes  

*/
#include <stdio.h>
#include "encode.h"
#include "decode.h"
#include "types.h"
#include <string.h>

void print_banner()
{
    printf("\33[34;1m");
    printf("\n");
    printf("███████╗████████╗███████╗ ██████╗  ██████╗ \n");
    printf("██╔════╝╚══██╔══╝██╔════╝██╔════╝ ██╔═══██╗\n");
    printf("███████╗   ██║   █████╗  ██║  ███╗██║   ██║\n");
    printf("╚════██║   ██║   ██╔══╝  ██║   ██║██║   ██║\n");
    printf("███████║   ██║   ███████╗╚██████╔╝╚██████╔╝\n");
    printf("╚══════╝   ╚═╝   ╚══════╝ ╚═════╝  ╚═════╝ \n");
    printf("\33[0m");
    printf("\33[34;1m");
    printf("--------------------------------------------------\n");
    printf("         IMAGE STEGANOGRAPHY TOOL\n");
    printf("--------------------------------------------------\n");
    printf("\33[0m");
}
void print_menu()
{
    printf("\33[33;1m");
    printf("\nUsage:\n");
    printf("-----------------------------------------------------------\n");
    printf("  Encode : ./stego -e <source.bmp> <secret.txt> [stego.bmp]\n");
    printf("  Decode : ./stego -d <stego.bmp> [outputfile]\n");
    printf("-----------------------------------------------------------\n");
    printf("\33[0m");
}

OperationType check_operation_type(char * argv[])
{
//function definition 
/*check the argv[1] is -e or not
if yes return e_encode
check the argv[1] is -d or not
if yes return e_code

if not both
return e_unsupported*/
if(argv[1]!=NULL)
    {
    if(strcmp(argv[1],"-e")==0 || strcmp(argv[1],"-E")==0)// check for -e or -E
    {
        return e_encode;
    }
    else if(strcmp(argv[1],"-d")==0 || strcmp(argv[1],"-D")==0)// check for -d or -D
    {
        return e_decode;
    }
    else
    {
        return e_unsupported;
    }
}
else
{
    return e_unsupported;
}
}
int main(int argc, char *argv[])
{
    print_banner();
    print_menu();
    EncodeInfo encInfo;
    decodeInfo decInfo;
    /*if check_operation_type(argv) is */
    int ret=check_operation_type(argv);
    if(ret==e_encode)
    {
        printf("\n                       ┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓\n");
        printf("                       \33[36m┃                    STEGO – ENCODING MODE ACTIVATED                   ┃\n\33[0m");
        printf("                       ┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛\n");  
        if(read_and_validate_encode_args(argc,argv,&encInfo)==e_success) //function call
        {
            printf("\33[32;1mSUCCESS: Valid arguments for encoding\n\33[0m");
        }
        else
        {
            printf("\33[31;1mERROR: Invalid arguments for encoding\n\33[0m");
            return 1;
        }
        if(do_encoding(&encInfo)==e_success) //if encoding is success
        {
            printf("\n\33[32;1mSUCCESS: Encoding completed successfully\n\33[0m\n");
        }
        else
        {
            printf("\33[31;1mERROR: Encoding failed\n\33[0m");
            return 1;
        }
    }
    else if(ret==e_decode)
    {
       
        printf("\n                       ┏━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┓\n");
        printf("                       \33[36m┃                    STEGO – DECODING MODE ACTIVATED                   ┃\n\33[0m");
        printf("                       ┗━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━━┛\n");
        if(read_and_validate_decode_args(argc,argv,&decInfo)==d_success)
        {

            printf("\33[32;1mSUCCESS: Valid arguments for decoding\n\33[0m");
        }
        else
        {
            printf("\33[31;1mERROR: Invalid arguments for decoding\n\33[0m");
            return 1;
        }
        if(do_decoding(&decInfo)!=d_success) //if decoding is success
        {
            printf("\33[31;1mERROR: Decoding failed\n\33[0m");
            return 1;

        }    
    }
    else
    {
        //printf("\33[31;1mERROR: Unsupported operation\n\33[0m");
        return 1;
    }
    return 0;
}
