#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <fcntl.h>
#include <unistd.h>
#include <utime.h>
#include <errno.h>
#include <time.h>

#include <sys/stat.h>
#include <sys/types.h>

void touch_help(void) 
{
    printf("Usage: touch [OPTION]... FILE...\n");
    printf("Update the access and modification times of each FILE to current time.\n\n");
    printf("Options:\n");
    printf("  -a         change only the access time\n");
    printf("  -m         change only the modification time\n");
    printf("  -c         do not create any files\n");
    printf("  -t STAMP   use [[CC]YY]MMDDhhmm[.ss] instead of current time\n");
    printf("  --help     display this help\n");
}

void touch_printSimHelp()
{
    printf("  touch [options]        Update the access and modification times of each FILE to current time\n");
    printf("     -a, -m, -c, -t, --help\n");
}

// 解析时间戳字符串
int parse_timestamp(const char *stamp, struct tm *tm_info) 
{
    memset(tm_info, 0, sizeof(struct tm));
    
    int len = strlen(stamp);
    
    if (len < 8) 
        return -1;
    
    int offset = 0;
    
    // 解析年份
    if (len >= 12) 
    {
        char year[5];
        strncpy(year, stamp + offset, 4);
        year[4] = '\0';
        tm_info->tm_year = atoi(year) - 1900;
        offset += 4;
    } 
    else if (len >= 10) 
    {
        char year[3];
        strncpy(year, stamp + offset, 2);
        year[2] = '\0';
        int year_val = atoi(year);
        tm_info->tm_year = (year_val < 69) ? (year_val + 100) : year_val;
        offset += 2;
    }
    
    // 解析月份 (MM)
    char month[3];
    strncpy(month, stamp + offset, 2);
    month[2] = '\0';
    tm_info->tm_mon = atoi(month) - 1;
    offset += 2;
    
    // 解析日期 (DD)
    char day[3];
    strncpy(day, stamp + offset, 2);
    day[2] = '\0';
    tm_info->tm_mday = atoi(day);
    offset += 2;
    
    // 解析小时 (hh)
    char hour[3];
    strncpy(hour, stamp + offset, 2);
    hour[2] = '\0';
    tm_info->tm_hour = atoi(hour);
    offset += 2;
    
    // 解析分钟 (mm)
    char minute[3];
    strncpy(minute, stamp + offset, 2);
    minute[2] = '\0';
    tm_info->tm_min = atoi(minute);
    offset += 2;
    
    // 解析秒数
    if (offset < len && stamp[offset] == '.') 
    {
        offset++;
        if (len - offset >= 2) 
        {
            char second[3];
            strncpy(second, stamp + offset, 2);
            second[2] = '\0';
            tm_info->tm_sec = atoi(second);
        }
    }
    
    return 0;
}

void execute_touch(int argc, char *args[10])
{
    int a_flag = 0;      // -a 只改访问时间
    int m_flag = 0;      // -m 只改修改时间
    int c_flag = 0;      // -c 不创建新文件
    int t_flag = 0;      // -t 使用指定时间
    struct tm tm_info;
    time_t custom_time = 0;
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-a") == 0) 
            a_flag = 1;
        else if (strcmp(args[i], "-m") == 0) 
            m_flag = 1;
        else if (strcmp(args[i], "-c") == 0) 
            c_flag = 1;
        else if (strcmp(args[i], "-t") == 0) 
        {
            t_flag = 1;
            if (i + 1 < argc) 
            {
                if (parse_timestamp(args[++i], &tm_info) == -1) 
                {
                    printf("touch: invalid date format '%s'\n", args[i]);
                    return;
                }
                custom_time = mktime(&tm_info);
            } 
            else 
            {
                printf("touch: option requires an argument -- 't'\n");
                return;
            }
        } 
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'a': a_flag = 1; break;
                    case 'm': m_flag = 1; break;
                    case 'c': c_flag = 1; break;
                    default:
                        printf("touch: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'touch --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        touch_help();
        return;
    }
    
    if (i == argc) 
    {
        printf("touch: missing file operand\n");
        printf("Try 'touch --help' for more information.\n");
        return;
    }
    
    // 没有指定 -a 或 -m，默认都修改
    if (!a_flag && !m_flag) 
    {
        a_flag = m_flag = 1;
    }
    
    time_t now = custom_time ? custom_time : time(NULL);
    
    for (; i < argc; i++) 
    {
        struct stat st;
        int file_exists = (stat(args[i], &st) == 0);
        
        if (!file_exists) 
        {
            if (c_flag) 
                continue;
            else 
            {
                int fd = open(args[i], O_CREAT | O_WRONLY, 0644);
                if (fd == -1) 
                {
                    printf("touch: cannot touch '%s': %s\n", args[i], strerror(errno));
                    continue;
                }
                close(fd);
            }
        } 
        else 
        {
            // 文件存在，更新时间戳
            struct utimbuf times;
            
            if (a_flag && m_flag) 
            {
                times.actime = now;
                times.modtime = now;
            } 
            else if (a_flag) 
            {
                times.actime = now;
                times.modtime = st.st_mtime;
            } 
            else if (m_flag) 
            {
                times.actime = st.st_atime;
                times.modtime = now;
            }
            
            if (utime(args[i], &times) == -1) 
                printf("touch: cannot touch '%s': %s\n", args[i], strerror(errno));
        }
    }
}