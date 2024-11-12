#include "mcp23017.h"
#include "rotary.h"
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <string.h>
#include <time.h>
#include <errno.h>
#include <fcntl.h>
#include <linux/uinput.h>

// Adress of the MCP23017 to use
#define I2C_BUS "/dev/i2c-11"
#define MCP_ADDR 0x27

#define MAX_ENCODERS 4

// Main tab select
#define PIPBOY_KEY_STAT KEY_F1
#define PIPBOY_KEY_ITEM KEY_F2
#define PIPBOY_KEY_DATA KEY_F3
#define PIPBOY_KEY_MAP KEY_F4
#define PIPBOY_KEY_RADIO KEY_F5

// Sub-tab select
#define PIPBOY_PAGE_LAST KEY_LEFT
#define PIPBOY_PAGE_NEXT KEY_RIGHT

// Scrolling up and down menus
#define PIPBOY_SCROLL_UP KEY_UP
#define PIPBOY_SCROLL_DOWN KEY_DOWN
#define PIPBOY_SCROLL_PRESS KEY_SPACE

/* msleep(): Sleep for the requested number of milliseconds. */
int msleep(long msec)
{
  struct timespec ts;
  int res;

  if (msec < 0)
  {
    errno = EINVAL;
    return -1;
  }

  ts.tv_sec = msec / 1000;
  ts.tv_nsec = (msec % 1000) * 1000000;

  do
  {
    res = nanosleep(&ts, &ts);
  } while (res && errno == EINTR);

  return res;
}

int createGamepad()
{
  int fd;
  fd = open("/dev/uinput", O_WRONLY | O_NDELAY);
  if (fd < 0)
  {
    fprintf(stderr, "Unable to create gamepad with uinput. Try running as sudo.\n");
    exit(1);
  }

  printf("Created gamepad!\n");

  // device structure
  // struct uinput_user_dev uidev;
  struct uinput_setup usetup;
  memset(&usetup, 0, sizeof(usetup));

  // init event
  ioctl(fd, UI_SET_EVBIT, EV_KEY);

  // Main tab selection
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_KEY_STAT);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_KEY_ITEM);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_KEY_DATA);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_KEY_MAP);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_KEY_RADIO);

  // Page selection
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_PAGE_LAST);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_PAGE_NEXT);

  // Menu scroll
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_SCROLL_UP);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_SCROLL_DOWN);
  ioctl(fd, UI_SET_KEYBIT, PIPBOY_SCROLL_PRESS);

  snprintf(usetup.name, UINPUT_MAX_NAME_SIZE, "PipBoy Control Board");
  usetup.id.bustype = BUS_USB;
  usetup.id.vendor = 0x1234;  /* sample vendor */
  usetup.id.product = 0x5678; /* sample product */
  // usetup.id.version = 1;

  ioctl(fd, UI_DEV_SETUP, &usetup);
  if (ioctl(fd, UI_DEV_CREATE))
  {
    fprintf(stderr, "Error while creating uinput device!\n");
    exit(1);
  }
  return fd;
}

// Callback function for emitting events
static void emit_event(int type, int code, int value, void *user_data)
{
  int fd = *(int *)user_data;
  struct input_event ie = {
      .type = type,
      .code = code,
      .value = value,
      .time = {0, 0}};
  write(fd, &ie, sizeof(ie));
}

int main(int argc, char *argv[])
{
  // Initialize MCP23017
  MCP23017 *mcp = mcp23017_init(I2C_BUS, MCP_ADDR);
  if (!mcp)
  {
    fprintf(stderr, "Failed to initialize MCP23017\n");
    return 1;
  }

  if (!mcp23017_configure(mcp))
  {
    fprintf(stderr, "Failed to configure MCP23017\n");
    mcp23017_cleanup(mcp);
    return 1;
  }

  // Initialize virtual gamepad
  int virtualGamepad = createGamepad(); // Your existing createGamepad function

  // Initialize encoders
  RotaryEncoder *encoders[MAX_ENCODERS];
  int numEncoders = 0;

  // Create encoder for menu select
  encoders[numEncoders++] = rotary_encoder_create(
      5,                // Pin A
      6,                // Pin B
      PIPBOY_PAGE_LAST, // CW key
      PIPBOY_PAGE_NEXT, // CCW key
      0,                // Press key
      0                 // Press pin
  );

  // Main loop
  uint8_t bankA, bankB, previousBankA = 0, previousBankB = 0;

  while (1)
  {
    if (!mcp23017_read_ports(mcp, &bankA, &bankB))
    {
      fprintf(stderr, "Failed to read MCP23017\n");
      msleep(1000000); // Wait a second before retrying
      continue;
    }

    // Process encoders
    for (int i = 0; i < numEncoders; i++)
    {
      rotary_encoder_process(encoders[i], bankA, emit_event, &virtualGamepad);
    }

    // Process other buttons
    emit_event(EV_KEY, PIPBOY_KEY_STAT, mcp23017_pin_state(bankA, 0), &virtualGamepad);
    emit_event(EV_KEY, PIPBOY_KEY_ITEM, mcp23017_pin_state(bankA, 1), &virtualGamepad);
    emit_event(EV_KEY, PIPBOY_KEY_DATA, mcp23017_pin_state(bankA, 2), &virtualGamepad);
    emit_event(EV_KEY, PIPBOY_KEY_MAP, mcp23017_pin_state(bankA, 3), &virtualGamepad);
    emit_event(EV_KEY, PIPBOY_KEY_RADIO, mcp23017_pin_state(bankA, 4), &virtualGamepad);

    // Submit report if state changed
    if (previousBankA != bankA || previousBankB != bankB)
    {
      emit_event(EV_SYN, SYN_REPORT, 0, &virtualGamepad);
    }

    // Store state for next loop
    previousBankA = bankA;
    previousBankB = bankB;

    msleep(100);
  }

  // Cleanup
  for (int i = 0; i < numEncoders; i++)
  {
    rotary_encoder_cleanup(encoders[i]);
  }
  mcp23017_cleanup(mcp);

  return 0;
}