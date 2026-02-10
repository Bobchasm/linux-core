#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>
#include <errno.h>

#define MAX_LINE 1024


void grep_help(void) 
{
    printf("Usage: grep [OPTION]... PATTERN [FILE]...\n");
    printf("Search for PATTERN in each FILE.\n\n");
    printf("Options:\n");
    printf("  -i         ignore case distinctions\n");
    printf("  -v         select non-matching lines\n");
    printf("  -n         print line number with output lines\n");
    printf("  -c         print only a count of matching lines\n");
    printf("  --help     display this help\n");
}

void grep_printSimHelp()
{
    printf("  grep [options]        Search for PATTERN in each FILE\n");
    printf("     -i, -v, -n, -c, --help\n");
}

/* KMP next 数组 */
void count_kmp_next(const char *pattern, int pattern_len, int *next)
{
    int len = 0;  // 最长公共前后缀长度
    int i = 1;
    
    next[0] = 0;  // 第1个字符总设为0
    
    while (i < pattern_len) 
    {
        if (pattern[i] == pattern[len]) 
        {
            len++;
            next[i] = len;
            i++;
        } 
        else 
        {
            if (len != 0)
                len = next[len - 1];
            else 
            {
                next[i] = 0;
                i++;
            }
        }
    }
}

/* KMP 搜索 */
int kmp_search(const char *text, const char *pattern, int ignore_case)
{
    int n = strlen(text);
    int m = strlen(pattern);
    
    if (m == 0) 
        return 0;
    
    int *next = (int *)malloc(m * sizeof(int));
    if (!next) 
        return 0;
    
    count_kmp_next(pattern, m, next);
    
    int i = 0;  // text
    int j = 0;  // pattern
    
    while (i < n) 
    {
        char text_char = text[i];
        char pattern_char = pattern[j];
        
        if (ignore_case) 
        {
            text_char = tolower(text_char);
            pattern_char = tolower(pattern_char);
        }
        
        if (text_char == pattern_char) 
        {
            i++;
            j++;
        }
        
        if (j == m) 
        {
            free(next);
            return 1;  // 匹配位置 i - j
        } 
        else if (i < n && text_char != pattern_char) 
        {
            if (j != 0)
                j = next[j - 1];
            else
                i++;
        }
    }
    
    free(next);
    return 0;
}


int grep_file(const char *pattern, const char *filename, int ignore_case, int invert, int show_line_num, int count_only, int *match_count) 
{
    FILE *file = NULL;
    int use_stdin = 0;
    
    if (filename == NULL || strcmp(filename, "-") == 0) 
    {
        file = stdin;
        use_stdin = 1;
    } 
    else 
    {
        file = fopen(filename, "r");
        if (!file) 
        {
            printf("grep: %s: %s\n", filename, strerror(errno));
            return -1;
        }
    }
    
    char line[MAX_LINE];
    int line_num = 0;
    int local_count = 0;
    
    while (fgets(line, sizeof(line), file)) 
    {
        line_num++;
        
        size_t len = strlen(line);
        if (len > 0 && line[len-1] == '\n')
            line[len-1] = '\0';
        
        int match = kmp_search(line, pattern, ignore_case);
        
        if ((match && !invert) || (!match && invert)) 
        {
            local_count++;
            
            if (!count_only) 
            {
                if (show_line_num)
                    printf("%d:", line_num);
                if (!use_stdin)
                    printf("%s:", filename);
                printf("%s\n", line);
            }
        }
    }
    
    if (!use_stdin)
        fclose(file);
    
    *match_count = local_count;
    return 0;
}

void execute_grep(int argc, char *args[10])
{
    int i_flag = 0;      // -i 忽略大小写
    int v_flag = 0;      // -v 反向匹配
    int n_flag = 0;      // -n 显示行号
    int c_flag = 0;      // -c 只显示计数
    int help_flag = 0;
    int i;
    
    // 参数解析
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-i") == 0) 
            i_flag = 1;
        else if (strcmp(args[i], "-v") == 0) 
            v_flag = 1;
        else if (strcmp(args[i], "-n") == 0) 
            n_flag = 1;
        else if (strcmp(args[i], "-c") == 0) 
            c_flag = 1;
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'i': i_flag = 1; break;
                    case 'v': v_flag = 1; break;
                    case 'n': n_flag = 1; break;
                    case 'c': c_flag = 1; break;
                    default:
                        printf("grep: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'grep --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        grep_help();
        return;
    }
    
    if (i == argc) 
    {
        printf("grep: missing pattern\n");
        printf("Try 'grep --help' for more information.\n");
        return;
    }
    
    char *pattern = args[i++];
    
    if (i == argc) 
    {
        int count;
        grep_file(pattern, NULL, i_flag, v_flag, n_flag, c_flag, &count);
        if (c_flag)
            printf("%d\n", count);
    } 
    else 
    {
        int total_count = 0;
        int file_count = argc - i;
        
        for (; i < argc; i++) 
        {
            int count;
            if (grep_file(pattern, args[i], i_flag, v_flag, n_flag, c_flag, &count) == 0) 
            {
                total_count += count;
                if (c_flag && file_count > 1)
                    printf("%s:%d\n", args[i], count);
            }
        }
        
        if (c_flag && file_count > 1)
            printf("total:%d\n", total_count);
        else if (c_flag)
            printf("%d\n", total_count);
    }
}