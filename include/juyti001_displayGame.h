#ifndef DISPLAYGAME_H
#define DISPLAYGAME_H

#include <stdio.h>
#include <stdlib.h>
#include "serialATmega.h"
#include "spiAVR.h"
#include "juyti001_write.h"
#include "juyti001_playerGrids.h"

#define BLACK   0x0000
#define WHITE   0xFFFF
#define RED     0xF800
#define GREEN   0x07E0
#define BLUE    0x001F
#define YELLOW  0xFFE0
#define CYAN    0x07FF
#define MAGENTA 0xF81F
#define ORANGE  0xFC00
#define BROWN   0xA145

int currShipPlaceX = 78;
int currShipPlaceY = 50;
int shipDirection = 0; //0 for horizontal 1 for vertical
int currCellNum = shipLengths[0];




void DrawFilledBox(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color) {
    for (uint16_t j = 0; j < height; j++) {
        for (uint16_t i = 0; i < width; i++) {
            DrawPixel(x + i, y + j, color);
        }
    }
}


void DisplayP1Board() {
    //SetCSToHigh_display_one(); //turn off communicatoon for display one
    //SetCSToHigh_display_two(); //turn off communicatoon for display one

    SetCSToLow_display_two(); //turn on communication for display two
    SetCSToHigh_display_one(); //turn off communication for display one
    
    for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
    }

    int startingX = 17;
    int startingY = 1;

    for (long i = startingX; i < 111; i += 12) {  // Rectangle size: 129x128 pixels
        for (long j = startingY; j < 97; j += 12) {  // Rectangle size: 129x128 pixels
            DrawBox(i, j , 13, 13, 0xFFFF);
        }
    }
}
void DisplayP1BoardWithShips() {
    
    for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
    }

    int startingX = 17;
    int startingY = 1;

    for (long i = startingX; i < 111; i += 12) {  // Rectangle size: 129x128 pixels
        for (long j = startingY; j < 97; j += 12) {  // Rectangle size: 129x128 pixels
            DrawBox(i, j , 13, 13, 0xFFFF);
        }
    }

    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t col = 0; col < 8; col++) {
            if (player1Board[row][col] == 1) {
                // Compute pixel position
                int pixelX = 102 - col * 12;
                int pixelY = 2 + row * 12;

                DrawFilledBox(pixelX, pixelY, 11, 11, GREEN);  // ship color
            }
        }
    }
}

void DisplayP2Board() {
    // Set communication for Player 2 display
    SetCSToLow_display_one();  // turn on communication for display one
    SetCSToHigh_display_two(); // turn off communication for display two

    for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
    }

    int startingX = 17;
    int startingY = 1;

    for (long i = startingX; i < 111; i += 12) {  // Rectangle size: 129x128 pixels
        for (long j = startingY; j < 97; j += 12) {  // Rectangle size: 129x128 pixels
            DrawBox(i, j , 13, 13, 0xFFFF);
        }
    }
}

void DisplayP2BoardWithShips() {

    for (long j = 0; j < (129 * 128); j++) {  // Rectangle size: 129x128 pixels
        Send_data(0x00);  // Make the whole display black
        Send_data(0x00);  
        Send_data(0x00); 
    }

    int startingX = 17;
    int startingY = 1;

    for (long i = startingX; i < 111; i += 12) {  // Rectangle size: 129x128 pixels
        for (long j = startingY; j < 97; j += 12) {  // Rectangle size: 129x128 pixels
            DrawBox(i, j , 13, 13, 0xFFFF);
        }
    }

    for (uint8_t row = 0; row < 8; row++) {
        for (uint8_t col = 0; col < 8; col++) {
            if (player2Board[row][col] == 1) {
                // Compute pixel position
                int pixelX = 102 - col * 12;
                int pixelY = 2 + row * 12;

                DrawFilledBox(pixelX, pixelY, 11, 11, GREEN);  // ship color
            }
        }
    }
}



#define GREY10  0x1C1C // Very dark grey

#define GREY50  0x8410   // Medium grey

#define GREY90  0xF7BE   // Very light grey

