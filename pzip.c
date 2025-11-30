#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <sys/sysinfo.h>
#include <string.h>

// Structure to pass arguments to threads
typedef struct {
    int id;
    char *start;      // Pointer to start of this thread's chunk
    long size;        // Size of this chunk
    char *output;     // Buffer to store compressed result
    long output_len;  // Length of compressed result
} thread_arg_t;

// The compression function run by each thread
void *compress_chunk(void *arg) {
    thread_arg_t *targs = (thread_arg_t *)arg;
    char *input = targs->start;
    long size = targs->size;
    
    // Estimate max size (worst case: file grows if many single chars)
    // We allocate enough memory to be safe. In production, we'd realloc dynamically.
    long capacity = size * 2 + 1024; 
    targs->output = malloc(capacity);
    
    if (size == 0) {
        targs->output_len = 0;
        return NULL;
    }

    long out_idx = 0;
    long i = 0;
    
    while (i < size) {
        char current_char = input[i];
        int count = 1;
        i++;
        
        // Count run length
        while (i < size && input[i] == current_char) {
            count++;
            i++;
        }
        
        // Write count (4 bytes binary)
        *(int*)(&targs->output[out_idx]) = count;
        out_idx += 4;
        
        // Write character (1 byte)
        targs->output[out_idx] = current_char;
        out_idx += 1;
    }
    
    targs->output_len = out_idx;
    return NULL;
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        printf("wzip: file1 [file2 ...]\n");
        exit(1);
    }

    // In a full implementation, we would loop over multiple files.
    // For this specific project demo, we handle the first file argument.
    char *filepath = argv[1];

    int fd = open(filepath, O_RDONLY);
    if (fd < 0) {
        perror("Error opening file");
        exit(1);
    }

    struct stat sb;
    if (fstat(fd, &sb) == -1) {
        perror("Error getting file stats");
        exit(1);
    }

    long file_size = sb.st_size;
    
    // If empty file, just exit
    if (file_size == 0) {
        close(fd);
        return 0;
    }

    // 1. Memory Map the file
    char *file_data = mmap(NULL, file_size, PROT_READ, MAP_PRIVATE, fd, 0);
    if (file_data == MAP_FAILED) {
        perror("mmap failed");
        exit(1);
    }

    // 2. Determine Thread Count
    int nprocs = get_nprocs();
    // Use at least 1 thread, max out at file size (1 byte per thread edge case)
    if (nprocs > file_size) nprocs = 1; 

    pthread_t threads[nprocs];
    thread_arg_t args[nprocs];
    
    long chunk_size = file_size / nprocs;
    long remaining = file_size % nprocs;
    char *current_ptr = file_data;

    // 3. Create Threads
    for (int i = 0; i < nprocs; i++) {
        args[i].id = i;
        args[i].start = current_ptr;
        
        // Distribute remainder bytes to the first few threads or the last one
        // Here we just add remainder to the last thread for simplicity
        if (i == nprocs - 1) {
            args[i].size = chunk_size + remaining;
        } else {
            args[i].size = chunk_size;
        }

        current_ptr += args[i].size;

        if (pthread_create(&threads[i], NULL, compress_chunk, &args[i]) != 0) {
            perror("Failed to create thread");
            exit(1);
        }
    }

    // 4. Join Threads and Write Output Sequentially
    for (int i = 0; i < nprocs; i++) {
        pthread_join(threads[i], NULL);
        
        // Critical: Write to stdout in order!
        // Using fwrite is much faster than printf for binary data
        fwrite(args[i].output, 1, args[i].output_len, stdout);
        
        free(args[i].output);
    }

    // Cleanup
    munmap(file_data, file_size);
    close(fd);

    return 0;
}
