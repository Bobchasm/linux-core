#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <stdlib.h>
#include <pwd.h>
#include <errno.h>
#include <limits.h>

void cd_help(void) 
{
    printf("Usage: cd [DIRECTORY]\n");
    printf("Change the current directory to DIRECTORY.\n\n");
    printf("Special directories:\n");
    printf("  .              current directory (no change)\n");
    printf("  ..             parent directory\n");
    printf("  ~              home directory\n");
    printf("  /              root directory\n");
    printf("  --help         display this help\n");
}

void cd_printSimHelp()
{
    printf("  cd [options]        Change the current directory to DIRECTORY\n");
    printf("     --help\n");
}


/* 展开特殊目录符号 */
char *expand_directory(const char *dir) 
{
    static char expanded[PATH_MAX];
    
    if (dir == NULL || dir[0] == '\0')
    {
        // 不带参数，直接home
        char *home = getenv("HOME");
        if (home) 
        {
            strncpy(expanded, home, sizeof(expanded) - 1);
            expanded[sizeof(expanded) - 1] = '\0';
            return expanded;
        } 
        else 
        {
            // HOME未设置，使用getpwuid
            struct passwd *pw = getpwuid(getuid());
            if (pw && pw->pw_dir) 
            {
                strncpy(expanded, pw->pw_dir, sizeof(expanded) - 1);
                expanded[sizeof(expanded) - 1] = '\0';
                return expanded;
            }
        }
        return NULL;
    }
    
    // . 和 ..
    if (strcmp(dir, ".") == 0) 
    {
        // 当前目录，不需要改变
        if (getcwd(expanded, sizeof(expanded)) != NULL)
            return expanded;
        return NULL;
    }
    
    // 父目录
    if (strcmp(dir, "..") == 0) 
    {
        strncpy(expanded, "..", sizeof(expanded) - 1);
        return expanded;
    }
    
    // 根目录
    if (strcmp(dir, "/") == 0) 
    {
        strncpy(expanded, "/", sizeof(expanded) - 1);
        return expanded;
    }
    
    // ~ 开头的路径
    if (dir[0] == '~') 
    {
        char *home = getenv("HOME");
        if (!home) 
        {
            struct passwd *pw = getpwuid(getuid());
            if (pw) 
                home = pw->pw_dir;
        }
        
        if (home) 
        {
            if (dir[1] == '\0')   // ~
                strncpy(expanded, home, sizeof(expanded) - 1);  
            else if (dir[1] == '/')   // ~/path
                snprintf(expanded, sizeof(expanded), "%s%s", home, dir + 1);  
            else 
            {
                printf("cd: not supported\n");
                return NULL;
            }
            return expanded;
        }
        return NULL;
    }
    
    // 普通目录，直接返回
    strncpy(expanded, dir, sizeof(expanded) - 1);
    expanded[sizeof(expanded) - 1] = '\0';
    return expanded;
}

void execute_cd(int argc, char *args[10])
{
    int help_flag = 0;
    char *target_dir = NULL;
    
    int i;
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;

        else if (args[i][0] == '-' && strcmp(args[i], "--") != 0) 
        {
            printf("cd: invalid option -- '%s'\n", args[i] + 1);
            printf("Try 'cd --help' for more information.\n");
            return;
        } 
        else 
        {
            if (!target_dir)
                target_dir = args[i];
            else 
            {
                printf("cd: too many arguments\n");
                printf("Usage: cd [DIRECTORY]\n");
                return;
            }
        }
    }
    
    if (help_flag) 
    {
        cd_help();
        return;
    }
    
    // 处理目录
    char *expanded_dir = expand_directory(target_dir);
    
    // 执行切换
    if (expanded_dir) 
    {
        if (chdir(expanded_dir) == -1)
            printf("cd: %s: %s\n", expanded_dir, strerror(errno));
    } 
    else 
    {
        char *home = getenv("HOME");
        if (!home) 
        {
            struct passwd *pw = getpwuid(getuid());
            if (pw) 
                home = pw->pw_dir;
        }
        
        if (home) 
        {
            if (chdir(home) == -1)
                printf("cd: %s: %s\n", home, strerror(errno));
        } 
        else
            printf("cd: HOME not set\n");
    }
}