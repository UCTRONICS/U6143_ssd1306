#include <stdio.h>
#include <string.h>
#include <sys/sysinfo.h>
#include <sys/vfs.h>
#include "ssd1306_i2c.h"
#include <sys/types.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <fcntl.h>
#include <time.h>
#include "oled.h"

int i2c_fd;

// Init SSD1306
void ssd1306_begin(unsigned int i2caddr) {
    i2c_fd = open("/dev/i2c-1", O_RDWR);
    if (i2c_fd < 0) {
        fprintf(stderr, "Device I2C-1 failed to initialize\n");
        return;
    }
    if (ioctl(i2c_fd, I2C_SLAVE_FORCE, i2caddr) < 0) {
        return;
    }
    OLED_Init();
}

/*
 *        LCD displays CPU temperature and other information
 */
void LCD_DisplayTemperature(char IPSource[20]) {
    char buffer[80]     = {0};
    unsigned char temp  = (uint8_t)ObtainTemperature();                                                                                // Gets the temperature of the CPU
    FILE *fp            = popen("top -bn1 | grep load | awk '{printf \"%.2f\", $(NF-2)}'", "r"); // Gets the load on the CPU
    if (fp) {
        fgets(buffer, sizeof(buffer), fp);
        pclose(fp);
    } // Read the CPU load
    buffer[3] = '\0';

    OLED_DisplayTemperature(IPSource, temp, buffer, TEMPERATURE_TYPE);
}

double ObtainTemperature(void) {
    double temp     = 0.0;
    char buff[150]  = {0};
    FILE *fd        = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if (fd) {
        fgets(buff, sizeof(buff), fd);
        sscanf(buff, "%lf", &temp);
        fclose(fd);
    }
    return TEMPERATURE_TYPE == FAHRENHEIT ? temp / 1000 * 1.8 + 32 : temp / 1000;
}

/*
 *    LCD displays CPU memory and other information
 */
void LCD_DisplayCpuMemory(void) {
    struct sysinfo s_info   = {0};
    double Totalram         = 0.0;
    double freeram          = 0.0;
    unsigned int value      = 0;
    char Total[10]          = {0};
    char free[10]           = {0};
    char buffer[100]        = {0};
    char memoryInfo[100]    = {0};
    if (sysinfo(&s_info) == 0) // Get memory information
    {
        FILE *fp = fopen("/proc/meminfo", "r");
        if (fp == NULL) {
            return;
        }
        while (fgets(buffer, sizeof(buffer), fp)) {
            if (sscanf(buffer, "%s%u", memoryInfo, &value) != 2) {
                continue;
            }
            if (strcmp(memoryInfo, "MemTotal:") == 0) {
                Totalram = value / 1024.0 / 1024.0;
            } else if (strcmp(memoryInfo, "MemFree:") == 0) {
                freeram = value / 1024.0 / 1024.0;
            }
        }
        fclose(fp);
        Total[0] = (unsigned char)Totalram + '0';
        Total[1] = '.';
        Total[2] = ((unsigned char)(Totalram * 10)) % 10 + '0';

        free[0] = (unsigned char)freeram + '0';
        free[1] = '.';
        free[2] = ((unsigned char)(freeram * 10)) % 10 + '0';

        OLED_DisplayCpuMemory(free, Total);
    }
}

/*
 *    LCD displays SD card memory information
 */
void LCD_DisplaySdMemory(void) {
    char usedSize_GB[10] = {0};
    char totalsize_GB[10] = {0};
    unsigned int MemSize = 0;
    unsigned long long size = 0;
    struct statfs diskInfo;
    statfs("/", &diskInfo);
    unsigned long long blocksize = diskInfo.f_bsize;                            // The number of bytes per block
    unsigned long long totalsize = blocksize * diskInfo.f_blocks; // Total number of bytes
    MemSize = (unsigned int)(totalsize >> 30);
    snprintf(totalsize_GB, 7, "%d", MemSize);
    unsigned long long freesize = blocksize * diskInfo.f_bfree; // Now let's figure out how much space we have left
    size = freesize >> 30;
    size = MemSize - size;
    snprintf(usedSize_GB, 7, "%llu", size);

    OLED_DisplaySdMemory(MemSize, totalsize_GB, size, usedSize_GB);
}

/*
 *According to the information
 */
void LCD_Display(unsigned char symbol, char IPSource[20]) {
    switch (symbol) {
    case 0:
        LCD_DisplayTemperature(IPSource);
        break;
    case 1:
        LCD_DisplayCpuMemory();
        break;
    case 2:
        LCD_DisplaySdMemory();
        break;
    default:
        break;
    }
}

char *GetIpAddress(void) {
    int fd                  = 0;
    struct ifreq ifr        = {0};
    int symbol              = 0;
    char* unknown_addr      = "0.0.0.0";
    ifr.ifr_addr.sa_family  = AF_INET;
    snprintf(ifr.ifr_name, IFNAMSIZ - 1, IPADDRESS_TYPE);
    fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd) {
        symbol = ioctl(fd, SIOCGIFADDR, &ifr);
        close(fd);
    }
    if (symbol == 0) {
        return inet_ntoa(((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr);
    } else {
        return unknown_addr;
    }
}
