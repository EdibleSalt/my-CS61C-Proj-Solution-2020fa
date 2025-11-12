/************************************************************************
**
** NAME:        gameoflife.c
**
** DESCRIPTION: CS61C Fall 2020 Project 1
**
** AUTHOR:      Justin Yokota - Starter Code
**				YOUR NAME HERE
**
**
** DATE:        2020-08-23
**
**************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <inttypes.h>
#include "imageloader.h"
#include <stdbool.h>


//Determines what color the cell at the given row/col should be. This function allocates space for a new Color.
//Note that you will need to read the eight neighbors of the cell in question. The grid "wraps", so we treat the top row as adjacent to the bottom row
//and the left column as adjacent to the right column.
int cicrlar(int n,int m){
	// This is a common way to handle modular arithmetic for wrapping around.
	// It ensures that negative numbers wrap correctly, e.g., -1 becomes m-1.
	return (n % m + m) % m;
}

Color *evaluateOneCell(Image *image, int row, int col, uint32_t rule)
{
	Color *newColor = malloc(sizeof(Color));
	if (!newColor) {
		return NULL; // Allocation failed
	}

	Color currentColor = image->image[row][col];
	
	// Process each color channel (R, G, B) independently.
	for (int channel = 0; channel < 3; channel++) {
		// This treats the Color struct as an array of 3 bytes.
		uint8_t *current_channel_byte_ptr = (uint8_t*)&currentColor;
		
		// We will build the new byte for this channel bit by bit.
		uint8_t new_byte = 0;

		// Iterate through each of the 8 bits of the byte.
		for (int bit_offset = 0; bit_offset < 8; bit_offset++) {
			int live_neighbors = 0;

			// Count live neighbors for the current bit.
			for (int i = -1; i <= 1; i++) {
				for (int j = -1; j <= 1; j++) {
					if (i == 0 && j == 0) {
						continue;
					}
					int neighbor_row = cicrlar(row + i, image->rows);
					// FIX 1: Use 'j' for the column offset, not 'i'.
					int neighbor_col = cicrlar(col + j, image->cols);
					
					Color neighborColor = image->image[neighbor_row][neighbor_col];
					uint8_t neighbor_byte = ((uint8_t*)&neighborColor)[channel];

					// Check if the corresponding bit is "alive" (is 1).
					if ((neighbor_byte >> bit_offset) & 1) {
						live_neighbors++;
					}
				}
			}

			bool is_alive = (*current_channel_byte_ptr >> bit_offset) & 1;
			int new_bit;

			// FIX 2: Apply the Game of Life rule correctly.
			if (is_alive) {
				// Survival rule: check bits 9-17. Shift by (count + 9).
				new_bit = (rule >> (live_neighbors + 9)) & 1;
			} else {
				// Birth rule: check bits 0-8. Shift by (count).
				new_bit = (rule >> live_neighbors) & 1;
			}
			
			// Set the newly calculated bit in the new byte.
			if (new_bit) {
				new_byte |= (1 << bit_offset);
			}
		}
		// Assign the fully constructed new byte to the new color.
		((uint8_t*)newColor)[channel] = new_byte;
	}
	return newColor;
}

//The main body of Life; given an image and a rule, computes one iteration of the Game of Life.
//You should be able to copy most of this from steganography.c
Image *life(Image *image, uint32_t rule)
{
	Image *nextframe = malloc(sizeof(Image));
	if (!nextframe) return NULL;

	uint32_t rows = image->rows;
	uint32_t cols = image->cols;
	nextframe->rows = rows;
	nextframe->cols = cols;

	nextframe->image = malloc(sizeof(Color*) * rows);
	if (!nextframe->image) {
		free(nextframe);
		return NULL;
	}

	for (uint32_t row = 0; row < rows; row++) {
		nextframe->image[row] = malloc(sizeof(Color) * cols);
		if (!nextframe->image[row]) {
			// Clean up previously allocated rows
			for (uint32_t k = 0; k < row; k++) {
				free(nextframe->image[k]);
			}
			free(nextframe->image);
			free(nextframe);
			return NULL;
		}

		for (uint32_t col = 0; col < cols; col++) {
			Color *newCellColor = evaluateOneCell(image, row, col, rule);
			if (!newCellColor) { /* Handle allocation failure inside evaluateOneCell */ }
			nextframe->image[row][col] = *newCellColor;
			free(newCellColor);
		}
	}
	return nextframe;
}

/*
Loads a .ppm from a file, computes the next iteration of the game of life, then prints to stdout the new image.

argc stores the number of arguments.
argv stores a list of arguments. Here is the expected input:
argv[0] will store the name of the program (this happens automatically).
argv[1] should contain a filename, containing a .ppm.
argv[2] should contain a hexadecimal number (such as 0x1808). Note that this will be a string.
You may find the function strtol useful for this conversion.
If the input is not correct, a malloc fails, or any other error occurs, you should exit with code -1.
Otherwise, you should return from main with code 0.
Make sure to free all memory before returning!

You may find it useful to copy the code from steganography.c, to start.
*/
int main(int argc, char **argv)
{
	if (argc != 3) {
		printf("usage: ./gameOfLife filename rule\n"
	"filename is an ASCII PPM file (type P3) with maximum value 255\n"
	"rule is a hex number beginning with 0x; Life is 0x1808.\n");
		return -1;
	}

	char* filename = argv[1];
	// Use uint32_t for the rule to match the function signature.
	uint32_t rule = strtol(argv[2], NULL, 0);

	Image *lastframe = readData(filename);
	if (lastframe == NULL) {
		// Error message is typically printed by readData
		return -1;
	}

	Image *nextframe = life(lastframe, rule);
	if (nextframe == NULL) {
		// Handle malloc failure in life()
		freeImage(lastframe);
		printf("Error: Malloc failed during life simulation.\n");
		return -1;
	}
	
	freeImage(lastframe);
	writeData(nextframe);

	// FIX 3: Free the nextframe image to prevent a memory leak.
	freeImage(nextframe);
	
	return 0;
}
