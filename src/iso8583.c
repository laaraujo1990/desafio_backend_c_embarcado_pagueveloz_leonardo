#include "iso8583.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

// Helper function to set a bit in the bitmap
static void set_bitmap_bit(uint8_t *bitmap, int field_id) {
    if (field_id >= 1 && field_id <= 64) {
        bitmap[(field_id - 1) / 8] |= (0x80 >> ((field_id - 1) % 8));
    } else if (field_id >= 65 && field_id <= 128) {
        // Set bit 1 for secondary bitmap presence
        bitmap[0] |= 0x80; // Bit 1 is the most significant bit of the first byte
        bitmap[((field_id - 65) / 8) + 8] |= (0x80 >> ((field_id - 65) % 8));
    }
}

// Helper function to check a bit in the bitmap
static bool check_bitmap_bit(const uint8_t *bitmap, int field_id) {
    if (field_id >= 1 && field_id <= 64) {
        return (bitmap[(field_id - 1) / 8] & (0x80 >> ((field_id - 1) % 8))) != 0;
    } else if (field_id >= 65 && field_id <= 128) {
        if (!(bitmap[0] & 0x80)) { // Check if secondary bitmap is present
            return false;
        }
        return (bitmap[((field_id - 65) / 8) + 8] & (0x80 >> ((field_id - 65) % 8))) != 0;
    }
    return false;
}

// Helper to convert hex char to int
static int hex_char_to_int(char c) {
    if (c >= '0' && c <= '9') return c - '0';
    if (c >= 'A' && c <= 'F') return c - 'A' + 10;
    if (c >= 'a' && c <= 'f') return c - 'a' + 10;
    return -1;
}

// Helper to convert hex string to byte array
static void hex_to_bytes(const char *hex_str, uint8_t *byte_arr, int len) {
    for (int i = 0; i < len; i++) {
        byte_arr[i] = (hex_char_to_int(hex_str[i*2]) << 4) | hex_char_to_int(hex_str[i*2+1]);
    }
}

// Helper to convert byte array to hex string
static void bytes_to_hex(const uint8_t *byte_arr, char *hex_str, int len) {
    for (int i = 0; i < len; i++) {
        sprintf(&hex_str[i*2], "%02X", byte_arr[i]);
    }
}

void iso8583_init_message(iso8583_message_t *msg) {
    if (msg == NULL) return;
    memset(msg, 0, sizeof(iso8583_message_t));
}

bool iso8583_set_mti(iso8583_message_t *msg, const char *mti) {
    if (msg == NULL || mti == NULL || strlen(mti) != 4) return false;
    strncpy(msg->mti, mti, 4);
    msg->mti[4] = '\0';
    return true;
}

bool iso8583_set_field(iso8583_message_t *msg, int field_id, const char *value) {
    if (msg == NULL || field_id < 1 || field_id > 128 || value == NULL) return false;
    if (strlen(value) >= ISO_BUFFER_SIZE) return false; // Field value too long

    strncpy(msg->fields[field_id], value, ISO_BUFFER_SIZE - 1);
    msg->fields[field_id][ISO_BUFFER_SIZE - 1] = '\0';
    msg->field_lengths[field_id] = strlen(value);
    set_bitmap_bit(msg->bitmap, field_id);
    return true;
}

bool iso8583_get_field(const iso8583_message_t *msg, int field_id, char *value_out, int max_len) {
    if (msg == NULL || field_id < 1 || field_id > 128 || value_out == NULL || max_len <= 0) return false;
    if (!check_bitmap_bit(msg->bitmap, field_id)) return false; // Field not present

    int len = msg->field_lengths[field_id];
    if (len >= max_len) return false; // Output buffer too small

    strncpy(value_out, msg->fields[field_id], len);
    value_out[len] = '\0';
    return true;
}

