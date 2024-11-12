#ifndef ROTARY_ENCODER_H
#define ROTARY_ENCODER_H

#include <stdint.h>
#include <stdbool.h>
#include <linux/input.h>

typedef struct RotaryEncoder RotaryEncoder;

// Create a new rotary encoder
RotaryEncoder *rotary_encoder_create(
    uint8_t pinA,
    uint8_t pinB,
    int keyCodeCW,
    int keyCodeCCW,
    int keyCodePress,
    uint8_t pressPin);

// Process encoder state and emit events
void rotary_encoder_process(
    RotaryEncoder *encoder,
    uint8_t bankState,
    void (*emit_callback)(int type, int code, int value, void *user_data),
    void *user_data);

// Clean up
void rotary_encoder_cleanup(RotaryEncoder *encoder);

#endif // ROTARY_ENCODER_H