/*
void DrawBoat(uint16_t startX, uint16_t startY) {
    // Boat pixel art (12x7 pixels)
    // 0 = empty, 1 = color
    // Rows from top to bottom
    const uint16_t hull[7] = {480, 1008, 2040, 4092, 2040, 1008, 480};

    for (int y = 0; y < 7; y++) {
        for (int x = 0; x < 12; x++) {
            uint16_t color = BLACK; // default background
            if (hull[y] & (1 << (11 - x))) {
                // Make top 3 rows white (sail), rest brown (hull)
                if (y < 3) color = WHITE;
                else color = BROWN;
            } else {
                color = BLUE; // water
            }
            DrawPixel(startX + x, startY + y, color);
        }
    }
}
*/




void DrawBoxesHorizontal(uint16_t x, uint16_t y, uint16_t boxWidth, uint16_t boxHeight, uint16_t color, uint16_t count)
{
    for (uint16_t k = 0; k < count; k++) {
        uint16_t boxX = x - k * (boxWidth + 1);  // 1-pixel spacing
        DrawFilledBox(boxX, y, boxWidth, boxHeight, color);
    }
}

void DrawBoxesVertical(uint16_t x, uint16_t y, uint16_t boxWidth, uint16_t boxHeight, uint16_t color, uint16_t count)
{
    for (uint16_t k = 0; k < count; k++) {
        uint16_t boxY = y + k * (boxHeight + 1); // 1-pixel spacing
        DrawFilledBox(x, boxY, boxWidth, boxHeight, color);
    }
}


void MoveBox(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color, uint8_t joyDirection) {
    // 1. Erase old box (fill with black)
    DrawFilledBox(x, y, width, height, BLACK);

    // 2. Move coordinates based on direction
    switch (joyDirection) {
        case 0: // down
            y -= 12;
            currShipPlaceY -= 12;
            break;
        case 1: // up
            y += 12;
            currShipPlaceY += 12;
            break;
        case 2: // right
            x -= 12;
            currShipPlaceX -= 12;
            break;
        case 3: // left
            x += 12;
            currShipPlaceX += 12;
            break;
    }
    DrawFilledBox(x, y, width, height, color);
}

void MoveLongBox(uint16_t x, uint16_t y,uint16_t boxWidth, uint16_t boxHeight, uint16_t color, uint16_t count, uint8_t joyDirection, uint8_t shipDirection, uint8_t board[8][8])
{
    // --------------------------------
    // 1. ERASE old long box
    // --------------------------------
    /*
    if (shipDirection == 0) { 
        // horizontal
        DrawBoxesHorizontal(x, y, boxWidth, boxHeight, BLACK, count);
    } else { 
        // vertical
        DrawBoxesVertical(x, y, boxWidth, boxHeight, BLACK, count);
    }
        */
    //updateGridPositions(currShipPlaceX,currShipPlaceY);
    uint16_t eraseColor;
    for (uint8_t i = 0; i < count; i++) {
        //eraseColor = board[gridX][gridY] == 1 ? BLUE: BLACK;

        if (shipDirection == 0) {
            eraseColor = board[gridY][gridX + i] == 1 ? GREEN: BLACK;
            DrawBoxesHorizontal(x - i * 12, y, boxWidth, boxHeight, eraseColor, 1);
        } else {
            eraseColor = board[gridY + i][gridX] == 1 ? GREEN: BLACK;
            DrawBoxesVertical(x, y + i * 12, boxWidth, boxHeight, eraseColor, 1);
        }
    }
    
        
    // --------------------------------
    // 2. UPDATE POSITION by 12 pixels
    // --------------------------------
    switch (joyDirection) {
        case 0: // down
            y -= 12;
            currShipPlaceY -= 12;
            break;

        case 1: // up
            y += 12;
            currShipPlaceY += 12;
            break;

        case 2: // right
            x -= 12;
            currShipPlaceX -= 12;
            break;

        case 3: // left
            x += 12;
            currShipPlaceX += 12;
            break;
    }

    // --------------------------------
    // 3. DRAW new long box in NEW position
    // --------------------------------
    if (shipDirection == 0) {
        // draw horizontal ship
        DrawBoxesHorizontal(x, y, boxWidth, boxHeight, color, count);
    } else {
        // draw vertical ship
        DrawBoxesVertical(x, y, boxWidth, boxHeight, color, count);
    }
}


#endif