bool iso8583_build_message(iso8583_message_t *msg) {
    if (msg == NULL || strlen(msg->mti) != 4) return false;

    int offset = 0;

    // MTI
    memcpy(msg->buffer + offset, msg->mti, 4);
    offset += 4;

    // Bitmap (16 bytes for primary and secondary)
    // The bitmap in the struct is 8 bytes, but we need to handle secondary bitmap if present
    uint8_t full_bitmap[16];
    memset(full_bitmap, 0, sizeof(full_bitmap));
    memcpy(full_bitmap, msg->bitmap, 8); // Copy primary bitmap

    if (check_bitmap_bit(msg->bitmap, 65)) { // If secondary bitmap is present (bit 1 of primary bitmap is set)
        memcpy(full_bitmap + 8, msg->bitmap + 8, 8); // Copy secondary bitmap
        memcpy(msg->buffer + offset, full_bitmap, 16); // Copy 16 bytes
        offset += 16;
    } else {
        memcpy(msg->buffer + offset, full_bitmap, 8); // Copy 8 bytes
        offset += 8;
    }

    // Fields
    for (int i = 1; i <= 128; i++) {
        if (check_bitmap_bit(msg->bitmap, i)) {
            const char *field_value = msg->fields[i];
            int field_len = msg->field_lengths[i];

            // Handle variable length fields (LLVAR, LLLVAR) - for now, all are fixed or implicit
            // For simplicity, assuming fixed length or implicit length for specified fields
            // Field 2 (PAN) is LLVAR (up to 19 digits)
            // Field 3 (Processing Code) is fixed 6 digits
            // Field 4 (Amount) is fixed 12 digits
            // Field 7 (Transmission Date & Time) is fixed 10 digits
            // Field 11 (STAN) is fixed 6 digits
            // Field 12 (Local Transaction Time) is fixed 6 digits
            // Field 37 (Retrieval Reference Number) is fixed 12 digits
            // Field 41 (Card Acceptor Terminal ID) is fixed 8 digits
            // Field 49 (Currency Code) is fixed 3 digits
            // Field 128 (Private Data) is LLLVAR (up to 999 digits)

            if (i == ISO_FIELD_PAN) { // LLVAR, up to 19 digits
                if (offset + 2 + field_len > ISO_BUFFER_SIZE) return false;
                sprintf((char*)(msg->buffer + offset), "%02d", field_len);
                offset += 2;
                memcpy(msg->buffer + offset, field_value, field_len);
                offset += field_len;
            } else if (i == ISO_FIELD_PRIVATE_DATA) { // LLLVAR, up to 999 digits
                if (offset + 3 + field_len > ISO_BUFFER_SIZE) return false;
                sprintf((char*)(msg->buffer + offset), "%03d", field_len);
                offset += 3;
                memcpy(msg->buffer + offset, field_value, field_len);
                offset += field_len;
            } else {
                if (offset + field_len > ISO_BUFFER_SIZE) return false;
                memcpy(msg->buffer + offset, field_value, field_len);
                offset += field_len;
            }
        }
    }

    msg->buffer_len = offset;
    return true;
}

bool iso8583_parse_message(iso8583_message_t *msg, const uint8_t *buffer, int buffer_len) {
    if (msg == NULL || buffer == NULL || buffer_len < 12) return false; // MTI (4) + Primary Bitmap (8)

    iso8583_init_message(msg);
    int offset = 0;

    // MTI
    memcpy(msg->mti, buffer + offset, 4);
    msg->mti[4] = '\0';
    offset += 4;

    // Bitmap
    memcpy(msg->bitmap, buffer + offset, 8); // Copy primary bitmap
    offset += 8;

    if (check_bitmap_bit(msg->bitmap, 1)) { // Check if secondary bitmap is present
        if (buffer_len < 16 + 4) return false; // MTI (4) + Primary (8) + Secondary (8)
        memcpy(msg->bitmap + 8, buffer + offset, 8); // Copy secondary bitmap
        offset += 8;
    }

    // Fields
    for (int i = 1; i <= 128; i++) {
        if (check_bitmap_bit(msg->bitmap, i)) {
            int field_len = 0;
            char len_str[4];

            if (i == ISO_FIELD_PAN) { // LLVAR
                if (offset + 2 > buffer_len) return false;
                memcpy(len_str, buffer + offset, 2);
                len_str[2] = '\0';
                field_len = atoi(len_str);
                offset += 2;
            } else if (i == ISO_FIELD_PRIVATE_DATA) { // LLLVAR
                if (offset + 3 > buffer_len) return false;
                memcpy(len_str, buffer + offset, 3);
                len_str[3] = '\0';
                field_len = atoi(len_str);
                offset += 3;
            } else if (i == ISO_FIELD_PROC_CODE) { field_len = 6; }
            else if (i == ISO_FIELD_AMOUNT) { field_len = 12; }
            else if (i == ISO_FIELD_TRANS_DATETIME) { field_len = 10; }
            else if (i == ISO_FIELD_STAN) { field_len = 6; }
            else if (i == ISO_FIELD_LOCAL_TRANS_TIME) { field_len = 6; }
            else if (i == ISO_FIELD_RRN) { field_len = 12; }
            else if (i == ISO_FIELD_TERM_ID) { field_len = 8; }
            else if (i == ISO_FIELD_CURRENCY_CODE) { field_len = 3; }
            else { /* Unknown field, or fixed length not explicitly handled. For this challenge, we only care about the specified fields. */
                // For robustness, we might need a lookup table for field lengths.
                // For now, if it's not a variable length field, and not one of the specified fixed ones, we skip it or assume 0 length.
                // This is a simplification for the challenge scope.
                continue;
            }

            if (offset + field_len > buffer_len || field_len >= ISO_BUFFER_SIZE) return false;

            memcpy(msg->fields[i], buffer + offset, field_len);
            msg->fields[i][field_len] = '\0';
            msg->field_lengths[i] = field_len;
            offset += field_len;
        }
    }

    msg->buffer_len = offset;
    return true;
}

