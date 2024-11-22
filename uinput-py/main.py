import time
import smbus2 as smbus
import uinput
from mcp23017 import *
from mcp_helpers import *
from rotary import RotaryEncoder

# Connect to address 0x20 on bus 11
MCP_ADDR = 0x27
mcp = MCP23017(MCP_ADDR, smbus.SMBus("/dev/i2c-11"))

# Everything is an input
mcp.set_all_input()

# Pull-ups on bankA and B
mcp.i2c.write_to(MCP_ADDR, GPPUA, HIGH)
mcp.i2c.write_to(MCP_ADDR, GPPUB, HIGH)

# Invert the polarity of all the pins, buttons pull pins down so return True when pressed
for pin in ALL_GPIO:
  if pin < 8:
    mcp.set_bit_enabled(IPOLA, pin, True)
  else:
    mcp.set_bit_enabled(IPOLB, pin, True)

ALL_KEYS = [
  uinput.KEY_F1, uinput.KEY_F2, uinput.KEY_F3, uinput.KEY_F4, uinput.KEY_F5,
  uinput.KEY_UP, uinput.KEY_DOWN,
  uinput.KEY_LEFT, uinput.KEY_RIGHT
]

# Map all MCP pins to keyboard keys
KEYMAPS = {
  GPA0: uinput.KEY_F1,
  GPA1: uinput.KEY_F2,
  GPA2: uinput.KEY_F3,
  GPA3: uinput.KEY_F4,
  GPA4: uinput.KEY_F5,
}

# Rotary encoders
ENCODERS = [
  RotaryEncoder(GPA5, GPA6, uinput.KEY_LEFT, uinput.KEY_RIGHT, rotations_per_click=2),
  RotaryEncoder(GPB5, GPB6, uinput.KEY_UP, uinput.KEY_DOWN, rotations_per_click=1)
]

# Create the input device
with uinput.Device(ALL_KEYS) as device:
  lastState = [0, 0] # Default state of zeros on all pins

  while True:
    # Read both banks from the MCP23017
    state = mcp.digital_read_all()

    # print(f"{state[0]:08b}\t{state[1]:08b}")

    # Process all rotary encoders
    for encoder in ENCODERS:
      encoder.process(state, device)

    # For all the pins and values, check if the pin is in the keymaps    
    for pin, value in read_all_pins(state).items():
      if pin in KEYMAPS:        
        # Did the state change? Check the lastState to see if 'value' is different
        pin_state_changed = value is not read_specific_pin(lastState, pin)

        # If the pin did change, and it went high...
        if pin_state_changed and value is HIGH:
          print(f"Event: {pin=} {KEYMAPS[pin]}")
          device.emit_click(KEYMAPS[pin])

    # Store the state for the next loop
    lastState = state

    # A brief pause
    time.sleep(.03)
  