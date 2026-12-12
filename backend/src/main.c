#include <stdio.h> // File operations, formatted I/O, and error reporting.
#include <string.h> // String comparison for identifying process status fields.
#include <dirent.h> // Direcrtory traversal and procecss discovery in /proc.
#include <ctype.h> // Character classification for identifying numeric PIDs.
#include <stdlib.h> // Dynamic memory allocation, sorting, and deallocation.
#include <stddef.h> // Standard definitions for size_t and NULL.

// Start of the source c code for system_monitor application

// Stores information collected from an individual Linux Process
struct Process {
    int pid;             // Unique identifier for the process.
    int memory_kb;       // Resident memory usage of the process in kilobytes. (VmRSS)
    char name[16];       // Kernel process name. including null terminator.
    unsigned long utime; // User mode CPU time consumed by the process in clock ticks.
    unsigned long stime; // Kernel mode CPU time consumed by the process in clock ticks.
};

// Check to see if the file in path process is a number so we know it is an application
int is_numeric(const char *name) {
    if (*name == '\0') {
        return 0;
    }

    while (*name != '\0') {
        if(!isdigit((unsigned char)*name)) {
            return 0;
        }

        name++;
    }

    return 1;
}

// Comparison function for qsort that orders processes
// by resident memory usage from highest to lowest.
int compare_memory(const void *a, const void *b) {
    const struct Process *process_a = (const struct Process *)a;
    const struct Process *process_b = (const struct Process *)b;

    if (process_a->memory_kb > process_b->memory_kb) {
        return -1;
    } else if (process_a->memory_kb < process_b->memory_kb) {
        return 1;
    } else {
        return 0;
    }
}

// Function that gives us the cpu times
int read_cpu_times(struct Process *process) {
    char path[32]; // Enough space for /proc/<pid>/stat and null terminator.

    int result = snprintf(path, sizeof(path), "/proc/%d/stat", process->pid);

    if (result < 0 || (size_t)result >= sizeof(path)) {
        fprintf(stderr, "Failed to construct path for process %s\n", process->name);
        return 0;
    }

    FILE *process_info;
    process_info = fopen(path, "r");

    if (process_info == NULL) {
        return 0;
    }

    char buf[4096];

    if (fgets(buf, sizeof(buf), process_info) == NULL) {
        fclose(process_info);
        return 0;
    }

    fclose(process_info);
}

int main(void) {

    struct Process *processes = NULL; // Dynamic array to store process information.
    size_t process_count = 0;         // Number of stored processes in the dynamic array.
    size_t capacity = 0;              // Maximum entries before reallocation.

    char line[256];                   // Buffer for reading process information.

    DIR *proc_dir = opendir("/proc");

    if (proc_dir == NULL) {
        perror("opendir");
        return 1;
    }

    struct dirent *entry;

    char path[13 + sizeof(entry->d_name)]; // Extra 13 bytes for "/proc/" and "/status"

    while ((entry = readdir(proc_dir)) != NULL) {
        if (is_numeric(entry->d_name)) {
            // Constructs the path to the process status file,
            // limiting the output to the size of the path buffer to prevent overflow.
            int path_len =snprintf(path, sizeof(path), "/proc/%s/status", entry->d_name);

            if (path_len < 0 || (size_t)path_len >= sizeof(path)) {
                fprintf(stderr, "Path length exceeds buffer size for process %s\n", entry->d_name);
                continue; // Skip to the next process if the path is too long or if snprintf fails.
            }

            // Traverses /proc and identify numeric process directories.
            //Construct the patht to each process's indidividual status file.
            FILE *process_info;
            process_info = fopen(path, "r");

            if (process_info == NULL) {
                perror("fopen");

                continue; // Skip to the next process if the status file cannot be opened.
            }

            // Initialize a new process record and reset validation
            // flags to prevent data from carrying over between processes.
            struct Process current_process = {0};

            int found_memory = 0;
            int found_pid = 0;
            int found_name = 0;

            // Read the status file line by line and extract required
            // process attributes. Set each flag only after successfully
            // parsing and storing its corresponding value.
            while (fgets(line, sizeof(line), process_info) != NULL) {
                if (strncmp(line, "Pid:", 4) == 0) {
                    if (sscanf(line, "Pid: %d", &current_process.pid) == 1) {
                        found_pid = 1;
                    }
                } else if (strncmp(line, "VmRSS:", 6) == 0) {
                    if (sscanf(line, "VmRSS: %d kB", &current_process.memory_kb) == 1) {
                        found_memory = 1;
                    }
                } else if (strncmp(line, "Name:", 5) == 0) {
                    if (sscanf(line, "Name: %15[^\n]", current_process.name) == 1) {
                        found_name = 1;
                    }
                }
            }

            // Only store processes with all required attributes.
            // Copy the completed process record into the next available
            // array slot and increment the number of stored processes.
            if (found_memory && found_pid && found_name) {
                if (capacity == process_count) {
                    if (capacity == 0) {
                        capacity = 16;
                    } else {
                        capacity *= 2; 
                    }

                    // Expand the process array when capacity is reached.
                    // Use a temporary pointer to preserve the original
                    // allocation if realoc fails preventing memory leaks.
                    struct Process *temp = realloc(processes, capacity * sizeof(struct Process));

                    if (temp == NULL) {
                        free(processes);
                        fclose(process_info);
                        closedir(proc_dir);
                        perror("realloc");

                        return 1;
                    } else {
                        processes = temp;
                    } 
                }

                processes[process_count] = current_process;
                process_count++;
            }
            // Close the current process's status file.
            fclose(process_info);
        }
    }
    // Close the directory stream after process discovery.
    closedir(proc_dir);

    qsort(processes, process_count, sizeof(struct Process), compare_memory);

    for (size_t i = 0; i < process_count; i++) {
        printf("Name: %s | PID: %d | Memory: %d kB\n",
           processes[i].name,
           processes[i].pid,
           processes[i].memory_kb);
    }

    // top 20 memory

    printf("TOP 20 PROCESSES\n");

    size_t limit = process_count < 20 ? process_count : 20;

    for (size_t i = 0; i < limit; i++) {
        printf("Name: %s | PID: %d | Memory: %d kB\n",
           processes[i].name,
           processes[i].pid,
           processes[i].memory_kb);
    }

    // Release the dynamically allocated process array
    // after sorting and displaying the results.
    free(processes);
    return 0;
}