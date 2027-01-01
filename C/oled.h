#include <stdint.h>
#include <stdio.h>
#include <time.h>
#include "bmp.h"
#include "oled_fonts.h"

/************************Turn off the IP display. Can customize the display****************/
#define IP_DISPLAY_OPEN 0
#define IP_DISPLAY_CLOSE 1
#define IP_SWITCH IP_DISPLAY_OPEN
#define CUSTOM_DISPLAY "UCTRONICS"
/************************Turn off the IP display. Can customize the display****************/

#define OLED_CMD 0               // command
#define OLED_DATA 1              // data

#define SSD1306_LCD_WIDTH 128

extern int i2c_fd;

// To send data
static inline void Write_IIC_Data(unsigned char IIC_Data) {
    unsigned char msg[2] = {0x40, 0};
    msg[1] = IIC_Data;
    write(i2c_fd, msg, 2);
}

// Send the command
static inline void Write_IIC_Command(unsigned char IIC_Command) {
    unsigned char msg[2] = {0x00, 0};
    msg[1] = IIC_Command;
    write(i2c_fd, msg, 2);
}

// Write a byte
static inline void OLED_WR_Byte(unsigned char dat, unsigned cmd) {
    if (cmd) {
        Write_IIC_Data(dat);
    } else {
        Write_IIC_Command(dat);
    }

    nanosleep(&((struct timespec){.tv_sec = 0, .tv_nsec = 500 * 1000}), NULL);
}

static inline void OLED_Init() {
    OLED_WR_Byte(0xAE, OLED_CMD); // Disable display
    OLED_WR_Byte(0x40, OLED_CMD); //---set low column address
    OLED_WR_Byte(0xB0, OLED_CMD); //---set high column address
    OLED_WR_Byte(0xC8, OLED_CMD); //-not offset
    OLED_WR_Byte(0x81, OLED_CMD); // Set Contrast
    OLED_WR_Byte(0xff, OLED_CMD);
    OLED_WR_Byte(0xa1, OLED_CMD);
    OLED_WR_Byte(0xa6, OLED_CMD);
    OLED_WR_Byte(0xa8, OLED_CMD);
    OLED_WR_Byte(0x1f, OLED_CMD);
    OLED_WR_Byte(0xd3, OLED_CMD);
    OLED_WR_Byte(0x00, OLED_CMD);
    OLED_WR_Byte(0xd5, OLED_CMD);
    OLED_WR_Byte(0xf0, OLED_CMD);
    OLED_WR_Byte(0xd9, OLED_CMD);
    OLED_WR_Byte(0x22, OLED_CMD);
    OLED_WR_Byte(0xda, OLED_CMD);
    OLED_WR_Byte(0x02, OLED_CMD);
    OLED_WR_Byte(0xdb, OLED_CMD);
    OLED_WR_Byte(0x49, OLED_CMD);
    OLED_WR_Byte(0x8d, OLED_CMD);
    OLED_WR_Byte(0x14, OLED_CMD);
    OLED_WR_Byte(0xaf, OLED_CMD);
}

// Coordinate setting
static inline void OLED_Set_Pos(unsigned char x, unsigned char y) {
    OLED_WR_Byte(0xb0 + y, OLED_CMD);
    OLED_WR_Byte(((x & 0xf0) >> 4) | 0x10, OLED_CMD);
    OLED_WR_Byte((x & 0x0f), OLED_CMD);
}

static inline void OLED_ShowChar(unsigned char x, unsigned char y, unsigned char chr, unsigned char Char_Size) {
    unsigned char c = 0;
    unsigned char i = 0;
    c = chr - ' '; // Get the offset value
    if (x > SSD1306_LCD_WIDTH - 1) {
        x = 0;
        y = y + 2;
    }
    if (Char_Size == 16) {
        OLED_Set_Pos(x, y);
        for (i = 0; i < 8; i++)
            OLED_WR_Byte(F8X16[c * 16 + i], OLED_DATA);
        OLED_Set_Pos(x, y + 1);
        for (i = 0; i < 8; i++)
            OLED_WR_Byte(F8X16[c * 16 + i + 8], OLED_DATA);
    } else {
        OLED_Set_Pos(x, y);
        for (i = 0; i < 6; i++)
            OLED_WR_Byte(F6x8[c][i], OLED_DATA);
    }
}

// Displays a string of characters
static inline void OLED_ShowString(unsigned char x, unsigned char y, const char *chr, unsigned char Char_Size) {
    for (size_t j = 0; chr[j] != '\0'; j++) {
        OLED_ShowChar(x, y, chr[j], Char_Size);
        x += 8;
        if (x > 120) {
            x = 0;
            y += 2;
        }
    }
}

static inline unsigned int oled_pow(unsigned char m, unsigned char n) {
    unsigned int result = 1;
    while (n--) result *= m;
    return result;
}

