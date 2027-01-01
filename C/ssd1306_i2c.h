/*********************************************************************
*This is UCTRONICS ssd1306 library header file;
This library just support 128X32 lcd with i2c interface;
*********************************************************************/
#ifndef SSD1306_I2C_H_
#define SSD1306_I2C_H_

extern int i2c_fd;

/**********Select display temperature type**************/
#define CELSIUS 0
#define FAHRENHEIT 1
#define TEMPERATURE_TYPE CELSIUS
/**********Select display temperature type**************/

/**********Select display network IP type**************/
#define ETH0_ADDRESS "eth0"
#define WLAN0_ADDRESS "wlan0"
#define IPADDRESS_TYPE ETH0_ADDRESS
/**********Select display network IP type**************/

void ssd1306_begin(unsigned int i2caddr);
void LCD_Display(unsigned char symbol, char IPSource[20]);
void LCD_DisplayCpuMemory(void);
void LCD_DisplaySdMemory(void);
char* GetIpAddress(void);
double ObtainTemperature(void);
#endif /* _SSD1306_I2C_H_ */
