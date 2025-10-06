#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include "luhn.h"
#include "iso8583.h"
#include "fsm.h"
#include "secure_storage.h"

// Function to simulate a transaction
void simulate_transaction(fsm_context_t *fsm_ctx, const char *pan, const char *amount) {
    printf("\n--- Iniciando Transação Simulada ---\n");
    fsm_process_event(fsm_ctx, EVENT_START_TRANS);

    // Simulate card read
    if (luhn_validate(pan)) {
        printf("PAN %s valid according to Luhn algorithm.\n", pan);
        strncpy(fsm_ctx->pan, pan, sizeof(fsm_ctx->pan) - 1);
        strncpy(fsm_ctx->amount, amount, sizeof(fsm_ctx->amount) - 1);
        fsm_process_event(fsm_ctx, EVENT_CARD_READ);
    } else {
        printf("PAN %s invalid. Transaction aborted.\n", pan);
        fsm_process_event(fsm_ctx, EVENT_RESET);
        return;
    }

    // Build ISO 8583 message
    iso8583_message_t msg;
    iso8583_init_message(&msg);
    iso8583_set_mti(&msg, "0200");
    iso8583_set_field(&msg, ISO_FIELD_PAN, pan);
    iso8583_set_field(&msg, ISO_FIELD_AMOUNT, amount);
    iso8583_set_field(&msg, ISO_FIELD_PROC_CODE, "000000"); // Sale
    iso8583_set_field(&msg, ISO_FIELD_STAN, "000001"); // System Trace Audit Number
    iso8583_set_field(&msg, ISO_FIELD_TERM_ID, "POS12345");
    iso8583_set_field(&msg, ISO_FIELD_CURRENCY_CODE, "986"); // BRL

    // Generate current time for field 7 and 12
    time_t rawtime;
    struct tm *info;
    char datetime_buffer[11]; // YYMMDDhhmmss
    char time_buffer[7]; // hhmmss

    time(&rawtime);
    info = localtime(&rawtime);

    strftime(datetime_buffer, sizeof(datetime_buffer), "%m%d%H%M%S", info);
    iso8583_set_field(&msg, ISO_FIELD_TRANS_DATETIME, datetime_buffer);

    strftime(time_buffer, sizeof(time_buffer), "%H%M%S", info);
    iso8583_set_field(&msg, ISO_FIELD_LOCAL_TRANS_TIME, time_buffer);

    // Simulate RRN
    char rrn[13];
    sprintf(rrn, "%012d", rand() % 1000000000);
    iso8583_set_field(&msg, ISO_FIELD_RRN, rrn);
    strncpy(fsm_ctx->transaction_id, rrn, sizeof(fsm_ctx->transaction_id) - 1);

    if (iso8583_build_message(&msg)) {
        printf("ISO 8583 message built successfully. Length: %d\n", msg.buffer_len);
        // Log the transaction (masking PAN happens inside secure_storage_write_log)
        char log_entry[LOG_ENTRY_SIZE];
        snprintf(log_entry, LOG_ENTRY_SIZE, "MTI: %s, PAN: %s, Amount: %s, RRN: %s", msg.mti, pan, amount, rrn);
        secure_storage_write_log(log_entry);

        fsm_process_event(fsm_ctx, EVENT_ISO_SENT);

        // Simulate host response (randomly approved or declined)
        if (rand() % 2 == 0) {
            fsm_process_event(fsm_ctx, EVENT_RESP_APPROVED);
        } else {
            fsm_process_event(fsm_ctx, EVENT_RESP_DECLINED);
        }
    } else {
        printf("Failed to build ISO 8583 message. Transaction aborted.\n");
        fsm_process_event(fsm_ctx, EVENT_RESET);
    }

    printf("Current FSM State: %d\n", fsm_ctx->current_state);
    fsm_process_event(fsm_ctx, EVENT_RESET); // Reset FSM after transaction
    printf("--- Transação Simulada Finalizada ---\n");
}

