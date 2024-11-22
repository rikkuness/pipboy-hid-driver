from mcp23017 import HIGH, LOW

def read_all_pins(gpio_values):
    """
    Read all GPIO pins from an MCP23017 instance and return a pin-by-pin mapping
    
    :param mcp_instance: An instance of the MCP23017 class
    :return: Dictionary mapping GPIO pin names to their states
    """
    
    
    # Create a dictionary to store pin states
    pin_states = {}
    
    # Map GPIO A pins (GPA0-GPA7)
    for i in range(8):
        pin_states[i] = HIGH if (gpio_values[0] & (1 << i)) > 0 else LOW
    
    # Map GPIO B pins (GPB0-GPB7)
    for i in range(8):
        pin_states[i+8] = HIGH if (gpio_values[1] & (1 << i)) > 0 else LOW
    
    return pin_states

def read_specific_pin(gpio_values: list, gpio_pin):
    """
    Read a specific GPIO pin's state after a single read of all pins
    
    :param mcp_instance: An instance of the MCP23017 class
    :param gpio_pin: The GPIO pin to read (e.g., GPA3, GPB5)
    :return: HIGH or LOW state of the pin
    """
    
    
    if gpio_pin < 8:  # GPIOA pins
        return HIGH if (gpio_values[0] & (1 << gpio_pin)) > 0 else LOW
    else:  # GPIOB pins
        return HIGH if (gpio_values[1] & (1 << (gpio_pin - 8))) > 0 else LOW
    