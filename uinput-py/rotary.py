from uinput import Device
from mcp23017 import *
from mcp_helpers import *

# State transition table: [new_state][old_state] = direction
# 0 = no turn, 1 = clockwise, -1 = counter-clockwise
TRANSITIONS =  [
    [0, -1, 1, 0],
    [1, 0, 0, -1],
    [-1, 0, 0, 1],
    [0, 1, -1, 0]
]

class RotaryEncoder:
    """
    A simple class to detect rotary encoder direction based on pin states.
    Uses the state transition table method for reliable detection.
    """
    
    def __init__(self, A, B, A_key, B_key, rotations_per_click = 1):
        self.A = A
        self.B = B

        self.A_key = A_key
        self.B_key = B_key

        # Previous state of the two pins (A and B)
        self.last_state = 0

        # Track how many rotations in a direction
        self.count = 0

        # How many rotations before we emit an event
        self.rotations_per_click = rotations_per_click
       
    def process(self, state: list, device: Device):
        """
        state: should be a list of two lists, a list per MCP bank
        device: unpit device to input events out of
        """

        # Read states of each pin
        pin_a = read_specific_pin(state, self.A) == LOW
        pin_b = read_specific_pin(state, self.B) == LOW
    
        # Convert the two pins into a single state number (0-3)
        new_state = (pin_a << 1) | pin_b
        
        # Get direction from transition table
        direction = TRANSITIONS[new_state][self.last_state]

        self.count+=direction

        if self.count > self.rotations_per_click:
            device.emit_click(self.A_key)
            self.count = 0
        elif self.count < -self.rotations_per_click:
            device.emit_click(self.B_key)
            self.count = 0
        
        # Update last state
        self.last_state = new_state
        
        return direction
