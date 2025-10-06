#include "luhn.h"
#include <string.h>
#include <stdlib.h>

bool luhn_validate(const char *pan) {
    int sum = 0;
    int double_digit = 0;
    bool alternate = false;

    if (pan == NULL || strlen(pan) == 0) {
        return false;
    }

    int len = strlen(pan);
    for (int i = len - 1; i >= 0; i--) {
        if (pan[i] < '0' || pan[i] > '9') {
            return false; // Non-digit character found
        }
        int digit = pan[i] - '0';

        if (alternate) {
            double_digit = digit * 2;
            if (double_digit > 9) {
                double_digit = double_digit - 9;
            }
            sum += double_digit;
        } else {
            sum += digit;
        }
        alternate = !alternate;
    }

    return (sum % 10 == 0);
}

