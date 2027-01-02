/******
Demo for ssd1306 i2c driver for  Raspberry Pi
******/
#include <stdio.h>
#include "ssd1306_i2c.h"
#include <unistd.h>
#include <time.h>

#define SSD1306_I2C_ADDRESS 0x3C // 011110+SA0+RW - 0x0C

int main(void) {
    unsigned char symbol = 0;
    ssd1306_begin(SSD1306_I2C_ADDRESS); // LCD Screen initialization
    if (i2c_fd < 0) {
        printf("I2C device failed to open\r\n");
        return 0;
    }
    // Short delay Ensure the normal response of the lower function
    nanosleep(&((struct timespec){.tv_sec = 0, .tv_nsec = 150 * 1000 * 1000}), NULL);
    while (1) {
        LCD_Display(symbol);
        sleep(3);
        symbol = (symbol + 1) % 4;
    }
}
