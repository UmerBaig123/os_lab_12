#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <dirent.h>

#define MAX_CMD_LENGTH 256
#define MAX_ARGS 10

/*
 * Simple Shell Implementation - Demonstrates ls and cp commands
 * 
 * Features:
 * - Custom ls implementation (list directory contents)
 * - Custom cp implementation (copy files)
 * - Command parsing and execution
 * - Error handling
 */

// Custom ls implementation
void custom_ls(char *path) {
    DIR *dir;
    struct dirent *entry;
    struct stat file_stat;
    char full_path[512];
    
    if (path == NULL || strlen(path) == 0) {
        path = ".";
    }
    
    dir = opendir(path);
    if (dir == NULL) {
        perror("ls");
        return;
    }
    
    printf("\nDirectory listing for: %s\n", path);
    printf("────────────────────────────────────────\n");
    
    while ((entry = readdir(dir)) != NULL) {
        // Skip . and ..
        if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0) {
            continue;
        }
        
        snprintf(full_path, sizeof(full_path), "%s/%s", path, entry->d_name);
        
        if (stat(full_path, &file_stat) == 0) {
            // Print file type indicator
            if (S_ISDIR(file_stat.st_mode)) {
                printf("[DIR]  ");
            } else if (S_ISREG(file_stat.st_mode)) {
                printf("[FILE] ");
            } else {
                printf("[?]    ");
            }
            
            // Print filename and size
            printf("%-30s %10ld bytes\n", entry->d_name, file_stat.st_size);
        }
    }
    
    printf("────────────────────────────────────────\n\n");
    closedir(dir);
}

// Custom cp implementation
void custom_cp(char *source, char *dest) {
    int src_fd, dst_fd;
    unsigned char buffer[4096];
    ssize_t bytes_read, bytes_written;
    struct stat src_stat;
    
    // Check if source exists
    if (stat(source, &src_stat) != 0) {
        perror("cp: source file");
        return;
    }
    
    // Check if source is a regular file
    if (!S_ISREG(src_stat.st_mode)) {
        fprintf(stderr, "cp: '%s' is not a regular file\n", source);
        return;
    }
    
    // Check if destination exists and is a directory
    if (stat(dest, &src_stat) == 0 && S_ISDIR(src_stat.st_mode)) {
        // Append source filename to destination directory
        char new_dest[512];
        char *filename = strrchr(source, '/');
        filename = filename ? filename + 1 : source;
        snprintf(new_dest, sizeof(new_dest), "%s/%s", dest, filename);
        strcpy(dest, new_dest);
    }
    
    // Open source file
    src_fd = open(source, O_RDONLY);
    if (src_fd < 0) {
        perror("cp: cannot open source");
        return;
    }
    
    // Open/create destination file
    dst_fd = open(dest, O_WRONLY | O_CREAT | O_TRUNC, src_stat.st_mode);
    if (dst_fd < 0) {
        perror("cp: cannot create destination");
        close(src_fd);
        return;
    }
    
    // Copy data
    printf("Copying '%s' to '%s'...\n", source, dest);
    long total_bytes = 0;
    
    while ((bytes_read = read(src_fd, buffer, sizeof(buffer))) > 0) {
        bytes_written = write(dst_fd, buffer, bytes_read);
        if (bytes_written != bytes_read) {
            fprintf(stderr, "cp: write error\n");
            break;
        }
        total_bytes += bytes_read;
    }
    
    printf("Successfully copied %ld bytes\n\n", total_bytes);
    
    close(src_fd);
    close(dst_fd);
}

// Parse command line
void parse_command(char *input, char **args, int *argc) {
    *argc = 0;
    char *token = strtok(input, " ");
    
    while (token != NULL && *argc < MAX_ARGS) {
        args[*argc] = token;
        (*argc)++;
        token = strtok(NULL, " ");
    }
    
    args[*argc] = NULL;
}

// Main shell loop
void shell_loop() {
    char input[MAX_CMD_LENGTH];
    char *args[MAX_ARGS];
    int argc;
    
    printf("\n╔════════════════════════════════════════╗\n");
    printf("║     Simple Shell - ls and cp Demo      ║\n");
    printf("║  Commands: ls [path], cp src dest      ║\n");
    printf("║  Type 'exit' to quit                   ║\n");
    printf("╚════════════════════════════════════════╝\n\n");
    
    while (1) {
        printf("shell> ");
        fflush(stdout);
        
        if (fgets(input, sizeof(input), stdin) == NULL) {
            break;
        }
        
        // Remove newline
        input[strcspn(input, "\n")] = 0;
        
        // Skip empty input
        if (strlen(input) == 0) {
            continue;
        }
        
        // Parse command
        parse_command(input, args, &argc);
        
        if (argc == 0) {
            continue;
        }
        
        // Handle commands
        if (strcmp(args[0], "exit") == 0) {
            printf("Exiting shell...\n");
            break;
        }
        else if (strcmp(args[0], "ls") == 0) {
            custom_ls(argc > 1 ? args[1] : ".");
        }
        else if (strcmp(args[0], "cp") == 0) {
            if (argc < 3) {
                fprintf(stderr, "cp: missing operand\n");
                printf("Usage: cp <source> <destination>\n\n");
            } else {
                custom_cp(args[1], args[2]);
            }
        }
        else if (strcmp(args[0], "pwd") == 0) {
            char cwd[256];
            if (getcwd(cwd, sizeof(cwd)) != NULL) {
                printf("Current directory: %s\n\n", cwd);
            }
        }
        else if (strcmp(args[0], "cd") == 0) {
            if (argc < 2) {
                chdir(getenv("HOME"));
            } else if (chdir(args[1]) != 0) {
                perror("cd");
            }
            printf("\n");
        }
        else {
            fprintf(stderr, "Unknown command: %s\n", args[0]);
            printf("Available commands: ls, cp, pwd, cd, exit\n\n");
        }
    }
}

int main(int argc, char *argv[]) {
    if (argc > 1) {
        // Command-line mode
        if (strcmp(argv[1], "ls") == 0) {
            custom_ls(argc > 2 ? argv[2] : ".");
        }
        else if (strcmp(argv[1], "cp") == 0) {
            if (argc < 4) {
                fprintf(stderr, "Usage: %s cp <source> <destination>\n", argv[0]);
                return 1;
            }
            custom_cp(argv[2], argv[3]);
        }
        else {
            fprintf(stderr, "Usage: %s [ls [path] | cp <source> <destination>]\n", argv[0]);
            return 1;
        }
    } else {
        // Interactive mode
        shell_loop();
    }
    
    return 0;
}
