#include "secure_storage.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// Simulated flash memory
static uint8_t simulated_flash[FLASH_SIZE];
static uint16_t current_flash_offset = 0;

// Simple XOR key for encryption/decryption
static const char *xor_key = "PagueVelozSecretKey";
static const int xor_key_len = 19; // strlen("PagueVelozSecretKey")

// Function to apply XOR cipher
static void xor_cipher(char *data, uint16_t len) {
    for (uint16_t i = 0; i < len; i++) {
        data[i] ^= xor_key[i % xor_key_len];
    }
}

// Function to mask PAN (e.g., 1234567890123456 -> 123456******3456)
// This is a very basic masking, a real implementation would be more robust.
static void mask_pan(char *log_data) {
    // Look for a sequence of 13-19 digits (typical PAN length)
    // This is a simplified approach. In a real system, PAN would be identified by field ID.
    int len = strlen(log_data);
    for (int i = 0; i < len; i++) {
        if (log_data[i] >= '0' && log_data[i] <= '9') {
            int j = i;
            int digit_count = 0;
            while (j < len && log_data[j] >= '0' && log_data[j] <= '9') {
                digit_count++;
                j++;
            }

            if (digit_count >= 13 && digit_count <= 19) {
                // Found a potential PAN. Mask it.
                // Keep first 6 and last 4 digits, mask the middle.
                if (digit_count > 10) { // Ensure there are enough digits to mask
                    for (int k = i + 6; k < j - 4; k++) {
                        log_data[k] = '*';
                    }
                }
                i = j; // Continue search after this potential PAN
            }
        }
    }
}

void secure_storage_init(void) {
    memset(simulated_flash, 0xFF, FLASH_SIZE); // Simulate erased flash
    current_flash_offset = 0;
    printf("Secure storage initialized. Flash size: %d bytes.\n", FLASH_SIZE);
}

bool secure_storage_write_log(const char *log_data) {
    if (log_data == NULL) return false;

    char masked_log[LOG_ENTRY_SIZE];
    strncpy(masked_log, log_data, LOG_ENTRY_SIZE - 1);
    masked_log[LOG_ENTRY_SIZE - 1] = '\0';

    mask_pan(masked_log);

    uint16_t data_len = strlen(masked_log);
    if (data_len == 0 || data_len >= (LOG_ENTRY_SIZE - sizeof(uint16_t))) {
        fprintf(stderr, "Log data too long or empty.\n");
        return false;
    }

    // Encrypt in place
    xor_cipher(masked_log, data_len);

    // Check if there's enough space in simulated flash
    if (current_flash_offset + sizeof(uint16_t) + data_len > FLASH_SIZE) {
        fprintf(stderr, "Secure storage full. Cannot write log.\n");
        return false;
    }

    // Write length
    memcpy(simulated_flash + current_flash_offset, &data_len, sizeof(uint16_t));
    current_flash_offset += sizeof(uint16_t);

    // Write encrypted data
    memcpy(simulated_flash + current_flash_offset, masked_log, data_len);
    current_flash_offset += data_len;

    printf("Log written to secure storage. Length: %d, Current offset: %d\n", data_len, current_flash_offset);
    return true;
}

bool secure_storage_read_log(uint16_t index, char *log_data_out, uint16_t max_len) {
    if (log_data_out == NULL || max_len == 0) return false;

    uint16_t offset = 0;
    uint16_t current_log_index = 0;

    while (offset < current_flash_offset) {
        uint16_t data_len;
        memcpy(&data_len, simulated_flash + offset, sizeof(uint16_t));
        offset += sizeof(uint16_t);

        if (current_log_index == index) {
            if (data_len >= max_len) {
                fprintf(stderr, "Output buffer too small for log entry %d.\n", index);
                return false;
            }
            memcpy(log_data_out, simulated_flash + offset, data_len);
            log_data_out[data_len] = '\0';
            xor_cipher(log_data_out, data_len); // Decrypt
            return true;
        }

        offset += data_len;
        current_log_index++;
    }

    fprintf(stderr, "Log entry %d not found.\n", index);
    return false;
}

void secure_storage_list_logs(void) {
    uint16_t offset = 0;
    uint16_t log_index = 0;
    printf("\n--- Secure Storage Logs ---\n");
    while (offset < current_flash_offset) {
        uint16_t data_len;
        memcpy(&data_len, simulated_flash + offset, sizeof(uint16_t));
        offset += sizeof(uint16_t);

        char decrypted_log[LOG_ENTRY_SIZE];
        if (data_len < LOG_ENTRY_SIZE) {
            memcpy(decrypted_log, simulated_flash + offset, data_len);
            decrypted_log[data_len] = '\0';
            xor_cipher(decrypted_log, data_len); // Decrypt for display
            printf("Log %d (len %d): %s\n", log_index, data_len, decrypted_log);
        } else {
            printf("Log %d (len %d): [Corrupted or too large to display]\n", log_index, data_len);
        }

        offset += data_len;
        log_index++;
    }
    printf("---------------------------\n");
}

