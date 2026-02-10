#include <stdio.h>
#include <string.h>

void clear_help(void) 
{
    printf("Usage: clear\n");
    printf("Clear the terminal screen.\n\n");
    printf("Options:\n");
    printf("  --help     display this help\n");
}

void clear_printSimHelp()
{
    printf("  clear [options]        Clear the terminal screen\n");
    printf("     --help\n");
}

void sim_clear(void) 
{
    // 使用 ANSI 转义序列清屏
    // \033[2J 清除整个屏幕
    // \033[H  移动光标到左上角
    printf("\033[2J\033[H");
    fflush(stdout);
}

void execute_clear(int argc, char *args[10])
{
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else 
        {
            printf("clear: invalid option -- '%s'\n", args[i]);
            printf("Try 'clear --help' for more information.\n");
            return;
        }
    }
    
    if (help_flag) 
    {
        clear_help();
        return;
    }
    
    sim_clear();
}