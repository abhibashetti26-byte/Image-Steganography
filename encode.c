
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <stdint.h>

#include "encode.h"
#include "types.h"
#include "common.h"

/* Get BMP pixel data offset */
static uint get_pixel_offset(FILE *fptr)
{
    unsigned char offset[4];

    fseek(fptr, 10, SEEK_SET);

    if (fread(offset, 1, 4, fptr) != 4)
        return 0;

    return (uint)offset[0] |
           ((uint)offset[1] << 8) |
           ((uint)offset[2] << 16) |
           ((uint)offset[3] << 24);
}

/* Get image size */
uint get_image_size_for_bmp(FILE *fptr_image)
{
    uint width, height;

    fseek(fptr_image, 18, SEEK_SET);

    if (fread(&width, sizeof(uint), 1, fptr_image) != 1)
        return 0;

    if (fread(&height, sizeof(uint), 1, fptr_image) != 1)
        return 0;

    printf("Width = %u\n", width);
    printf("Height = %u\n", height);

    return width * height * 3;
}

/* Get file size */
uint get_file_size(FILE *fptr)
{
    long size;

    fseek(fptr, 0, SEEK_END);
    size = ftell(fptr);
    rewind(fptr);

    if (size < 0 || (unsigned long)size > UINT_MAX)
        return 0;

    return (uint)size;
}

/* Open files */
Status open_files(EncodeInfo *encInfo)
{
    encInfo->fptr_src_image =
        fopen(encInfo->src_image_fname, "rb");

    if (encInfo->fptr_src_image == NULL)
    {
        perror("Source image");
        return e_failure;
    }

    encInfo->fptr_secret =
        fopen(encInfo->secret_fname, "rb");

    if (encInfo->fptr_secret == NULL)
    {
        perror("Secret file");
        fclose(encInfo->fptr_src_image);
        encInfo->fptr_src_image = NULL;
        return e_failure;
    }

    encInfo->fptr_stego_image =
        fopen(encInfo->stego_image_fname, "wb");

    if (encInfo->fptr_stego_image == NULL)
    {
        perror("Stego image");

        fclose(encInfo->fptr_src_image);
        fclose(encInfo->fptr_secret);

        encInfo->fptr_src_image = NULL;
        encInfo->fptr_secret = NULL;

        return e_failure;
    }

    return e_success;
}

/* Check capacity */
Status check_capacity(EncodeInfo *encInfo)
{
    uint image_size;
    uint pixel_offset;
    uint secret_size;
    uint extension_size;
    uint64_t required_size;
    uint64_t available_size;

    image_size = get_file_size(encInfo->fptr_src_image);

    pixel_offset = get_pixel_offset(encInfo->fptr_src_image);

    secret_size = get_file_size(encInfo->fptr_secret);

    char *extension = strrchr(encInfo->secret_fname, '.');

    if (extension == NULL)
    {
        printf("ERROR: Secret file extension missing\n");
        return e_failure;
    }

    extension_size = strlen(extension);

    if (extension_size == 0 ||
        extension_size >= MAX_FILE_SUFFIX)
    {
        printf("ERROR: Invalid file extension\n");
        return e_failure;
    }

    if (image_size == 0 || pixel_offset == 0 ||
        pixel_offset > image_size)
    {
        printf("ERROR: Invalid BMP image\n");
        return e_failure;
    }

    available_size = image_size - pixel_offset;

    /* Magic string + extension length + extension
       + secret size + secret data */
    required_size =
        (2 + 4 + extension_size + 4 +
         (uint64_t)secret_size) * 8;

    encInfo->image_capacity = (uint)available_size;
    encInfo->size_secret_file = secret_size;

    if (available_size >= required_size)
    {
        printf("SUCCESS: Image has enough capacity\n");
        return e_success;
    }

    printf("ERROR: Image does not have enough capacity\n");
    return e_failure;
}

/* Copy BMP header */
Status copy_bmp_header(FILE *fptr_src_image,
                       FILE *fptr_dest_image)
{
    uint offset;
    unsigned char buffer[1024];

    offset = get_pixel_offset(fptr_src_image);

    if (offset < 54)
        return e_failure;

    rewind(fptr_src_image);

    while (offset > 0)
    {
        uint count = offset > sizeof(buffer)
                   ? sizeof(buffer) : offset;

        if (fread(buffer, 1, count, fptr_src_image) != count)
            return e_failure;

        if (fwrite(buffer, 1, count, fptr_dest_image) != count)
            return e_failure;

        offset -= count;
    }

    return e_success;
}

/* Encode one byte into image LSB */
Status encode_byte_to_lsb(char data, char *image_buffer)
{
    unsigned char value = (unsigned char)data;

    for (int i = 0; i < 8; i++)
    {
        unsigned char pixel =
            (unsigned char)image_buffer[i];

        pixel = (pixel & 0xFE) |
                ((value >> (7 - i)) & 1);

        image_buffer[i] = (char)pixel;
    }

    return e_success;
}

