/*
NAME   -> AKHILESH GV
ROLNUM -> 26018_085
BATCH  -> 26018C

TITLE  -> LSB STEGANOGRAPHY
START  -> 20-10-2026
END    -> 28-10-2026
*/
#include <stdio.h>
#include<string.h>
#include "encode.h"
#include "decode.h"
#include "types.h"


OperationType check_operation_type(char *);

int main(int argc, char *argv[]) // .aout -e <source_file> <secret_data_file> <optional>
{
    if(argc<2){
        printf("Inssufficient number of arguments!!\n");
        return 1;
    }

    OperationType op_type=check_operation_type(argv[1]);

    if(op_type==e_encode)
    {
        EncodeInfo encInfo;

        if(argc==5){
        if(read_and_validate_encode_args(argv,&encInfo) != e_success)
        {
            printf("Error: Argument validation failed!\n");
            return 1;
        }
        printf("Arguments validation suvvessfull!!\n");

        if(do_encoding(&encInfo)==e_failure)
        {
            printf("Error: Encoding failed!!\n");
            return 1;
        }
        printf("Encoding completed Successfully!!\n");
        }else{
            printf("Error: Incorrect number of arguments!\nExpected: ./a.out -e <source.bmp> <secret_file> <output.bmp>\n");
            return 1;
        }
    }else if(op_type==e_decode){
        DecodeInfo decInfo;

        if(argc==3 || argc==4)
        {
            if(read_and_validate_decode_args(argv, &decInfo) != e_success)
            {
                printf("Error: Decode argument validation failed!\n");
                return 1;
            }

            printf("Decode arguments validation successful!!\n");

            if(do_decoding(&decInfo) != e_success)
            {
                printf("Error: Decoding failed!!\n");
                return 1;
            }

            printf("Decoding completed Successfully!!\n");
        }
        else
        {
            printf("Error: Incorrect number of arguments!\n");
            printf("Expected: ./steganography -d <stego_image.bmp> [output_filename]\n");
            return 1;
        }
    }else{
        printf("Error:unsupported operation!\n");
        return 1;
    }

    return 0;
    //step 1 -> check check_operation_type(argv[1]) is returning e_encode or not
        // yes -> EncodeInfo encInfo;
            // check read_and_validate_encode_args(argv, &encInfo) is returning e_success or e_failure
                // failure -> print error msg and stop
                // success -> print success msg 
                            // check do_encoding(&encInfo) is returning e_success or e_failure
                                    // failure -> print error msg and stop
                                    // success -> print success msg and stop
}

OperationType check_operation_type(char *symbol)
{
    if(strcmp(symbol,"-e")==0){
        return e_encode;
    }else if(strcmp(symbol,"-d")==0){
        return e_decode;
    }else{
        return e_unsupported;
    }
    //step 1 -> check symbol is -e or not
        // yes -> return e_encode

    // step 2 -> check symbol is -d or not
        // yes -> return e_decode

    // return e_unsupported

}
