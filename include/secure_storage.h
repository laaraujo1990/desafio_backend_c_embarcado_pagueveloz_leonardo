#ifndef SECURE_STORAGE_H
#define SECURE_STORAGE_H

#include <stdint.h>
#include <stdbool.h>

#define FLASH_SIZE 4096 // 4 KB simulated flash memory
#define LOG_ENTRY_SIZE 256 // Max size for a log entry

// Structure to represent a log entry
typedef struct {
    uint16_t len; // Length of the encrypted data
    uint8_t data[LOG_ENTRY_SIZE - sizeof(uint16_t)]; // Encrypted log data
} log_entry_t;

// Function prototypes
void secure_storage_init(void);
bool secure_storage_write_log(const char *log_data);
bool secure_storage_read_log(uint16_t index, char *log_data_out, uint16_t max_len);
void secure_storage_list_logs(void);

#endif // SECURE_STORAGE_H

