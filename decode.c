#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "decode.h"
#include "common.h"

static unsigned int get_pixel_offset(FILE *fp)
{
    unsigned char offset[4];

    fseek(fp, 10, SEEK_SET);

    if (fread(offset, 1, 4, fp) != 4)
        return 0;

    return (unsigned int)offset[0] |
           ((unsigned int)offset[1] << 8) |
           ((unsigned int)offset[2] << 16) |
           ((unsigned int)offset[3] << 24);
}

Status open_decode_files(DecodeInfo *decInfo)
{
    decInfo->fptr_stego_image =
        fopen(decInfo->stego_image_fname, "rb");

    if (decInfo->fptr_stego_image == NULL)
    {
        perror("Stego image");
        return e_failure;
    }

    return e_success;
}

Status decode_byte_from_lsb(char *data, char *image_buffer)
{
    unsigned char value = 0;

    for (int i = 0; i < 8; i++)
    {
        value = (value << 1) |
                ((unsigned char)image_buffer[i] & 1);
    }

    *data = (char)value;

    return e_success;
}

Status decode_data_from_image(char *data, int size,
                              FILE *fptr_stego_image)
{
    char image_buffer[8];

    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8, fptr_stego_image) != 8)
            return e_failure;

        decode_byte_from_lsb(&data[i], image_buffer);
    }

    return e_success;
}

Status decode_magic_string(const char *magic_string,
                           DecodeInfo *decInfo)
{
    char magic[3] = {0};

    if (decode_data_from_image(magic, strlen(magic_string),
                               decInfo->fptr_stego_image) == e_failure)
        return e_failure;

    if (strncmp(magic, magic_string, strlen(magic_string)) != 0)
    {
        printf("ERROR: Magic string does not match!\n");
        return e_failure;
    }

    printf("SUCCESS: Magic string verified\n");

    return e_success;
}

Status decode_secret_file_extn(DecodeInfo *decInfo)
{
    unsigned int length = 0;

    if (decode_data_from_image((char *)&length, sizeof(length),
                               decInfo->fptr_stego_image) == e_failure)
        return e_failure;

    if (length == 0 || length >= MAX_FILE_SUFFIX)
        return e_failure;

    if (decode_data_from_image(decInfo->extn_secret_file, length,
                               decInfo->fptr_stego_image) == e_failure)
        return e_failure;

    decInfo->extn_secret_file[length] = '\0';

    printf("Secret file extension: %s\n",
           decInfo->extn_secret_file);

    return e_success;
}

Status decode_secret_file_size(DecodeInfo *decInfo)
{
    if (decode_data_from_image((char *)&decInfo->size_secret_file,
                               sizeof(decInfo->size_secret_file),
                               decInfo->fptr_stego_image) == e_failure)
        return e_failure;

    printf("Secret file size: %u bytes\n",
           decInfo->size_secret_file);

    return e_success;
}

Status decode_secret_file_data(DecodeInfo *decInfo)
{
    char data;

    for (unsigned int i = 0; i < decInfo->size_secret_file; i++)
    {
        if (decode_data_from_image(&data, 1,
                                   decInfo->fptr_stego_image) == e_failure)
            return e_failure;

        if (fwrite(&data, 1, 1, decInfo->fptr_output) != 1)
            return e_failure;
    }

    return e_success;
}

Status do_decoding(DecodeInfo *decInfo)
{
    unsigned int offset;

    if (open_decode_files(decInfo) == e_failure)
        return e_failure;

    offset = get_pixel_offset(decInfo->fptr_stego_image);

    if (offset < 54)
        goto failure;

    if (fseek(decInfo->fptr_stego_image, offset, SEEK_SET) != 0)
        goto failure;

    if (decode_magic_string(MAGIC_STRING, decInfo) == e_failure)
        goto failure;

    if (decode_secret_file_extn(decInfo) == e_failure)
        goto failure;

    if (decode_secret_file_size(decInfo) == e_failure)
        goto failure;

    decInfo->fptr_output = fopen(decInfo->output_fname, "wb");

    if (decInfo->fptr_output == NULL)
    {
        perror("Output file");
        goto failure;
    }

    if (decode_secret_file_data(decInfo) == e_failure)
        goto failure;

    fclose(decInfo->fptr_stego_image);
    fclose(decInfo->fptr_output);

    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output = NULL;

    printf("\nSUCCESS: Decoding completed!\n");

    return e_success;

failure:

    if (decInfo->fptr_stego_image != NULL)
        fclose(decInfo->fptr_stego_image);

    if (decInfo->fptr_output != NULL)
        fclose(decInfo->fptr_output);

    decInfo->fptr_stego_image = NULL;
    decInfo->fptr_output = NULL;

    return e_failure;
}