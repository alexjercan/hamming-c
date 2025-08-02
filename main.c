#include <time.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

#define HAMMING_N 7
#define HAMMING_K 4

static void printf_binary(unsigned char byte) {
    for (size_t i = 0; i < 8; i++) {
        printf("%d", (byte >> (8 - i - 1)) & 1);
    }
}

const unsigned char H[HAMMING_N - HAMMING_K][HAMMING_N] = {
    { 1, 1, 0, 1, 1, 0, 0 },
    { 1, 0, 1, 1, 0, 1, 0 },
    { 0, 1, 1, 1, 0, 0, 1 }
};

const unsigned char G[HAMMING_K][HAMMING_N] = {
    { 1, 0, 0, 0, 1, 1, 0 },
    { 0, 1, 0, 0, 1, 0, 1 },
    { 0, 0, 1, 0, 0, 1, 1 },
    { 0, 0, 0, 1, 1, 1, 1 },
};

static void hamming__helper_encode(unsigned char nibble, unsigned char *byte) {
    unsigned char a[HAMMING_K] = {
        (nibble >> 3) & 1,
        (nibble >> 2) & 1,
        (nibble >> 1) & 1,
        (nibble >> 0) & 1
    };
    unsigned char x[HAMMING_N] = {0};

    for (size_t i = 0; i < HAMMING_N; i++) {
        unsigned char sum = 0;
        for (size_t j = 0; j < HAMMING_K; j++) {
            sum += a[j] * G[j][i];
        }
        x[i] = (sum % 2) & 1;
    }

    *byte = 0;
    for (size_t i = 0; i < HAMMING_N; i++) {
        *byte = *byte | (x[i] << (HAMMING_N - i));
    }
}

static void hamming__helper_decode(unsigned char byte, unsigned char *nibble) {
    unsigned char r[HAMMING_N] = {0};
    for (size_t i = 0; i < HAMMING_N; i++) {
        r[i] = (byte >> (HAMMING_N - i)) & 1;
    }

    unsigned char s[HAMMING_N - HAMMING_K] = {0};
    for (size_t i = 0; i < HAMMING_N - HAMMING_K; i++) {
        unsigned char sum = 0;
        for (size_t j = 0; j < HAMMING_N; j++) {
            sum += H[i][j] * r[j];
        }
        s[i] = (sum % 2) & 1;
    }

    size_t syndrome = 0;
    for (size_t i = 0; i < HAMMING_N - HAMMING_K; i++) {
        syndrome = syndrome | (s[i] << (HAMMING_N - HAMMING_K - i - 1));
    }

    if (syndrome == 0) {
        *nibble = (byte >> 4) & 0b00001111;
        return;
    }

    size_t index = 0;
    for (size_t i = 0; i < HAMMING_N; i++) {
        int matching = 1;
        for (size_t j = 0; j < HAMMING_N - HAMMING_K; j++) {
            if (s[j] != H[j][i]) {
                matching = 0;
                break;
            }
        }

        if (matching == 1) {
            index = i;
            break;
        }
    }

    byte = byte ^ (1 << (HAMMING_N - index));
    *nibble = (byte >> 4) & 0b00001111;
}

static void hamming_encode(const unsigned char *message, size_t message_length,
                           unsigned char **output, size_t *output_length) {
    *output_length = message_length * 2;
    *output = malloc(*output_length * sizeof(unsigned char));
    if (*output == NULL) {
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < message_length; i++) {
        unsigned char byte = message[i];

        unsigned char high = (byte >> 4) & 0b00001111;
        size_t high_index = i * 2;
        hamming__helper_encode(high, &(*output)[high_index]);

        unsigned char lower = byte & 0b00001111;
        size_t lower_index = i * 2 + 1;
        hamming__helper_encode(lower, &(*output)[lower_index]);
    }
}

static void hamming_decode(const unsigned char *message, size_t message_length,
                            unsigned char **output, size_t *output_length) {
    *output_length = message_length / 2;
    *output = malloc(*output_length * sizeof(unsigned char));
    if (*output == NULL) {
        exit(EXIT_FAILURE);
    }

    for (size_t i = 0; i < *output_length; i++) {
        unsigned char high = 0;
        size_t high_index = i * 2;
        unsigned char high_byte = message[high_index];
        hamming__helper_decode(high_byte, &high);

        unsigned char lower = 0;
        size_t lower_index = i * 2 + 1;
        unsigned char lower_byte = message[lower_index];
        hamming__helper_decode(lower_byte, &lower);

        (*output)[i] = (high << 4) | lower;
    }
}

static void add_1bit_err(unsigned char *byte) {
    size_t index = rand() % HAMMING_N;
    (*byte) = (*byte) ^ (1 << (HAMMING_N - index));
}

int main() {
    srand(time(NULL));

    unsigned char *message = (unsigned char *)"Hello, World";
    size_t message_length = 12;

    unsigned char *output = NULL;
    size_t output_length = 0;
    hamming_encode(message, message_length, &output, &output_length);
    printf("Encoded message, new length: %zu\n", output_length);

    // Insert dummy error
    for (size_t i = 0; i < output_length; i++) {
        if ((double)rand() / RAND_MAX >= 0.5) {
            add_1bit_err(&output[i]);
        }
    }

    unsigned char *original = NULL;
    size_t original_length = 0;
    hamming_decode(output, output_length, &original, &original_length);
    printf("%.*s\n", (int)original_length, original);

    free(output);
    free(original);

    return 0;
}
