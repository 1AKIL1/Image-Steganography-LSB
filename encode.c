#include <stdio.h>
#include <string.h>
#include "encode.h"
#include "types.h"
#include "common.h"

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
    if (fseek(fptr_image, 18, SEEK_SET) != 0)
    {
        return 0;
    }

    // Read the width (an int)
    if (fread(&width, sizeof(int), 1, fptr_image) != 1)
    {
        return 0;
    }
    printf("width = %u\n", width);

    // Read the height (an int)
    if (fread(&height, sizeof(int), 1, fptr_image) != 1)
    {
        return 0;
    }
    printf("height = %u\n", height);

    // Return image capacity
    return width * height * 3;
}

uint get_file_size(FILE *fptr)
{
    if (fseek(fptr, 0, SEEK_END) != 0)
    {
        rewind(fptr);
        return 0;
    }

    long size = ftell(fptr);
    rewind(fptr);

    if (size < 0)
    {
        return 0;
    }

    return (uint)size;

    // Find the size of secret file data
    // return secret file size
}

/*
 * Get File pointers for i/p and o/p files
 * Inputs: Src Image file, Secret file and
 * Stego Image file
 * Output: FILE pointer for above files
 * Return Value: e_success or e_failure, on file errors
 */

Status read_and_validate_encode_args(char *argv[], EncodeInfo *encInfo)
{
    // step 1 -> check argv[2] is having .bmp or not
        //yes -> store the file name into encInfo -> src_image_fname = argv[2]
        //no - > return e_failure

    // step 2 -> check argv[3] is having extn there or not
        // yes - > store the file name into encInfo -> secret_fname = argv[3]
        // no -> return e_failure

    // step 3 -> check argv[4] is NULL or not
        //yes -> check argv[4] is having .bmp or not
                //yes -> store the file name into encInfo -> stego_image_fname = argv[4]
                //no - > return e_failure

        //no -> store default name the encInfo -> stego_image_fname = "stego.bmp"

    // return e_success;

    char *src_ext = strrchr(argv[2], '.');

    if (src_ext == NULL || strcmp(src_ext, ".bmp") != 0)
    {
        return e_failure;
    }

    encInfo->src_image_fname = argv[2];

    char *secret_ext = strrchr(argv[3], '.');

    if (secret_ext == NULL ||
        strlen(secret_ext) >= sizeof(encInfo->extn_secret_file))
    {
        return e_failure;
    }

    encInfo->secret_fname = argv[3];
    strcpy(encInfo->extn_secret_file, secret_ext);

    if (argv[4] != NULL)
    {
        char *dest_ext = strrchr(argv[4], '.');

        if (dest_ext == NULL || strcmp(dest_ext, ".bmp") != 0)
        {
            return e_failure;
        }

        encInfo->stego_image_fname = argv[4];
    }
    else
    {
        encInfo->stego_image_fname = "stego.bmp";
    }

    return e_success;
}

Status open_files(EncodeInfo *encInfo)
{
    // Initialize file pointers so partial failures can be cleaned up safely
    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    // Src Image file
    encInfo->fptr_src_image = fopen(encInfo->src_image_fname, "rb");

    // Do Error handling
    if (encInfo->fptr_src_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->src_image_fname);

        return e_failure;
    }

    // Secret file
    encInfo->fptr_secret = fopen(encInfo->secret_fname, "rb");

    // Do Error handling
    if (encInfo->fptr_secret == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->secret_fname);

        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;

        return e_failure;
    }

    // Stego Image file
    encInfo->fptr_stego_image = fopen(encInfo->stego_image_fname, "wb");

    // Do Error handling
    if (encInfo->fptr_stego_image == NULL)
    {
        perror("fopen");
        fprintf(stderr, "ERROR: Unable to open file %s\n",
                encInfo->stego_image_fname);

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;

        return e_failure;
    }

    // No failure return e_success
    return e_success;
}

Status check_capacity(EncodeInfo *encInfo)
{
    // Magic                 = 2 × 8 = 16
    // Extension size        = 4 × 8 = 32
    // Extension             = 4 × 8 = 32
    // Secret size           = 4 × 8 = 32
    // Secret data            = 9 × 8 = 72

    //step 1 -> encInfo -> image_capacity = call get_image_size_for_bmp(encoInfo -> fptr_src_image)

    //step 2 -> encInfo -> size_secret_file = call get_file_size(encInfo -> fptr_secret)

    //step 3 -> check encInfo -> image_capacity > 16 + 32 + (strlen(encInfo -> extn_secret_file) * 8) + 32 + (encInfo -> size_secret_file * 8)
                //t -> return e_success;
                //f -> return e_failure

    encInfo->image_capacity =
        get_image_size_for_bmp(encInfo->fptr_src_image);

    encInfo->size_secret_file =
        get_file_size(encInfo->fptr_secret);

    unsigned long long required_capacity =
        16ULL + 32ULL
        + ((unsigned long long)strlen(encInfo->extn_secret_file) * 8ULL)
        + 32ULL
        + ((unsigned long long)encInfo->size_secret_file * 8ULL);

    if (encInfo->image_capacity >= required_capacity)
    {
        return e_success;
    }

    return e_failure;
}

