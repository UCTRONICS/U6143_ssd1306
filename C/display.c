/******
Demo for ssd1306 i2c driver for  Raspberry Pi 
******/
#include <stdio.h>
#include "ssd1306_i2c.h"
#include <unistd.h>
#include <time.h>



int main(void) 
{
    unsigned char symbol=0;
    ssd1306_begin(SSD1306_I2C_ADDRESS);      //LCD Screen initialization
    if(i2cd<0)
    {
        printf("I2C device failed to open\r\n");
        return 0;
    }
    nanosleep(&((struct timespec){ .tv_sec = 0, .tv_nsec = 150 * 1000 * 1000 }), NULL);                                                  //Short delay Ensure the normal response of the lower function                                                  //Short delay Ensure the normal response of the lower function
    FirstGetIpAddress();                        //Get IP address
    while(1)
    {
        LCD_Display(symbol);
        sleep(1);
        sleep(1);
        sleep(1);
        symbol++;
        if(symbol==3)
        {
          symbol=0;
        }
    }
}
