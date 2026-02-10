#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/types.h>

void mv_help(void) 
{
    printf("Usage: mv [OPTION]... SOURCE DEST\n");
    printf("  or:  mv [OPTION]... SOURCE... DIRECTORY\n");
    printf("Rename SOURCE to DEST, or move SOURCE(s) to DIRECTORY.\n\n");
    printf("Options:\n");
    printf("  -f       do not prompt before overwriting\n");
    printf("  -v       explain what is being done\n");
    printf("  --help   display this help\n");
}

void mv_printSimHelp()
{
    printf("  mv [options]        Rename SOURCE to DEST\n");
    printf("     -f, -v, --help\n");
}


void execute_mv(int argc, char *args[10])
{
    int f_flag = 0;      // -f 强制覆盖
    int v_flag = 0;      // -v 显示详细信息
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-f") == 0) 
            f_flag = 1;
        else if (strcmp(args[i], "-v") == 0) 
            v_flag = 1;
        else if (strcmp(args[i], "--help") == 0) 
            help_flag = 1;
        else if (args[i][0] == '-') 
        {
            int j;
            for (j = 1; args[i][j] != '\0'; j++) 
            {
                switch (args[i][j]) 
                {
                    case 'f': f_flag = 1; break;
                    case 'v': v_flag = 1; break;
                    default:
                        printf("mv: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'mv --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        mv_help();
        return;
    }
    
    if (argc - i < 2) 
    {
        printf("mv: missing file operand\n");
        printf("Try 'mv --help' for more information.\n");
        return;
    }
    
    char *sources[10];
    int source_count = 0;
    char *destination = NULL;
    
    for (; i < argc; i++) 
    {
        if (i == argc - 1) 
            destination = args[i];
        else if (source_count < 10) 
            sources[source_count++] = args[i];
        else 
        {
            printf("mv: too many source files\n");
            return;
        }
    }
    
    if (source_count == 0 || !destination) 
    {
        printf("mv: missing file operand\n");
        return;
    }
    
    struct stat dst_st;
    int dst_is_dir = 0;
    
    if (stat(destination, &dst_st) == 0)
        dst_is_dir = S_ISDIR(dst_st.st_mode);
    else if (errno == ENOENT) 
    {
        if (source_count > 1) 
        {
            printf("mv: target '%s' is not a directory\n", destination);
            return;
        }
    }
    
    if (source_count > 1 && !dst_is_dir) 
    {
        printf("mv: target '%s' is not a directory\n", destination);
        return;
    }
    
    int success = 1;
    
    int j;
    for (j = 0; j < source_count; j++) 
    {
        char *src = sources[j];
        char actual_dst[1024];
        
        if (dst_is_dir) 
        {
            const char *basename = strrchr(src, '/');
            if (basename)
                basename++;
            else
                basename = src;
            snprintf(actual_dst, sizeof(actual_dst), "%s/%s", destination, basename);
        } 
        else 
        {
            strncpy(actual_dst, destination, sizeof(actual_dst) - 1);
            actual_dst[sizeof(actual_dst) - 1] = '\0';
        }
        
        if (!f_flag && access(actual_dst, F_OK) == 0) 
        {
            printf("mv: overwrite '%s'? (y/n [n]) ", actual_dst);
            printf("not overwritten\n");
            success = 0;
            continue;
        }
        
        // 尝试重命名
        if (rename(src, actual_dst) == -1) 
        {
            if (errno == EXDEV) 
            {
                printf("mv: cross-device move not fully implemented for '%s'\n", src);
                success = 0;
            } 
            else 
            {
                printf("mv: cannot move '%s' to '%s': %s\n", src, actual_dst, strerror(errno));
                success = 0;
            }
        } 
        else if (v_flag)
            printf("'%s' -> '%s'\n", src, actual_dst);
    }
}