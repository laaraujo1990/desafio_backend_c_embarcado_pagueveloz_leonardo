CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -Iinclude
LDFLAGS = 

SRC_DIR = src
CLI_DIR = cli
TESTS_DIR = tests
DOCS_DIR = docs

SRCS = $(SRC_DIR)/luhn.c \
       $(SRC_DIR)/iso8583.c \
       $(SRC_DIR)/fsm.c \
       $(SRC_DIR)/secure_storage.c

OBJS = $(SRCS:.c=.o)

CLI_SRC = $(CLI_DIR)/main.c
CLI_OBJ = $(CLI_SRC:.c=.o)
CLI_EXEC = cli/pos_terminal

.PHONY: all build test demo clean

all: build

build: $(CLI_EXEC)

$(CLI_EXEC): $(OBJS) $(CLI_OBJ)
	$(CC) $(CFLAGS) $^ -o $@ $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

test: build	# The CLI itself contains test functions
	@echo "Running automated tests..."
	./$(CLI_EXEC) test

demo:
	@echo "Running demo mode..."
	@echo "Usage: make demo PAN=<card_number> AMOUNT=<transaction_amount>"
	@echo "Example: make demo PAN=49927398716 AMOUNT=000000010000"
	@echo "Or just run: ./$(CLI_EXEC) demo <pan> <amount>"

list_logs:
	@echo "Listing persisted logs..."
	./$(CLI_EXEC) list_logs

clean:
	rm -f $(OBJS) $(CLI_OBJ) $(CLI_EXEC)
	@echo "Cleaned up build artifacts."

