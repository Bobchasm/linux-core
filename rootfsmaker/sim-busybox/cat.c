#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>

void cat_help(void) 
{
    printf("Usage: cat [OPTION]... [FILE]...\n");
    printf("Concatenate files to standard output.\n\n");
    printf("Options:\n");
    printf("  -n         number all output lines\n");
    printf("  -b         number nonempty output lines\n");
    printf("  -s         squeeze multiple adjacent blank lines\n");
    printf("  --help     display this help\n");
}

void cat_printSimHelp()
{
    printf("  cat [options]        Concatenate files to standard output\n");
    printf("     -n, -b, -s, --help\n");
}

void cat_file(const char *filename, int n_flag, int b_flag, int s_flag) 
{
    FILE *file = fopen(filename, "r");
    if (!file) 
    {
        printf("cat: %s: %s\n", filename, strerror(errno));
        return;
    }
    
    char buffer[1024];
    int line_num = 1;
    int blank_count = 0;
    
    while (fgets(buffer, sizeof(buffer), file)) 
    {
        int is_blank = (buffer[0] == '\n' || buffer[0] == '\0');
        
        if (s_flag && is_blank) 
        {
            blank_count++;
            if (blank_count > 1) 
                continue; // 跳过多余的空行
        } 
        else 
            blank_count = 0;
        
        if ((b_flag && !is_blank) || (n_flag && !b_flag)) 
            printf("%6d  ", line_num++);

        else if (n_flag && b_flag) 
        {
            // 同时指定 -n 和 -b 时，以 -b 为准
            if (!is_blank) 
                printf("%6d  ", line_num++);
        }
        
        fputs(buffer, stdout);
    }
    
    fclose(file);
}

void execute_cat(int argc, char *args[10])
{
    int n_flag = 0;      // -n 显示行号
    int b_flag = 0;      // -b 对非空行编号
    int s_flag = 0;      // -s 压缩空行
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-n") == 0) 
            n_flag = 1;
        else if (strcmp(args[i], "-b") == 0) 
            b_flag = 1;
        else if (strcmp(args[i], "-s") == 0) 
            s_flag = 1;
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'n': n_flag = 1; break;
                    case 'b': b_flag = 1; break;
                    case 's': s_flag = 1; break;
                    default:
                        printf("cat: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'cat --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        cat_help();
        return;
    }
    
    if (i == argc) 
    {
        // 没有文件参数，从标准输入读取
        char buffer[1024];
        int line_num = 1;
        
        while (fgets(buffer, sizeof(buffer), stdin)) 
        {
            if ((b_flag && buffer[0] != '\n') || (n_flag && !b_flag)) 
                printf("%6d  ", line_num++);
            fputs(buffer, stdout);
        }
    } 
    else 
    {
        for (; i < argc; i++) 
            cat_file(args[i], n_flag, b_flag, s_flag);
    }
}