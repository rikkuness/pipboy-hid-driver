#include "rotary.h"
#include <stdlib.h>

#define DIR_NONE 0x0
#define DIR_CW 0x10
#define DIR_CCW 0x20

#define R_START 0x0
#define R_CW_FINAL 0x1
#define R_CW_BEGIN 0x2
#define R_CW_NEXT 0x3
#define R_CCW_BEGIN 0x4
#define R_CCW_FINAL 0x5
#define R_CCW_NEXT 0x6

static const unsigned char ttable[7][4] = {
    {R_START, R_CW_BEGIN, R_CCW_BEGIN, R_START},
    {R_CW_NEXT, R_START, R_CW_FINAL, R_START | DIR_CW},
    {R_CW_NEXT, R_CW_BEGIN, R_START, R_START},
    {R_CW_NEXT, R_CW_BEGIN, R_CW_FINAL, R_START},
    {R_CCW_NEXT, R_START, R_CCW_BEGIN, R_START},
    {R_CCW_NEXT, R_CCW_FINAL, R_START, R_START | DIR_CCW},
    {R_CCW_NEXT, R_CCW_FINAL, R_CCW_BEGIN, R_START},
};

struct RotaryEncoder
{
  uint8_t pinA;
  uint8_t pinB;
  uint8_t state;
  int keyCodeCW;
  int keyCodeCCW;
  int keyCodePress;
  uint8_t pressPin;
};

RotaryEncoder *rotary_encoder_create(
    uint8_t pinA,
    uint8_t pinB,
    int keyCodeCW,
    int keyCodeCCW,
    int keyCodePress,
    uint8_t pressPin)
{
  RotaryEncoder *encoder = malloc(sizeof(RotaryEncoder));
  if (!encoder)
    return NULL;

  encoder->pinA = pinA;
  encoder->pinB = pinB;
  encoder->state = R_START;
  encoder->keyCodeCW = keyCodeCW;
  encoder->keyCodeCCW = keyCodeCCW;
  encoder->keyCodePress = keyCodePress;
  encoder->pressPin = pressPin;

  return encoder;
}

void rotary_encoder_process(
    RotaryEncoder *encoder,
    uint8_t bankState,
    void (*emit_callback)(int type, int code, int value, void *user_data),
    void *user_data)
{
  unsigned char encoderState =
      ((bankState >> encoder->pinA) & 1) << 1 |
      ((bankState >> encoder->pinB) & 1);

  encoder->state = ttable[encoder->state & 0xf][encoderState];
  unsigned char result = encoder->state & 0x30;

  switch (result)
  {
  case DIR_CW:
    emit_callback(EV_KEY, encoder->keyCodeCW, 1, user_data);
    break;

  case DIR_CCW:
    emit_callback(EV_KEY, encoder->keyCodeCCW, 1, user_data);
    break;

  default:
    emit_callback(EV_KEY, encoder->keyCodeCW, 0, user_data);
    emit_callback(EV_KEY, encoder->keyCodeCCW, 0, user_data);
  }

  if (encoder->keyCodePress && encoder->pressPin != 0xFF)
  {
    emit_callback(EV_KEY, encoder->keyCodePress,
                  (bankState >> encoder->pressPin) & 1,
                  user_data);
  }
}

void rotary_encoder_cleanup(RotaryEncoder *encoder)
{
  free(encoder);
}