#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <limits.h>

void pwd_help(void) 
{
    printf("Usage: pwd [OPTION]...\n");
    printf("Print the current working directory.\n\n");
    printf("Options:\n");
    printf("  -L     print the value of $PWD if it names the current directory\n");
    printf("  -P     print the physical directory, without any symbolic links\n");
    printf("  --help display this help\n");
}

void pwd_printSimHelp()
{
    printf("  pwd [options]        Print the current working directory\n");
    printf("    -L, -P, --help\n");
}

void sim_pwd(int logical_flag) 
{
    char cwd[PATH_MAX];
    
    if (getcwd(cwd, sizeof(cwd)) != NULL) 
        printf("%s\n", cwd);
    else 
        printf("pwd: error getting current directory\n");
}

void execute_pwd(int argc, char *args[10])
{
    int logical_flag = 1;  // 默认使用逻辑路径
    int physical_flag = 0;
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-L") == 0) 
        {
            logical_flag = 1;
            physical_flag = 0;
        } 
        else if (strcmp(args[i], "-P") == 0) 
        {
            physical_flag = 1;
            logical_flag = 0;
        } 
        else if (strcmp(args[i], "--help") == 0) 
        {
            help_flag = 1;
        } 
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'L': 
                        logical_flag = 1;
                        physical_flag = 0;
                        break;
                    case 'P':
                        physical_flag = 1;
                        logical_flag = 0;
                        break;
                    default:
                        printf("pwd: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'pwd --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
        {
            printf("pwd: too many arguments\n");
            printf("Try 'pwd --help' for more information.\n");
            return;
        }
    }
    
    if (help_flag) 
    {
        pwd_help();
        return;
    }
    
    sim_pwd(logical_flag);
}