void run_luhn_tests() {
    printf("\n--- Executando Testes do Algoritmo de Luhn ---\n");
    struct {
        const char *pan;
        bool expected;
    } tests[] = {
        {"49927398716", true},   // Valid
        {"49927398717", false},  // Invalid
        {"1234567890123452", true}, // Valid
        {"1234567890123456", false}, // Invalid
        {"79927398713", true},   // Valid
        {"123", false},          // Too short
        {"", false},             // Empty
        {NULL, false},           // NULL
        {"123A", false}          // Non-digit
    };

    int num_tests = sizeof(tests) / sizeof(tests[0]);
    int passed = 0;

    for (int i = 0; i < num_tests; i++) {
        bool result = luhn_validate(tests[i].pan);
        if (result == tests[i].expected) {
            printf("Test %d (PAN: %s): PASSED\n", i + 1, tests[i].pan ? tests[i].pan : "NULL");
            passed++;
        } else {
            printf("Test %d (PAN: %s): FAILED (Expected %s, Got %s)\n", i + 1, tests[i].pan ? tests[i].pan : "NULL", tests[i].expected ? "true" : "false", result ? "true" : "false");
        }
    }
    printf("Luhn Tests: %d/%d passed.\n", passed, num_tests);
    printf("--- Testes do Algoritmo de Luhn Finalizados ---\n");
}

void run_iso8583_tests() {
    printf("\n--- Executando Testes ISO 8583 ---\n");
    iso8583_message_t msg_build, msg_parse;
    char field_value[ISO_BUFFER_SIZE];
    bool test_passed = true;

    // Test 1: Build and parse a simple message
    iso8583_init_message(&msg_build);
    iso8583_set_mti(&msg_build, "0200");
    iso8583_set_field(&msg_build, ISO_FIELD_PAN, "49927398716");
    iso8583_set_field(&msg_build, ISO_FIELD_AMOUNT, "000000010000");
    iso8583_set_field(&msg_build, ISO_FIELD_TERM_ID, "TESTTERM");

    if (!iso8583_build_message(&msg_build)) {
        printf("Test 1 FAILED: Failed to build message.\n");
        test_passed = false;
    } else {
        printf("Test 1 PASSED: Message built successfully. Length: %d\n", msg_build.buffer_len);

        if (!iso8583_parse_message(&msg_parse, msg_build.buffer, msg_build.buffer_len)) {
            printf("Test 1 FAILED: Failed to parse message.\n");
            test_passed = false;
        } else {
            if (strcmp(msg_parse.mti, "0200") != 0) {
                printf("Test 1 FAILED: MTI mismatch (Expected 0200, Got %s).\n", msg_parse.mti);
                test_passed = false;
            }
            if (iso8583_get_field(&msg_parse, ISO_FIELD_PAN, field_value, sizeof(field_value)) && strcmp(field_value, "49927398716") == 0) {
                printf("Test 1 PASSED: PAN parsed correctly.\n");
            } else {
                printf("Test 1 FAILED: PAN parsing failed or mismatch.\n");
                test_passed = false;
            }
            if (iso8583_get_field(&msg_parse, ISO_FIELD_AMOUNT, field_value, sizeof(field_value)) && strcmp(field_value, "000000010000") == 0) {
                printf("Test 1 PASSED: Amount parsed correctly.\n");
            } else {
                printf("Test 1 FAILED: Amount parsing failed or mismatch.\n");
                test_passed = false;
            }
            if (iso8583_get_field(&msg_parse, ISO_FIELD_TERM_ID, field_value, sizeof(field_value)) && strcmp(field_value, "TESTTERM") == 0) {
                printf("Test 1 PASSED: Terminal ID parsed correctly.\n");
            } else {
                printf("Test 1 FAILED: Terminal ID parsing failed or mismatch.\n");
                test_passed = false;
            }
        }
    }

    printf("ISO 8583 Tests: %s\n", test_passed ? "ALL PASSED" : "SOME FAILED");
    printf("--- Testes ISO 8583 Finalizados ---\n");
}

