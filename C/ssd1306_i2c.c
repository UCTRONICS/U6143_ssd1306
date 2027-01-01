#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <linux/i2c-dev.h>
#include <net/if.h>
#include <netinet/in.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <sys/vfs.h>
#include "oled.h"
#include "ssd1306_i2c.h"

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
    char totalLoad[10]  = {0};
    double loadavg[1]   = {0};
    unsigned char temp  = (uint8_t)ObtainTemperature(); 
    long nproc          = sysconf(_SC_NPROCESSORS_CONF);
    if (nproc > 0) {
        getloadavg(loadavg, 1);
        snprintf(
            totalLoad,
            sizeof(totalLoad),
            "%ld",
            (long)((loadavg[0] / (double)nproc) * 100.0));
    }

    OLED_DisplayTemperature(IPSource, temp, totalLoad, TEMPERATURE_TYPE, GetIpAddress);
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
    unsigned long long total_kb = 0;
    uint64_t avail_kb   = 0;
    uint64_t free_kb    = 0;
    unsigned long long val_kb = 0;
    char free_str[16]   = {0};
    char total_str[16]  = {0};

    FILE *fd = fopen("/proc/meminfo", "r");
    if (fd) {
        char key[64];
        char unit[32];
        while (fscanf(fd, "%63s %llu %31s", key, &val_kb, unit) == 3) {
            if (strcmp(key, "MemTotal:") == 0)            total_kb = val_kb;
            else if (strcmp(key, "MemAvailable:") == 0) avail_kb = val_kb;
            else if (strcmp(key, "MemFree:") == 0)      free_kb  = val_kb;
        }
        fclose(fd);
    }
    if (total_kb == 0) return;
    double avail_eff_gb = (double)(avail_kb ? avail_kb : free_kb) / 1048576.0;
    double total_gb     = (double)total_kb / 1048576.0;
    snprintf(free_str,  sizeof(free_str),  "%.1f", avail_eff_gb);
    snprintf(total_str, sizeof(total_str), "%.1f", total_gb);

    OLED_DisplayCpuMemory(free_str, total_str);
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

char* GetIpAddress(void) {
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
