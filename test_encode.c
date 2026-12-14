
#include <stdio.h>
#include "encode.h"
#include "types.h"

int main()
{
    EncodeInfo encInfo;

    encInfo.src_image_fname = "beautiful.bmp";
    encInfo.secret_fname = "secret.txt";
    encInfo.stego_image_fname = "stego_img.bmp";

    printf("\n");
    printf("================================\n");
    printf("     STEGANOGRAPHY ENCODER\n");
    printf("================================\n");

    if (do_encoding(&encInfo) == e_success)
    {
        printf("Output image: stego_img.bmp\n");
        printf("Secret file encoded successfully!\n");
    }
    else
    {
        printf("ERROR: Encoding failed!\n");
        return 1;
    }

    return 0;
}
