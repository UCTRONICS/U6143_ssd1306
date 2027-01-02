#include <fcntl.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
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
 *  LCD displays CPU temperature and other information
 */
void LCD_DisplayTemperature() {
    char proc_status[80]    = {0};
    double loadavg[1]       = {0};
    long nproc              = sysconf(_SC_NPROCESSORS_CONF);
    if (nproc > 0 && getloadavg(loadavg, 1) == 1) {
        snprintf(
            proc_status,
            sizeof(proc_status),
            "CPU: %.1f'C %.1f%%",
            ObtainTemperature(),
            ((loadavg[0] / (double)nproc) * 100.0)
        );
    }
    OLED_DisplayFullScreen(GetIpAddress(), proc_status, cpu);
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
    double temp_final = TEMPERATURE_TYPE == CELSIUS
        ? temp / 1000.0
        : temp / 1000.0 * 1.8 + 32.0;

    return (temp == 0.0) ? temp : temp_final;
}

/*
 *    LCD displays CPU memory and other information
 */
void LCD_DisplayCpuMemory(void) {
    unsigned long long total_kb = 0;
    unsigned long long val_kb   = 0;
    uint64_t avail_kb   = 0;
    uint64_t free_kb    = 0;
    char mem_str[80]    = {0};
    FILE *fd            = fopen("/proc/meminfo", "r");
    if (fd) {
        char key[64];
        char unit[32];
        while (fscanf(fd, "%63s %llu %31s", key, &val_kb, unit) == 3) {
            if (strcmp(key, "MemTotal:") == 0)          total_kb = val_kb;
            else if (strcmp(key, "MemAvailable:") == 0) avail_kb = val_kb;
            else if (strcmp(key, "MemFree:") == 0)      free_kb  = val_kb;
        }
        fclose(fd);
    }
    if (total_kb == 0) return;
    double avail_eff_gb = (double)(avail_kb ? avail_kb : free_kb) / 1048576.0;
    double total_gb     = (double)total_kb / 1048576.0;
    snprintf(mem_str,
        sizeof(mem_str), 
        "RAM: %.2f/%.2f GB",
        (total_gb - avail_eff_gb),
        total_gb);

    OLED_DisplayLowerScreen(mem_str, mem);
}

/*
 *    LCD displays SD card memory information
 */

void LCD_DisplaySdMemory(void) {
    char disk_statusGB[80] = {0};
    struct statfs diskInfo = {0};
    if (statfs("/", &diskInfo) != 0) {
        return;
    }
    uint64_t blocksize    = diskInfo.f_bsize;
    uint64_t memSize      = ((blocksize * diskInfo.f_blocks) >> 30);
    uint64_t free_gb      = (blocksize * diskInfo.f_bfree) >> 30;
    uint64_t used_gb      = (free_gb < memSize) ? (memSize - free_gb) : 0;
    snprintf(
        disk_statusGB,
        sizeof(disk_statusGB),
        "Disk: %llu / %llu GB",
        used_gb % 1000000000ULL,
        memSize % 1000000000ULL);

    OLED_DisplayLowerScreen(disk_statusGB, disk);
}

void LCD_DisplayUptime(void) {
    char uptime_str[30] = {0};
    struct timespec ts;
    if (clock_gettime(CLOCK_BOOTTIME, &ts) != 0) {
        return;
    }
    long seconds = ts.tv_sec;
    long days = seconds / 86400;
    long hours = (seconds % 86400) / 3600;
    long mins = (seconds % 3600) / 60;
    snprintf(
        uptime_str,
        sizeof(uptime_str),
        "UP: %ldd %ldh %ldm",
        (days > 0) ? days : 0,
        hours,
        mins);

    OLED_DisplayLowerScreen(uptime_str, uptime);
}

/*
 *According to the information
 */
void LCD_Display(oled_display_t symbol) {
    switch (symbol) {
    case cpu:
        LCD_DisplayTemperature();
        break;
    case mem:
        LCD_DisplayCpuMemory();
        break;
    case disk:
        LCD_DisplaySdMemory();
        break;
    case uptime:
        LCD_DisplayUptime();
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