Status copy_bmp_header(FILE *fptr_src_image, FILE *fptr_dest_image)
{
    // step 1 -> rewind source file pointer
    // declare one character buffer of size 54

    // step 2 -> read 54 bytes from source file fread()

    // step 3 -> write 54 bytes to dest file fwrite()

    // return e_success

    rewind(fptr_src_image);

    char buffer[54];

    if (fread(buffer, 1, 54, fptr_src_image) != 54)
    {
        return e_failure;
    }

    if (fwrite(buffer, 1, 54, fptr_dest_image) != 54)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_magic_string(const char *magic_string, EncodeInfo *encInfo)
{
    // char buffer[8];

    //step 1 -> read 8 bytes from source file

    //step 2 -> call encode_byte_to_lsb(magic_string[i], buffer)

    //step 3 -> write the buffer into dest file

    // repeat this for strlen(magic_string) times from step 1

    char buffer[8];

    for (int i = 0; i < strlen(magic_string); i++)
    {
        if (fread(buffer, sizeof(char), 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        if (encode_byte_to_lsb(magic_string[i], buffer) != e_success)
        {
            return e_failure;
        }

        if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status encode_secret_file_extn_size(int size, EncodeInfo *encInfo)
{
    // char buffer[32];

    //step 1 -> read 32 bytes from source file

    //step 2 -> call encode_size_to_lsb(size, buffer)

    //step 3 -> write the buffer into dest file

    char buffer[32];

    if (fread(buffer, sizeof(char), 32,
              encInfo->fptr_src_image) != 32)
    {
        return e_failure;
    }

    if (encode_size_to_lsb(size, buffer) != e_success)
    {
        return e_failure;
    }

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_extn(const char *file_extn, EncodeInfo *encInfo)
{
    // char buffer[8];

    //step 1 -> read 8 bytes from source file

    //step 2 -> call encode_byte_to_lsb(file_extn[i], buffer)

    //step 3 -> write the buffer into dest file

    // repeat this for strlen(file_extn) times from step 1

    char buffer[8];

    for (int i = 0; i < strlen(file_extn); i++)
    {
        if (fread(buffer, sizeof(char), 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        if (encode_byte_to_lsb(file_extn[i], buffer) != e_success)
        {
            return e_failure;
        }

        if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status encode_secret_file_size(long file_size, EncodeInfo *encInfo)
{
    // char buffer[32];

    //step 1 -> read 32 bytes from source file

    //step 2 -> call encode_size_to_lsb(file_size, buffer)

    //step 3 -> write the buffer into dest file

    char buffer[32];

    if (fread(buffer, sizeof(char), 32,
              encInfo->fptr_src_image) != 32)
    {
        return e_failure;
    }

    if (encode_size_to_lsb((int)file_size, buffer) != e_success)
    {
        return e_failure;
    }

    if (fwrite(buffer, 1, 32, encInfo->fptr_stego_image) != 32)
    {
        return e_failure;
    }

    return e_success;
}

Status encode_secret_file_data(EncodeInfo *encInfo)
{
    // Move pointer to beginning of secret file

    //step 1 -> read secret data from file and store it into encInfo -> secret_data

    // char buffer[8];

    //step 2 -> read 8 bytes from source file

    //step 3 -> call encode_byte_to_lsb(encInfo -> secret_data[i], buffer)

    //step 4 -> write the buffer into dest file

    // repeat this for size_secret_file times from step 2

    rewind(encInfo->fptr_secret);

    char buffer[8];
    char secret_char;

    for (long i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(&secret_char, 1, 1, encInfo->fptr_secret) != 1)
        {
            return e_failure;
        }

        if (fread(buffer, sizeof(char), 8,
                  encInfo->fptr_src_image) != 8)
        {
            return e_failure;
        }

        if (encode_byte_to_lsb(secret_char, buffer) != e_success)
        {
            return e_failure;
        }

        if (fwrite(buffer, 1, 8, encInfo->fptr_stego_image) != 8)
        {
            return e_failure;
        }
    }

    return e_success;
}

Status copy_remaining_img_data(FILE *fptr_src, FILE *fptr_dest)
{
    char ch;

    while (fread(&ch, 1, 1, fptr_src) == 1)   // Read remaining bytes
    {
        if (fwrite(&ch, 1, 1, fptr_dest) != 1) // Write to destination
        {
            return e_failure;
        }
    }

    if (ferror(fptr_src))
    {
        return e_failure;
    }

    if (ftell(fptr_src) == ftell(fptr_dest))  // Check if both pointers match
    {
        return e_success;
    }

    return e_failure;
}

Status encode_byte_to_lsb(char data, char *image_buffer)
{
    // Repeat for 8 bits

    // Extract LSB from data

    // Clear LSB of image byte

    // Put data bit into image LSB

    // Shift data right

    // --- Encode ---
    for (int i = 0; i < 8; i++)
    {
        int mask = (1 << i);

        if (data & mask)
        {
            image_buffer[i] = image_buffer[i] | 1;   // set LSB
        }
        else
        {
            image_buffer[i] = image_buffer[i] & ~1;  // clear LSB
        }
    }

    return e_success;
}

Status encode_size_to_lsb(int size, char *imageBuffer)
{
    // write logic to encode the int

    unsigned int unsigned_size = (unsigned int)size;

    for (int i = 0; i < 32; i++)
    {
        unsigned int mask = (1u << i);

        if (unsigned_size & mask)
        {
            imageBuffer[i] = imageBuffer[i] | 1;   // set LSB
        }
        else
        {
            imageBuffer[i] = imageBuffer[i] & ~1;  // clear LSB
        }
    }

    return e_success;
}

Status do_encoding(EncodeInfo *encInfo)
{
    //step 1 -> check open_files(encInfo) is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    if (open_files(encInfo) != e_success)
    {
        printf("Error: Failed to open File\n");
        return e_failure;
    }

    //step 2 -> check check_capacity(encInfo) is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    if (check_capacity(encInfo) != e_success)
    {
        printf("Error: Image doesn't have enough capacity!!\n");
        goto cleanup;
    }

    //step 3 -> call copy_bmp_header(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success and goto next step

    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) != e_success)
    {
        printf("Error: Failed to copy .BMP header!!\n");
        goto cleanup;
    }

    //step 4 -> call encode_magic_string(MAGIC_STRING, encInfo)

    if (encode_magic_string(MAGIC_STRING, encInfo) != e_success)
    {
        printf("ERROR: Failed to encode magic string!!\n");
        goto cleanup;
    }

    //step 5 -> call encode_secret_file_extn_size(strlen(encInfo -> extn_secret_file), encInfo)

    if (encode_secret_file_extn_size(
            strlen(encInfo->extn_secret_file), encInfo) != e_success)
    {
        printf("Error: Failed to encode extension size!!\n");
        goto cleanup;
    }

    //step 6 -> call encode_secret_file_extn(encInfo -> extn_secret_file, encInfo)

    if (encode_secret_file_extn(
            encInfo->extn_secret_file, encInfo) != e_success)
    {
        printf("Error: Failed to encode secret file extension!!\n");
        goto cleanup;
    }

    //step 7 -> call encode_secret_file_size(encInfo ->  size_secret_file, encInfo)

    if (encode_secret_file_size(
            encInfo->size_secret_file, encInfo) != e_success)
    {
        printf("ERROR: Failed to encode secret file size!!\n");
        goto cleanup;
    }

    //step 8 -> call encode_secret_file_data(encInfo)

    if (encode_secret_file_data(encInfo) != e_success)
    {
        printf("ERROR: Failed to encode secret file data!!\n");
        goto cleanup;
    }

    //step 9 -> copy_remaining_img_data(encInfo -> fptr_src_image, encInfo -> fptr_stego_image)is returning e_success or not
            //no -> print error return e_failure
            //yes -> print success

    if (copy_remaining_img_data(
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) != e_success)
    {
        printf("Error: Failed to copy remaining image data\n");
        goto cleanup;
    }

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return e_success;

cleanup:
    if (encInfo->fptr_src_image != NULL)
    {
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
    }

    if (encInfo->fptr_secret != NULL)
    {
        fclose(encInfo->fptr_secret);
        encInfo->fptr_secret = NULL;
    }

    if (encInfo->fptr_stego_image != NULL)
    {
        fclose(encInfo->fptr_stego_image);
        encInfo->fptr_stego_image = NULL;
    }

    return e_failure;
}