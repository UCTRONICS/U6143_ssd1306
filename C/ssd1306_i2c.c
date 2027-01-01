#include <stdio.h>
#include <sys/sysinfo.h>
#include <sys/vfs.h>
#include "ssd1306_i2c.h"
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <net/if.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/ioctl.h>
#include <linux/i2c-dev.h>
#include <fcntl.h>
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
    return TEMPERATURE_TYPE == CELSIUS
        ? temp / 1000.0
        : temp / 1000.0 * 1.8 + 32.0;
}

/*
 *    LCD displays CPU memory and other information
 */
void LCD_DisplayCpuMemory(void) {
    struct sysinfo s_info   = {0};
    char total[10]          = {0};
    char free[10]           = {0};
    if (sysinfo(&s_info) == 0) { // Get memory information
        double unit     = (s_info.mem_unit > 0) ? (double)s_info.mem_unit : 1.0;
        double totalRam = ((double)s_info.totalram * unit) / (1024.0 * 1024.0 * 1024.0);
        double freeRam  = ((double)s_info.freeram  * unit) / (1024.0 * 1024.0 * 1024.0);
        snprintf(total, sizeof(total), "%.1f", totalRam);
        snprintf(free, sizeof(free), "%.1f", freeRam);
        OLED_DisplayCpuMemory(free, total);
    }
}

/*
 *    LCD displays SD card memory information
 */

void LCD_DisplaySdMemory(void) {
    char usedSize_GB[10] = {0};
    char totalsize_GB[10] = {0};
    struct statfs diskInfo = {0};
    if (statfs("/host", &diskInfo) != 0) {
        return;
    }
    uint64_t blocksize    = diskInfo.f_bsize;
    uint64_t memSize      = ((blocksize * diskInfo.f_blocks) >> 30);
    uint64_t free_gb      = (blocksize * diskInfo.f_bfree) >> 30;
    uint64_t used_gb      = (free_gb < memSize) ? (memSize - free_gb) : 0;
    snprintf(totalsize_GB, sizeof(totalsize_GB), "%llu", memSize % 1000000000ULL);
    snprintf(usedSize_GB, sizeof(usedSize_GB), "%llu", used_gb % 1000000000ULL);

    OLED_DisplaySdMemory((unsigned int)memSize, totalsize_GB, used_gb, usedSize_GB);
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
    char* unknown_addr      = "0.0.0.0";
    int symbol              = 0;
    struct ifreq ifr        = {0};
    ifr.ifr_addr.sa_family  = AF_INET;
    snprintf(ifr.ifr_name, IF_NAMESIZE - 1, IPADDRESS_TYPE);
    int fd = socket(AF_INET, SOCK_DGRAM, 0);
    if (fd >= 0) {
        symbol = ioctl(fd, SIOCGIFADDR, &ifr);
        close(fd);
    }
    if (symbol == 0) {
        return inet_ntoa(((struct sockaddr_in *)&ifr.ifr_addr)->sin_addr);
    } else {
        return unknown_addr;
    }
}
