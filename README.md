# Image Steganography using C

## Project Overview
Image Steganography is a C programming project that hides secret text messages inside BMP images and extracts them whenever required.

This project uses the Least Significant Bit (LSB) technique to embed secret information into an image without visibly changing its appearance.

## Features
- Hide secret text messages inside BMP images.
- Extract hidden messages from encoded images.
- Verify the magic string before decoding.
- Support secret file extensions and file sizes.
- Preserve the original image.

## Technologies Used
- C Programming
- File Handling
- Pointers
- Structures
- Bitwise Operations
- BMP Image Processing

## Project Files
- `main.c` – Main program (if included).
- `encode.c` – Encoding implementation.
- `encode.h` – Encoding function declarations.
- `decode.c` – Decoding implementation.
- `decode.h` – Decoding function declarations.
- `common.h` – Common definitions.
- `types.h` – Data types.
- `test_encode.c` – Encoding test program.
- `test_decode.c` – Decoding test program.

## How to Compile and Run

### Encoding
```bash
gcc -o test_encode test_encode.c encode.c
./test_encode
```

### Decoding
```bash
gcc -o test_decode test_decode.c decode.c
./test_decode
```

## Testing
The project was tested by encoding a secret text file into a BMP image and decoding it successfully.

The extracted file was compared with the original file using the `cmp` command.

## Learning Outcomes
- Understanding image steganography.
- Practical implementation of C programming concepts.
- Working with file handling and bitwise operations.
- Understanding encoding and decoding techniques.

## Author
Abhishek

Electronics and Communication Engineering (ECE)
