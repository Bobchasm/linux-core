#include <stdio.h>
#include <string.h>

void echo_help(void) 
{
    printf("Usage: echo [OPTION]... [STRING]...\n");
    printf("Display a line of text.\n\n");
    printf("Options:\n");
    printf("  -n         do not output the trailing newline\n");
    printf("  -e         enable interpretation of backslash escapes\n");
    printf("  -E         disable interpretation of backslash escapes (default)\n");
    printf("  --help     display this help\n\n");
    printf("If -e is in effect, the following sequences are recognized:\n");
    printf("  \\\\      backslash\n");
    printf("  \\n      new line\n");
    printf("  \\t      horizontal tab\n");
}


void echo_printSimHelp()
{
    printf("  echo [options]        List directory contents\n");
    printf("    -n, -e, -E, --help\n");
}


void sim_echo(char *args[], int start_index, int n_flag, int e_flag) 
{
    int i;
    int first = 1;
    
    for (i = start_index; args[i] != NULL; i++) 
    {
        if (!first) 
            putchar(' ');
        first = 0;
        
        if (e_flag) 
        {
            // 处理转义字符
            char *str = args[i];
            while (*str) 
            {
                if (*str == '\\' && *(str + 1)) 
                {
                    str++;
                    switch (*str) 
                    {
                        case 'n':  putchar('\n'); break;
                        case 't':  putchar('\t'); break;
                        case '\\': putchar('\\'); break;
                        default:
                            putchar('\\');
                            putchar(*str);
                            break;
                    }
                } 
                else 
                    putchar(*str);
                str++;
            }
        } 
        else 
            printf("%s", args[i]);
    }
    
    if (!n_flag) 
        putchar('\n');
}

void execute_echo(int argc, char *args[10])
{
    int n_flag = 0;      // -n 不换行
    int e_flag = 0;      // -e 解释转义
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-n") == 0) 
            n_flag = 1;
        else if (strcmp(args[i], "-e") == 0) 
            e_flag = 1;
        else if (strcmp(args[i], "-E") == 0) 
            e_flag = 0;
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
                    case 'e': e_flag = 1; break;
                    case 'E': e_flag = 0; break;
                    default:
                        printf("echo: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'echo --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        echo_help();
        return;
    }
    
    sim_echo(args, i, n_flag, e_flag);
}