// According to digital
// x,y :Starting point coordinates
// len :Number of digits
// size:The font size
// mode:	0,Fill mode;1,Stacking patterns
// num:(0~4294967295);
static inline void OLED_ShowNum(unsigned char x, unsigned char y, unsigned int num, unsigned char len, unsigned char size2) {
    unsigned char temp;
    unsigned char displayEnabled = 0;
    for (unsigned char t = 0; t < len; t++) {
        temp = (num / oled_pow(10, len - t - 1)) % 10;
        if (displayEnabled == 0 && t < (len - 1)) {
            if (temp == 0) {
                OLED_ShowChar(x + (size2 / 2) * t, y, ' ', size2);
                continue;
            } else displayEnabled = 1;
        }
        OLED_ShowChar(x + (size2 / 2) * t, y, temp + '0', size2);
    }
}

/***********Display the BMP image    128X32    Starting point coordinates(x,y),The range of x 0~127     The range of y 0~4*****************/
static inline void OLED_DrawBMP(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char BMP_Array[][512], unsigned char symbol) {
    unsigned int j = 0;

    for (uint8_t y = y0; y < y1; y++) {
        OLED_Set_Pos(x0, y);
        for (size_t x = x0; x < x1; x++) {
            OLED_WR_Byte(BMP_Array[symbol][j++], OLED_DATA);
        }
    }
}

static inline void OLED_DrawPartBMP(unsigned char x0, unsigned char y0, unsigned char x1, unsigned char y1, unsigned char BMP_Array[][512], unsigned char symbol) {
    unsigned int j = x1 * y0;

    for (uint8_t y = y0; y < y1; y++) {
        OLED_Set_Pos(x0, y);
        for (size_t x = x0; x < x1; x++) {
            OLED_WR_Byte(BMP_Array[symbol][j++], OLED_DATA);
        }
    }
}

/*
 *	Clear specified row
 */
static inline void OLED_ClearLint(unsigned char x1, unsigned char x2) {
    for (uint8_t i = x1; i < x2; i++) {
        OLED_WR_Byte(0xb0 + i, OLED_CMD); // Set page address
        OLED_WR_Byte(0x00, OLED_CMD);         // Sets the display location - column low address
        OLED_WR_Byte(0x10, OLED_CMD);         // Sets the display location - column high address
        for (size_t n = 0; n < 128; n++)
            OLED_WR_Byte(0, OLED_DATA);
    }
}

static inline void OLED_Clear(void) {
    for (uint8_t i = 0; i < 4; i++) {
        OLED_WR_Byte(0xb0 + i, OLED_CMD);
        OLED_WR_Byte(0x00, OLED_CMD);
        OLED_WR_Byte(0x10, OLED_CMD);
        for (size_t n = 0; n < 128; n++)
            OLED_WR_Byte(0, OLED_DATA);
    }
}

static inline void OLED_DisplayTemperature(char IPSource[20], unsigned char temp, const char cpuLoad[10], uint8_t tempType, char* (*GetIpAddress)(void)) {
    OLED_Clear(); // Remove the interface
    OLED_DrawBMP(0, 0, 128, 4, BMP, tempType);
    if (IP_SWITCH == IP_DISPLAY_OPEN) {
        snprintf(IPSource, sizeof(char) * 20, "%s", GetIpAddress()); // Get the IP address of the device's wireless network card
        OLED_ShowString(0, 0, IPSource, 8);                          // Send the IP address to the lower machine
    } else {
        OLED_ShowString(0, 0, CUSTOM_DISPLAY, 8); // Send the IP address to the lower machine
    }

    if (temp >= 100) {
        OLED_ShowChar(50, 3, temp / 100 + '0', 8);     // According to the temperature
        OLED_ShowChar(58, 3, temp / 10 % 10 + '0', 8); // According to the temperature
        OLED_ShowChar(66, 3, temp % 10 + '0', 8);
    } else if (temp < 100 && temp >= 10) {
        OLED_ShowChar(58, 3, temp / 10 + '0', 8); // According to the temperature
        OLED_ShowChar(66, 3, temp % 10 + '0', 8);
    } else {
        OLED_ShowChar(66, 3, temp + '0', 8);
    }
    OLED_ShowString(87, 3, cpuLoad, 8); // Display CPU load
}

static inline void OLED_DisplayCpuMemory(const char free[10], const char Total[10]) {
    OLED_ClearLint(2, 4);
    OLED_DrawPartBMP(0, 2, 128, 4, BMP, 2);
    OLED_ShowString(55, 3, free, 8);
    OLED_ShowString(90, 3, Total, 8);
}

static inline void OLED_DisplaySdMemory(unsigned int MemSize, const char totalsize_GB[10], unsigned long long size, const char usedSize_GB[10]) {
    OLED_ClearLint(2, 4);
    OLED_DrawPartBMP(0, 2, 128, 4, BMP, 3);
    if (MemSize > 0 && MemSize < 10) {
        OLED_ShowString(106, 3, totalsize_GB, 8);
    } else if (MemSize >= 10 && MemSize < 100) {
        OLED_ShowString(98, 3, totalsize_GB, 8);
    } else {
        OLED_ShowString(90, 3, totalsize_GB, 8);
    }
    if (size > 0 && size < 10) {
        OLED_ShowString(65, 3, usedSize_GB, 8);
    } else if (size >= 10 && size < 100) {
        OLED_ShowString(58, 3, usedSize_GB, 8);
    } else {
        OLED_ShowString(55, 3, usedSize_GB, 8);
    }
}