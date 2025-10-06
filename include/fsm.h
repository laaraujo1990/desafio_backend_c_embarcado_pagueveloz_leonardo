#ifndef FSM_H
#define FSM_H

typedef enum {
    STATE_IDLE,
    STATE_CARD,
    STATE_ISO_SEND,
    STATE_WAIT_RESP,
    STATE_APPROVED,
    STATE_DECLINED
} fsm_state_t;

typedef enum {
    EVENT_START_TRANS,
    EVENT_CARD_READ,
    EVENT_ISO_SENT,
    EVENT_RESP_APPROVED,
    EVENT_RESP_DECLINED,
    EVENT_TIMEOUT,
    EVENT_RESET
} fsm_event_t;

typedef struct {
    fsm_state_t current_state;
    // Add any transaction data here that needs to be passed between states
    // For example, a transaction ID, amount, etc.
    char transaction_id[13]; // Example: RRN
    char pan[20]; // Example: PAN from card
    char amount[13]; // Example: Transaction amount
    // Other relevant transaction data
} fsm_context_t;

// Function prototypes
void fsm_init(fsm_context_t *ctx);
fsm_state_t fsm_process_event(fsm_context_t *ctx, fsm_event_t event);

#endif // FSM_H

