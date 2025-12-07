#ifndef PLAYER_GRIDS_H
#define PLAYER_GRIDS_H

#include <stdio.h>
#include <stdlib.h>
#include "serialATmega.h"
#include "spiAVR.h"
#include "juyti001_write.h"

int shipLengths[7] = {4, 3, 3, 3, 2, 2, 0};   // lengths of each ship

uint8_t player1Board[8][8] = {0};
uint8_t player2Board[8][8] = {0};

unsigned int gridX = 0;
unsigned int gridY = 0;



void SetCell(uint8_t board[8][8], uint8_t row, uint8_t col, uint8_t value) {
    if (row < 8 && col < 8) {
        board[row][col] = value;   // value = 0 or 1
    }
}

void PlaceShip(uint8_t board[8][8], uint8_t col, uint8_t row,
               uint8_t length, uint8_t horizontal)
{
    for (uint8_t i = 0; i < length; i++) {
        if (!horizontal) {
            if (col + i < 8) board[row][col + i] = 1;
        } else {
            if (row + i < 8) board[row + i][col] = 1;
        }
    }
}

void updateGridPositions(unsigned int currShipPlaceX, unsigned int currShipPlaceY)
{
    const unsigned int originX = 102;   // bottom-left corner X
    const unsigned int originY = 2;     // bottom-left corner Y
    const unsigned int cellSize = 12;   // spacing of grid cells

    // Compute grid positions
    if (currShipPlaceX <= originX)
        gridX = (originX - currShipPlaceX) / cellSize;
    else
        gridX = 0;

    if (currShipPlaceY >= originY)
        gridY = (currShipPlaceY - originY) / cellSize;
    else
        gridY = 0;

    // Clamp to 0–7
    if (gridX > 7) gridX = 7;
    if (gridY > 7) gridY = 7;
}

// Returns 1 if the ship can be placed, 0 if it would go out of bounds or hit another ship
uint8_t CanPlaceShip(uint8_t board[8][8], uint8_t col, uint8_t row, uint8_t length, uint8_t horizontal) {
    for (uint8_t i = 0; i < length; i++) {
        uint8_t r = !horizontal ? row : row + i;
        uint8_t c = !horizontal ? col + i : col;

        // Check bounds
        if (r >= 8 || c >= 8) return 0;

        // Check if cell is already occupied
        if (board[r][c] == 1) return 0;
    }
    return 1; // all cells are free
}


void ClearBoard(uint8_t board[8][8]) {
    for (int r = 0; r < 8; r++) {
        for (int c = 0; c < 8; c++) {
            board[r][c] = 0;
        }
    }
}

void PrintBoard(uint8_t board[8][8]) {
    char rowBuffer[64];

    // Print from TOP (row 7) to BOTTOM (row 0)
    for (int r = 7; r >= 0; r--) {
        int idx = 0;

        for (int c = 0; c < 8; c++) {
            rowBuffer[idx++] = board[r][c] + '0'; // convert number to char
            rowBuffer[idx++] = ' ';
        }

        rowBuffer[idx] = '\0';
        serial_println(rowBuffer);
    }
}




#endif

