#ifndef JUYTI001_WRITE_H
#define JUYTI001_WRITE_H

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include "serialATmega.h"
#include "spiAVR.h"

 const uint8_t font[42][5] = {
    { 0x7C, 0x12, 0x11, 0x12, 0x7C }, // 'A' (No change)
    { 0x6C, 0x91, 0x91, 0x91, 0xFF }, // 'B' (No change)
    { 0x22, 0x41, 0x41, 0x41, 0x3E }, // 'C' (Mirrored)
    { 0x1C, 0x22, 0x41, 0x41, 0x7F }, // 'D' (Mirrored)
    { 0x41, 0x49, 0x49, 0x49, 0x7F }, // 'E' (No change)
    { 0x01, 0x09, 0x09, 0x09, 0x7F }, // 'F' (No change)
    { 0x7A, 0x49, 0x49, 0x41, 0x3E }, // 'G' (Mirrored)
    { 0x7F, 0x08, 0x08, 0x08, 0x7F }, // 'H' (No change)
    { 0x00, 0x41, 0x7F, 0x41, 0x00 }, // 'I' (No change)
    { 0x01, 0x3F, 0x41, 0x40, 0x20 }, // 'J' (Mirrored)
    { 0x41, 0x22, 0x14, 0x08, 0x7F }, // 'K' (Mirrored)
    { 0x40, 0x40, 0x40, 0x40, 0x7F }, // 'L' (No change)
    { 0x7F, 0x02, 0x0C, 0x02, 0x7F }, // 'M' (No change)
    { 0x7F, 0x10, 0x08, 0x04, 0x7F }, // 'N' (Mirrored)
    { 0x3E, 0x41, 0x41, 0x41, 0x3E }, // 'O' (No change)
    { 0x06, 0x09, 0x09, 0x09, 0x7F }, // 'P' (Mirrored)
    { 0x5E, 0x21, 0x51, 0x41, 0x3E }, // 'Q' (Mirrored)
    { 0x46, 0x29, 0x19, 0x09, 0x7F }, // 'R' (Mirrored)
    { 0x31, 0x49, 0x49, 0x49, 0x46 }, // 'S' (Mirrored)
    { 0x01, 0x01, 0x7F, 0x01, 0x01 }, // 'T' (No change)
    { 0x3F, 0x40, 0x40, 0x40, 0x3F }, // 'U' (No change)
    { 0x1F, 0x20, 0x40, 0x20, 0x1F }, // 'V' (No change)
    { 0x7F, 0x20, 0x18, 0x20, 0x7F }, // 'W' (No change)
    { 0x63, 0x14, 0x08, 0x14, 0x63 }, // 'X' (No change)
    { 0x03, 0x04, 0x78, 0x04, 0x03 }, // 'Y' (No change)
    { 0x43, 0x45, 0x49, 0x51, 0x61 }, // 'Z' (Mirrored)
    { 0x00, 0x14, 0x14, 0x00, 0x00 }, // ':'
    { 0x00, 0x00, 0x00, 0x00, 0x00 }, // ' ' 
    { 0x00, 0x07, 0x00, 0x07, 0x00 }, // '"'
    { 0x14, 0x7F, 0x14, 0x7F, 0x14 }, // '#'
    { 0x24, 0x2A, 0x7F, 0x2A, 0x12 }, // '$'
    { 0x23, 0x13, 0x08, 0x64, 0x62 }, // '%'
    { 0x36, 0x49, 0x55, 0x22, 0x50 }, // '&'
    { 0x00, 0x05, 0x03, 0x00, 0x00 }, // '''
    { 0x00, 0x1C, 0x22, 0x41, 0x00 }, // '('
    { 0x00, 0x41, 0x22, 0x1C, 0x00 }, // ')'
    { 0x14, 0x08, 0x3E, 0x08, 0x14 }, // '*'
    { 0x08, 0x08, 0x3E, 0x08, 0x08 }, // '+'
    { 0x00, 0x50, 0x30, 0x00, 0x00 }, // ','
    { 0x08, 0x08, 0x08, 0x08, 0x08 }, // '-'
    { 0x00, 0x60, 0x60, 0x00, 0x00 }, // '.'
    { 0x20, 0x10, 0x08, 0x04, 0x02 }, // '/'

};


void DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    // Set column address (CASET)
    Send_Command(0x2A);  // CASET
    Send_data(0x00);     // Start column high byte
    Send_data(x & 0xFF); // Start column low byte
    Send_data(0x00);     // End column high byte
    Send_data(x & 0xFF); // End column low byte

    // Set row address (RASET)
    Send_Command(0x2B);  // RASET
    Send_data(0x00);     // Start row high byte
    Send_data(y & 0xFF); // Start row low byte
    Send_data(0x00);     // End row high byte
    Send_data(y & 0xFF); // End row low byte

    // Write pixel data (RAMWR)
    Send_Command(0x2C);  // RAMWR
    Send_data((color >> 8) & 0xFF); // Send high byte of color
    Send_data(color & 0xFF);        // Send low byte of color
}

/*
void DrawChar(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg) {
    for (uint8_t i = 0; i < 5; i++) { // Character width is 5 pixels
        uint8_t line = font[c - 'A'][i]; // Get the font data for the character

        for (uint8_t j = 0; j < 8; j++) { // Character height is 8 pixels
            if (line & (1 << (7 - j))) { // Check each bit from MSB to LSB
                DrawPixel(x + i, y + j, color); // Correct vertical position
            } else {
                DrawPixel(x + i, y + j, bg); // Correct vertical position
            }
        }
    }
}
    */

void DrawChar(uint16_t x, uint16_t y, char c, uint16_t color, uint16_t bg, uint8_t scale) {
    uint8_t line = 0;
    for (uint8_t i = 0; i < 5; i++) {  // 5 columns
        if (c == ' ') {
            line = 0;
        }
        else if (c == '.') {
            line = font[40][i];
        }
        else {
            line = font[c - 'A'][i];
        }

        for (uint8_t j = 0; j < 8; j++) {  // 8 rows
            uint16_t pixelColor = (line & (1 << (7 - j))) ? color : bg;

            // Draw a scale×scale block
            for (uint8_t dx = 0; dx < scale; dx++) {
                for (uint8_t dy = 0; dy < scale; dy++) {
                    DrawPixel(x + i * scale + dx, y + j * scale + dy, pixelColor);
                }
            }
        }
    }
}

void DrawBox(uint16_t x, uint16_t y, uint16_t width, uint16_t height, uint16_t color) {
    // Top border
    for (uint16_t i = 0; i < width; i++)
        DrawPixel(x + i, y, color);

    // Bottom border
    for (uint16_t i = 0; i < width; i++)
        DrawPixel(x + i, y + height - 1, color);

    // Left border
    for (uint16_t j = 0; j < height; j++)
        DrawPixel(x, y + j, color);

    // Right border
    for (uint16_t j = 0; j < height; j++)
        DrawPixel(x + width - 1, y + j, color);
}

void DrawString(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg) {
    while (*str) {
        DrawChar(x, y, *str++, color, bg, 1);
        x -= 6; // Advance x position (5 pixels + 1 pixel spacing)
    }
}
void DrawStringFast(uint16_t x, uint16_t y, const char *str, uint16_t color, uint16_t bg) {
    uint16_t startX = x;
    for (const char *p = str; *p; p++) {
        DrawChar(startX, y, *p, color, bg, 1);
        startX += 6;  // move forward 5px + 1px spacing
    }
}


void DrawStringBig(int x, int y, const char *str, uint16_t color, uint16_t bg, uint8_t scale) {
    while (*str) {
        DrawChar(x, y, *str, color, bg, scale);
        x -= 6 * scale;   // 5px wide font + 1px spacing, multiplied by scale
        str++;
    }
}




void display_screen_two() {
    DrawString(122,120, "PLAYER TWO PICK",0xFFFF, 0x0000);
}

void clear_whole_screen() {
    // Set window to full screen
    Send_Command(0x2A);  // CASET
    Send_data(0x00); Send_data(0);
    Send_data(0x00); Send_data(127);

    Send_Command(0x2B);  // RASET
    Send_data(0x00); Send_data(0);
    Send_data(0x00); Send_data(127);

    // Write RAM
    Send_Command(0x2C);  // RAMWR

    // Fill with black
    for (int i = 0; i < (128 * 128); i++) {
        Send_data(0x00);
        Send_data(0x00);
        Send_data(0x00);
    }

    // Done
    SetCSToHigh_display_one();
}

void turn_gameOff(){

    SetCSToLow_display_one();  // turn on communication for display one
    SetCSToHigh_display_two(); // turn off communication for display two
    
    clear_whole_screen();

    SetCSToHigh_display_one();  // turn on communication for display one
    SetCSToLow_display_two(); // turn off communication for display two
    
    clear_whole_screen();

    SetCSToLow_display_one();  // turn on communication for display one
    SetCSToHigh_display_two(); // turn off communication for display two
}

#endif 
