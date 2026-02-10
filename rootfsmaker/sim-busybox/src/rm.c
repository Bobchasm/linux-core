#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>

#include <sys/stat.h>
#include <sys/types.h>

void rm_help(void) 
{
    printf("Usage: rm [OPTION]... FILE...\n");
    printf("Remove (unlink) the FILE(s).\n\n");
    printf("Options:\n");
    printf("  -r, -R   remove directories and their contents recursively\n");
    printf("  -f       ignore nonexistent files, never prompt\n");
    printf("  -i       prompt before every removal (not implemented)\n");
    printf("  -v       explain what is being done\n");
    printf("  --help   display this help\n");
}

void rm_printSimHelp()
{
    printf("  rm [options]        Remove (unlink) the FILE(s)\n");
    printf("     -r, -f, -i, -v --help\n");
}


/* 递归删除目录 */
int rm_recursive(const char *path, int force, int verbose) 
{
    struct stat st;
    
    if (lstat(path, &st) == -1) 
    {
        if (!force)
            printf("rm: cannot remove '%s': %s\n", path, strerror(errno));
        return force ? 0 : -1;
    }
    
    if (S_ISDIR(st.st_mode)) 
    {
        DIR *dir = opendir(path);
        if (!dir) {
            if (!force)
                printf("rm: cannot remove '%s': %s\n", path, strerror(errno));
            return force ? 0 : -1;
        }
        
        struct dirent *entry;
        int has_error = 0;
        
        while ((entry = readdir(dir)) != NULL) 
        {
            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                continue;
            
            char subpath[1024];
            snprintf(subpath, sizeof(subpath), "%s/%s", path, entry->d_name);
            
            if (rm_recursive(subpath, force, verbose) == -1)
                has_error = 1;
        }
        
        closedir(dir);
        
        if (has_error)
            return -1;
        
        // 目录已空，删除目录本身
        if (rmdir(path) == -1)
        {
            if (!force)
                printf("rm: cannot remove '%s': %s\n", path, strerror(errno));
            return force ? 0 : -1;
        }
        
        if (verbose)
            printf("removed directory '%s'\n", path);
    } 
    else 
    {
        // 文件直接删除
        if (unlink(path) == -1) 
        {
            if (!force)
                printf("rm: cannot remove '%s': %s\n", path, strerror(errno));
            return force ? 0 : -1;
        }
        
        if (verbose)
            printf("removed '%s'\n", path);
    }
    
    return 0;
}

void execute_rm(int argc, char *args[10])
{
    int r_flag = 0;      // -r 递归删除
    int f_flag = 0;      // -f 强制删除
    int v_flag = 0;      // -v 显示详细信息
    int help_flag = 0;
    int i;
    
    for (i = 1; i < argc; i++) 
    {
        if (strcmp(args[i], "-r") == 0 || strcmp(args[i], "-R") == 0) 
            r_flag = 1;
        else if (strcmp(args[i], "-f") == 0) 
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
                    case 'r': 
                    case 'R': r_flag = 1; break;
                    case 'f': f_flag = 1; break;
                    case 'v': v_flag = 1; break;
                    default:
                        printf("rm: invalid option -- '%c'\n", args[i][j]);
                        printf("Try 'rm --help' for more information.\n");
                        return;
                }
            }
        } 
        else 
            break;
    }
    
    if (help_flag) 
    {
        rm_help();
        return;
    }
    
    if (i == argc) 
    {
        printf("rm: missing operand\n");
        printf("Try 'rm --help' for more information.\n");
        return;
    }
    
    int success = 1;
    for (; i < argc; i++) 
    {
        if (r_flag) 
        {
            if (rm_recursive(args[i], f_flag, v_flag) == -1) 
                success = 0;
        } 
        else 
        {
            struct stat st;
            if (lstat(args[i], &st) == -1) 
            {
                if (!f_flag) 
                {
                    printf("rm: cannot remove '%s': %s\n", args[i], strerror(errno));
                    success = 0;
                }
                continue;
            }
            
            if (S_ISDIR(st.st_mode)) 
            {
                printf("rm: cannot remove '%s': Is a directory\n", args[i]);
                success = 0;
                continue;
            }
            
            if (unlink(args[i]) == -1) 
            {
                if (!f_flag) 
                {
                    printf("rm: cannot remove '%s': %s\n", args[i], strerror(errno));
                    success = 0;
                }
            } 
            else if (v_flag) 
            {
                printf("removed '%s'\n", args[i]);
            }
        }
    }
}