#ifndef ISO8583_H
#define ISO8583_H

#include <stdint.h>
#include <stdbool.h>

#define ISO_BUFFER_SIZE 512

// ISO 8583 Field IDs
enum {
    ISO_FIELD_PAN = 2,
    ISO_FIELD_PROC_CODE = 3,
    ISO_FIELD_AMOUNT = 4,
    ISO_FIELD_TRANS_DATETIME = 7,
    ISO_FIELD_STAN = 11,
    ISO_FIELD_LOCAL_TRANS_TIME = 12,
    ISO_FIELD_RRN = 37,
    ISO_FIELD_TERM_ID = 41,
    ISO_FIELD_CURRENCY_CODE = 49,
    ISO_FIELD_PRIVATE_DATA = 128 // Example for a private field
};

typedef struct {
    char mti[5]; // Message Type Indicator, e.g., "0200", "0210"
    uint8_t bitmap[8]; // 64-bit bitmap
    char fields[129][ISO_BUFFER_SIZE]; // Store field values as strings
    int field_lengths[129]; // Store actual length of each field
    uint8_t buffer[ISO_BUFFER_SIZE]; // Raw message buffer
    int buffer_len; // Length of the raw message in buffer
} iso8583_message_t;

// Function prototypes
void iso8583_init_message(iso8583_message_t *msg);
bool iso8583_set_mti(iso8583_message_t *msg, const char *mti);
bool iso8583_set_field(iso8583_message_t *msg, int field_id, const char *value);
bool iso8583_get_field(const iso8583_message_t *msg, int field_id, char *value_out, int max_len);
bool iso8583_build_message(iso8583_message_t *msg);
bool iso8583_parse_message(iso8583_message_t *msg, const uint8_t *buffer, int buffer_len);

#endif // ISO8583_H

