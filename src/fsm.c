#include "fsm.h"
#include <stdio.h>
#include <string.h>

void fsm_init(fsm_context_t *ctx) {
    if (ctx == NULL) return;
    ctx->current_state = STATE_IDLE;
    memset(ctx->transaction_id, 0, sizeof(ctx->transaction_id));
    memset(ctx->pan, 0, sizeof(ctx->pan));
    memset(ctx->amount, 0, sizeof(ctx->amount));
    printf("FSM initialized. Current state: IDLE\n");
}

fsm_state_t fsm_process_event(fsm_context_t *ctx, fsm_event_t event) {
    if (ctx == NULL) return STATE_IDLE; // Should not happen

    fsm_state_t next_state = ctx->current_state;

    switch (ctx->current_state) {
        case STATE_IDLE:
            if (event == EVENT_START_TRANS) {
                next_state = STATE_CARD;
                printf("Event: START_TRANS -> State: CARD (Waiting for card input)\n");
            } else if (event == EVENT_RESET) {
                fsm_init(ctx);
            }
            break;
        case STATE_CARD:
            if (event == EVENT_CARD_READ) {
                next_state = STATE_ISO_SEND;
                printf("Event: CARD_READ -> State: ISO_SEND (Preparing and sending ISO message)\n");
            } else if (event == EVENT_TIMEOUT || event == EVENT_RESET) {
                next_state = STATE_IDLE;
                printf("Event: TIMEOUT/RESET -> State: IDLE (Transaction cancelled)\n");
                fsm_init(ctx);
            }
            break;
        case STATE_ISO_SEND:
            if (event == EVENT_ISO_SENT) {
                next_state = STATE_WAIT_RESP;
                printf("Event: ISO_SENT -> State: WAIT_RESP (Waiting for host response)\n");
            } else if (event == EVENT_TIMEOUT || event == EVENT_RESET) {
                next_state = STATE_IDLE;
                printf("Event: TIMEOUT/RESET -> State: IDLE (Transaction cancelled)\n");
                fsm_init(ctx);
            }
            break;
        case STATE_WAIT_RESP:
            if (event == EVENT_RESP_APPROVED) {
                next_state = STATE_APPROVED;
                printf("Event: RESP_APPROVED -> State: APPROVED (Transaction approved)\n");
            } else if (event == EVENT_RESP_DECLINED) {
                next_state = STATE_DECLINED;
                printf("Event: RESP_DECLINED -> State: DECLINED (Transaction declined)\n");
            } else if (event == EVENT_TIMEOUT) {
                // Automatic reverse by timeout
                next_state = STATE_IDLE;
                printf("Event: TIMEOUT -> State: IDLE (Transaction timed out, automatic reverse)\n");
                fsm_init(ctx);
            } else if (event == EVENT_RESET) {
                next_state = STATE_IDLE;
                printf("Event: RESET -> State: IDLE (Transaction cancelled)\n");
                fsm_init(ctx);
            }
            break;
        case STATE_APPROVED:
        case STATE_DECLINED:
            if (event == EVENT_RESET) {
                next_state = STATE_IDLE;
                printf("Event: RESET -> State: IDLE (Transaction finished, resetting)\n");
                fsm_init(ctx);
            }
            break;
        default:
            printf("Unknown state or event combination.\n");
            break;
    }

    ctx->current_state = next_state;
    return next_state;
}

