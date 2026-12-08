
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

#include "decode.h"
#include "types.h"
#include "common.h"

#define BMP_HEADER_SIZE 54
#define MAGIC_STRING "#*"

/* Decode one byte from 8 image bytes */
Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    *data = 0;

    for (int i = 0; i < 8; i++)
    {
        char bit = image_buffer[i] & 1;
        *data = *data | (bit << i);
    }

    return e_success;
}

/* Decode a 32-bit integer from 32 image bytes */
Status decode_size_from_lsb(int *size, char *image_buffer)
{
    unsigned int value = 0;

    for (int i = 0; i < 32; i++)
    {
        unsigned int bit = (unsigned char)image_buffer[i] & 1u;
        value |= (bit << i);
    }

    *size = (int)value;

    return e_success;
}

/* Validate command-line arguments */
Status read_and_validate_decode_args(char *argv[], DecodeInfo *decInfo)
{
    if (argv[2] == NULL)
    {
        printf("Error: Missing stego image filename\n");
        return e_failure;
    }

    char *extension = strrchr(argv[2], '.');

    if (extension == NULL || strcmp(extension, ".bmp") != 0)
    {
        printf("Error: Stego image must be a BMP file\n");
        return e_failure;
    }

    decInfo->stego_image_fname = argv[2];

    if (argv[3] != NULL)
    {
        decInfo->output_fname = argv[3];
    }
    else
    {
        decInfo->output_fname = "decoded";
    }

    return e_success;
}

/* Open the stego image */
Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Error opening stego image");
        return e_failure;
    }

    return e_success;
}

/* Decode the magic string */
Status decode_magic_string(const char *magic_string,
                           DecodeInfo *decInfo)
{
    char image_buffer[8];
    char decoded_char;

    for (int i = 0; magic_string[i] != '\0'; i++)
    {
        if (fread(image_buffer, 1, 8,
                  decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read magic string\n");
            return e_failure;
        }

        decode_byte_from_lsb(&decoded_char, image_buffer);

        if (decoded_char != magic_string[i])
        {
            printf("Error: Invalid magic string. "
                   "This image may not contain hidden data.\n");
            return e_failure;
        }
    }

    return e_success;
}

/* Decode the secret file extension length */
Status decode_secret_file_extn_size(int *size,
                                    DecodeInfo *decInfo)
{
    char image_buffer[32];

    if (fread(image_buffer, 1, 32,
              decInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to read extension size\n");
        return e_failure;
    }

    return decode_size_from_lsb(size, image_buffer);
}

/* Decode the secret file extension */
Status decode_secret_file_extn(int size, DecodeInfo *decInfo)
{
    char image_buffer[8];
    char decoded_char;

    if (size < 1 || size > MAX_FILE_SUFFIX)
    {
        printf("Error: Invalid secret file extension size\n");
        return e_failure;
    }

    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8,
                  decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read file extension\n");
            return e_failure;
        }

        decode_byte_from_lsb(&decoded_char, image_buffer);
        decInfo->extn_secret_file[i] = decoded_char;
    }

    decInfo->extn_secret_file[size] = '\0';

    return e_success;
}

/* Decode the secret file size */
Status decode_secret_file_size(long *file_size,
                               DecodeInfo *decInfo)
{
    char image_buffer[32];
    int decoded_size;

    if (fread(image_buffer, 1, 32,
              decInfo->fptr_stego_image) != 32)
    {
        printf("Error: Unable to read secret file size\n");
        return e_failure;
    }

    if (decode_size_from_lsb(&decoded_size, image_buffer) != e_success)
    {
        return e_failure;
    }

    if (decoded_size < 0)
    {
        printf("Error: Invalid secret file size\n");
        return e_failure;
    }

    *file_size = decoded_size;

    return e_success;
}

/* Decode the secret file contents */
Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char image_buffer[8];
    char decoded_char;

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("Error creating output file");
        return e_failure;
    }

    for (long i = 0; i < decInfo->size_secret_file; i++)
    {
        if (fread(image_buffer, 1, 8,
                  decInfo->fptr_stego_image) != 8)
        {
            printf("Error: Unable to read hidden file data\n");
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }

        decode_byte_from_lsb(&decoded_char, image_buffer);

        if (fwrite(&decoded_char, 1, 1,
                   decInfo->fptr_output) != 1)
        {
            printf("Error: Unable to write decoded data\n");
            fclose(decInfo->fptr_output);
            decInfo->fptr_output = NULL;
            return e_failure;
        }
    }

    fclose(decInfo->fptr_output);
    decInfo->fptr_output = NULL;

    return e_success;
}

/* Main decoding sequence */
Status do_decoding(DecodeInfo *decInfo)
{
    int extension_size = 0;
    Status status = e_failure;

    if (open_decode_files(decInfo) != e_success)
    {
        return e_failure;
    }

    /* Skip the 54-byte BMP header */
    if (fseek(decInfo->fptr_stego_image,
              BMP_HEADER_SIZE, SEEK_SET) != 0)
    {
        printf("Error: Unable to skip BMP header\n");
        goto cleanup;
    }

    if (decode_magic_string(MAGIC_STRING, decInfo) != e_success)
    {
        goto cleanup;
    }

    if (decode_secret_file_extn_size(&extension_size,
                                    decInfo) != e_success)
    {
        goto cleanup;
    }

    if (decode_secret_file_extn(extension_size,
                                decInfo) != e_success)
    {
        goto cleanup;
    }

    if (decode_secret_file_size(&decInfo->size_secret_file,
                                decInfo) != e_success)
    {
        goto cleanup;
    }

    /*
     * Build the output filename:
     * e.g. output name "decoded" + extension ".txt"
     */
    {
        size_t name_length = strlen(decInfo->output_fname);
        size_t ext_length = strlen(decInfo->extn_secret_file);

        char *full_name = malloc(name_length + ext_length + 2);

        if (full_name == NULL)
        {
            printf("Error: Memory allocation failed\n");
            goto cleanup;
        }

        snprintf(full_name, name_length + ext_length + 2,
                 "%s.%s", decInfo->output_fname,
                 decInfo->extn_secret_file);

        decInfo->output_fname = full_name;
    }

    if (decode_secret_file_data(decInfo) != e_success)
    {
        free(decInfo->output_fname);
        decInfo->output_fname = NULL;
        goto cleanup;
    }

    printf("Decoding completed successfully\n");
    printf("Decoded file: %s\n", decInfo->output_fname);

    free(decInfo->output_fname);
    decInfo->output_fname = NULL;

    status = e_success;

cleanup:
    if (decInfo->fptr_output != NULL)
    {
        fclose(decInfo->fptr_output);
        decInfo->fptr_output = NULL;
    }

    if (decInfo->fptr_stego_image != NULL)
    {
        fclose(decInfo->fptr_stego_image);
        decInfo->fptr_stego_image = NULL;
    }

    return status;
}
