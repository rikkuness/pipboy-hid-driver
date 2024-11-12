#ifndef MCP23017_H
#define MCP23017_H

#include <stdint.h>
#include <stdbool.h>

// Common register addresses
#define MCP_REG_IODIRA 0x00 // IO direction register for port A
#define MCP_REG_IODIRB 0x01 // IO direction register for port B
#define MCP_REG_GPPUA 0x0C  // Pull-up resistor register for port A
#define MCP_REG_GPPUB 0x0D  // Pull-up resistor register for port B
#define MCP_REG_GPIOA 0x12  // GPIO register for port A
#define MCP_REG_GPIOB 0x13  // GPIO register for port B

// Register values
#define MCP_ALL_INPUTS 0xFF  // Set all pins as inputs
#define MCP_ALL_PULLUPS 0xFF // Enable all pull-up resistors

#define MCP_BUFFER_SIZE 2

typedef struct
{
  int file;                        // File descriptor for I2C bus
  const char *i2c_bus;             // I2C bus path (e.g., "/dev/i2c-1")
  uint8_t address;                 // I2C address of the device
  uint8_t buffer[MCP_BUFFER_SIZE]; // Data buffer
} MCP23017;

// Initialize MCP23017 device
// i2c_bus: I2C bus path (e.g., "/dev/i2c-1")
// address: I2C address of the MCP23017 (e.g., 0x20-0x27)
// Returns: Pointer to MCP23017 structure or NULL on failure
MCP23017 *mcp23017_init(const char *i2c_bus, uint8_t address);

// Configure GPIO directions and pullups
// Returns: true on success, false on failure
bool mcp23017_configure(MCP23017 *dev);

// Read both GPIO banks
// bankA, bankB: Pointers to store the read values
// Returns: true on success, false on failure
bool mcp23017_read_ports(MCP23017 *dev, uint8_t *bankA, uint8_t *bankB);

// Write to a specific register
// Returns: true on success, false on failure
bool mcp23017_write_register(MCP23017 *dev, uint8_t reg, uint8_t value);

// Read from a specific register
// Returns: true on success, false on failure
bool mcp23017_read_register(MCP23017 *dev, uint8_t reg, uint8_t *value);

// Clean up and free resources
void mcp23017_cleanup(MCP23017 *dev);

// Helper function to check pin state
bool mcp23017_pin_state(uint8_t bank, int pin);

#endif // MCP23017_H