/* Encode data into image */
Status encode_data_to_image(char *data, int size,
                            FILE *fptr_src_image,
                            FILE *fptr_stego_image)
{
    char image_buffer[8];

    for (int i = 0; i < size; i++)
    {
        if (fread(image_buffer, 1, 8,
                  fptr_src_image) != 8)
            return e_failure;

        if (encode_byte_to_lsb(data[i],
                               image_buffer) == e_failure)
            return e_failure;

        if (fwrite(image_buffer, 1, 8,
                   fptr_stego_image) != 8)
            return e_failure;
    }

    return e_success;
}

/* Encode magic string */
Status encode_magic_string(const char *magic_string,
                           EncodeInfo *encInfo)
{
    return encode_data_to_image(
        (char *)magic_string,
        strlen(magic_string),
        encInfo->fptr_src_image,
        encInfo->fptr_stego_image);
}

/* Encode secret extension */
Status encode_secret_file_extn(const char *file_extn,
                               EncodeInfo *encInfo)
{
    uint length = strlen(file_extn);

    if (encode_data_to_image(
            (char *)&length, sizeof(length),
            encInfo->fptr_src_image,
            encInfo->fptr_stego_image) == e_failure)
        return e_failure;

    return encode_data_to_image(
        (char *)file_extn, length,
        encInfo->fptr_src_image,
        encInfo->fptr_stego_image);
}

/* Encode secret file size */
Status encode_secret_file_size(long file_size,
                               EncodeInfo *encInfo)
{
    uint size;

    if (file_size < 0 ||
        (unsigned long)file_size > UINT_MAX)
        return e_failure;

    size = (uint)file_size;

    return encode_data_to_image(
        (char *)&size, sizeof(size),
        encInfo->fptr_src_image,
        encInfo->fptr_stego_image);
}

/* Encode secret file data */
Status encode_secret_file_data(EncodeInfo *encInfo)
{
    char data;

    rewind(encInfo->fptr_secret);

    for (long i = 0; i < encInfo->size_secret_file; i++)
    {
        if (fread(&data, 1, 1,
                  encInfo->fptr_secret) != 1)
            return e_failure;

        if (encode_data_to_image(
                &data, 1,
                encInfo->fptr_src_image,
                encInfo->fptr_stego_image) == e_failure)
            return e_failure;
    }

    return e_success;
}

/* Copy remaining image data */
Status copy_remaining_img_data(FILE *fptr_src,
                               FILE *fptr_dest)
{
    char buffer[1024];
    size_t count;

    while ((count = fread(buffer, 1,
                          sizeof(buffer), fptr_src)) > 0)
    {
        if (fwrite(buffer, 1, count, fptr_dest) != count)
            return e_failure;
    }

    return e_success;
}

/* Main encoding function */
Status do_encoding(EncodeInfo *encInfo)
{
    char *extension;

    if (open_files(encInfo) == e_failure)
        return e_failure;

    if (check_capacity(encInfo) == e_failure)
        goto failure;

    extension = strrchr(encInfo->secret_fname, '.');

    if (copy_bmp_header(encInfo->fptr_src_image,
                        encInfo->fptr_stego_image) == e_failure)
        goto failure;

    if (encode_magic_string(MAGIC_STRING,
                            encInfo) == e_failure)
        goto failure;

    if (encode_secret_file_extn(extension,
                                encInfo) == e_failure)
        goto failure;

    if (encode_secret_file_size(encInfo->size_secret_file,
                                encInfo) == e_failure)
        goto failure;

    if (encode_secret_file_data(encInfo) == e_failure)
        goto failure;

    if (copy_remaining_img_data(encInfo->fptr_src_image,
                                encInfo->fptr_stego_image) == e_failure)
        goto failure;

    fclose(encInfo->fptr_src_image);
    fclose(encInfo->fptr_secret);
    fclose(encInfo->fptr_stego_image);

    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    printf("\nSUCCESS: Encoding completed!\n");
    return e_success;

failure:
    if (encInfo->fptr_src_image)
        fclose(encInfo->fptr_src_image);

    if (encInfo->fptr_secret)
        fclose(encInfo->fptr_secret);

    if (encInfo->fptr_stego_image)
        fclose(encInfo->fptr_stego_image);

    encInfo->fptr_src_image = NULL;
    encInfo->fptr_secret = NULL;
    encInfo->fptr_stego_image = NULL;

    return e_failure;
}

/* Check operation */
OperationType check_operation_type(char *argv[])
{
    if (argv[1] == NULL)
        return e_unsupported;

    if (strcmp(argv[1], "-e") == 0)
        return e_encode;

    if (strcmp(argv[1], "-d") == 0)
        return e_decode;

    return e_unsupported;
}

/* Read and validate encoding arguments */
Status read_and_validate_encode_args(char *argv[],
                                     EncodeInfo *encInfo)
{
    if (argv[2] == NULL ||
        argv[3] == NULL ||
        argv[4] == NULL)
        return e_failure;

    encInfo->src_image_fname = argv[2];
    encInfo->secret_fname = argv[3];
    encInfo->stego_image_fname = argv[4];

    return e_success;
}