void run_fsm_tests() {
    printf("\n--- Executando Testes da Máquina de Estados (FSM) ---\n");
    fsm_context_t ctx;
    fsm_init(&ctx);
    bool test_passed = true;

    // Test 1: Basic flow
    printf("FSM Test 1: Basic flow (IDLE -> CARD -> ISO_SEND -> WAIT_RESP -> APPROVED)\n");
    if (fsm_process_event(&ctx, EVENT_START_TRANS) != STATE_CARD) test_passed = false;
    if (fsm_process_event(&ctx, EVENT_CARD_READ) != STATE_ISO_SEND) test_passed = false;
    if (fsm_process_event(&ctx, EVENT_ISO_SENT) != STATE_WAIT_RESP) test_passed = false;
    if (fsm_process_event(&ctx, EVENT_RESP_APPROVED) != STATE_APPROVED) test_passed = false;
    if (ctx.current_state == STATE_APPROVED) {
        printf("Test 1 PASSED.\n");
    } else {
        printf("Test 1 FAILED. Current state: %d\n", ctx.current_state);
        test_passed = false;
    }
    fsm_process_event(&ctx, EVENT_RESET);

    // Test 2: Timeout during WAIT_RESP
    printf("FSM Test 2: Timeout during WAIT_RESP (IDLE -> CARD -> ISO_SEND -> WAIT_RESP -> TIMEOUT -> IDLE)\n");
    fsm_init(&ctx);
    fsm_process_event(&ctx, EVENT_START_TRANS);
    fsm_process_event(&ctx, EVENT_CARD_READ);
    fsm_process_event(&ctx, EVENT_ISO_SENT);
    if (fsm_process_event(&ctx, EVENT_TIMEOUT) != STATE_IDLE) {
        printf("Test 2 FAILED. Current state: %d\n", ctx.current_state);
        test_passed = false;
    } else {
        printf("Test 2 PASSED.\n");
    }

    printf("FSM Tests: %s\n", test_passed ? "ALL PASSED" : "SOME FAILED");
    printf("--- Testes da Máquina de Estados (FSM) Finalizados ---\n");
}

void run_secure_storage_tests() {
    printf("\n--- Executando Testes de Persistência Segura ---\n");
    secure_storage_init();
    bool test_passed = true;
    char read_buffer[LOG_ENTRY_SIZE];

    // Test 1: Write and read a log
    const char *log1 = "Transaction 1: PAN 1234567890123456, Amount 100.00, RRN 123456789012";
    if (!secure_storage_write_log(log1)) {
        printf("Test 1 FAILED: Failed to write log 1.\n");
        test_passed = false;
    } else {
        if (secure_storage_read_log(0, read_buffer, sizeof(read_buffer))) {
            // PAN should be masked in the stored log, but decrypted here for comparison
            // The masking happens before encryption, so the decrypted log should have masked PAN
            char expected_log1[LOG_ENTRY_SIZE];
            snprintf(expected_log1, LOG_ENTRY_SIZE, "Transaction 1: PAN 123456******3456, Amount 100.00, RRN 123456789012");
            if (strcmp(read_buffer, expected_log1) == 0) {
                printf("Test 1 PASSED: Log 1 written and read correctly (masked PAN).\n");
            } else {
                printf("Test 1 FAILED: Log 1 read mismatch. Expected: %s, Got: %s\n", expected_log1, read_buffer);
                test_passed = false;
            }
        } else {
            printf("Test 1 FAILED: Failed to read log 1.\n");
            test_passed = false;
        }
    }

    // Test 2: Write another log and list all
    const char *log2 = "Transaction 2: PAN 9876543210987654, Amount 25.50, RRN 098765432109";
    if (!secure_storage_write_log(log2)) {
        printf("Test 2 FAILED: Failed to write log 2.\n");
        test_passed = false;
    } else {
        printf("Test 2 PASSED: Log 2 written.\n");
    }

    printf("Listing all logs:\n");
    secure_storage_list_logs();

    printf("Secure Storage Tests: %s\n", test_passed ? "ALL PASSED" : "SOME FAILED");
    printf("--- Testes de Persistência Segura Finalizados ---\n");
}

int main(int argc, char *argv[]) {
    srand(time(NULL)); // Seed for random number generation
    fsm_context_t fsm_ctx;
    fsm_init(&fsm_ctx);
    secure_storage_init();

    if (argc < 2) {
        printf("Usage: %s <command> [args]\n", argv[0]);
        printf("Commands:\n");
        printf("  demo <pan> <amount> - Run a simulated sale transaction\n");
        printf("  test - Run automated unit tests for Luhn, ISO8583, FSM, Secure Storage\n");
        printf("  list_logs - List and decipher persisted logs\n");
        return 1;
    }

    if (strcmp(argv[1], "demo") == 0) {
        if (argc < 4) {
            printf("Usage: %s demo <pan> <amount>\n", argv[0]);
            return 1;
        }
        simulate_transaction(&fsm_ctx, argv[2], argv[3]);
    } else if (strcmp(argv[1], "test") == 0) {
        run_luhn_tests();
        run_iso8583_tests();
        run_fsm_tests();
        run_secure_storage_tests();
    } else if (strcmp(argv[1], "list_logs") == 0) {
        secure_storage_list_logs();
    } else {
        printf("Unknown command: %s\n", argv[1]);
        return 1;
    }

    return 0;
}

