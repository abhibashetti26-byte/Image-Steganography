#include <stdio.h>
#include "decode.h"

int main()
{
    DecodeInfo decInfo = {0};

    decInfo.stego_image_fname = "stego_img.bmp";
    decInfo.output_fname = "decoded.txt";

    printf("\n");
    printf("================================\n");
    printf("     STEGANOGRAPHY DECODER\n");
    printf("================================\n");

    if (do_decoding(&decInfo) == e_success)
    {
        printf("Output file: decoded.txt\n");
        printf("Secret message extracted successfully!\n");
    }
    else
    {
        printf("ERROR: Decoding failed!\n");
        return 1;
    }

    return 0;
}