// mcp23017.c
#include "mcp23017.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>

MCP23017 *mcp23017_init(const char *i2c_bus, uint8_t address)
{
  MCP23017 *dev = malloc(sizeof(MCP23017));
  if (!dev)
  {
    fprintf(stderr, "Failed to allocate memory for MCP23017\n");
    return NULL;
  }

  dev->i2c_bus = i2c_bus;
  dev->address = address;

  // Open I2C bus
  dev->file = open(i2c_bus, O_RDWR);
  if (dev->file < 0)
  {
    fprintf(stderr, "Failed to open I2C bus %s\n", i2c_bus);
    free(dev);
    return NULL;
  }

  // Test communication with device
  if (ioctl(dev->file, I2C_SLAVE, dev->address) < 0)
  {
    fprintf(stderr, "Failed to communicate with MCP23017 at address 0x%02X\n", address);
    close(dev->file);
    free(dev);
    return NULL;
  }

  return dev;
}

bool mcp23017_write_register(MCP23017 *dev, uint8_t reg, uint8_t value)
{
  if (ioctl(dev->file, I2C_SLAVE, dev->address) < 0)
  {
    return false;
  }

  dev->buffer[0] = reg;
  dev->buffer[1] = value;
  return write(dev->file, dev->buffer, 2) == 2;
}

bool mcp23017_read_register(MCP23017 *dev, uint8_t reg, uint8_t *value)
{
  if (ioctl(dev->file, I2C_SLAVE, dev->address) < 0)
  {
    return false;
  }

  dev->buffer[0] = reg;
  if (write(dev->file, dev->buffer, 1) != 1)
  {
    return false;
  }

  if (read(dev->file, value, 1) != 1)
  {
    return false;
  }

  return true;
}

bool mcp23017_configure(MCP23017 *dev)
{
  // Configure all pins as inputs with pull-ups
  if (!mcp23017_write_register(dev, MCP_REG_IODIRA, MCP_ALL_INPUTS) ||
      !mcp23017_write_register(dev, MCP_REG_IODIRB, MCP_ALL_INPUTS) ||
      !mcp23017_write_register(dev, MCP_REG_GPPUA, MCP_ALL_PULLUPS) ||
      !mcp23017_write_register(dev, MCP_REG_GPPUB, MCP_ALL_PULLUPS))
  {

    fprintf(stderr, "Failed to configure MCP23017 at address 0x%02X\n", dev->address);
    return false;
  }

  return true;
}

bool mcp23017_read_ports(MCP23017 *dev, uint8_t *bankA, uint8_t *bankB)
{
  uint8_t valueA, valueB;

  if (!mcp23017_read_register(dev, MCP_REG_GPIOA, &valueA) ||
      !mcp23017_read_register(dev, MCP_REG_GPIOB, &valueB))
  {
    return false;
  }

  *bankA = ~valueA; // Invert because inputs are active low
  *bankB = ~valueB;
  return true;
}

void mcp23017_cleanup(MCP23017 *dev)
{
  if (dev)
  {
    if (dev->file >= 0)
    {
      close(dev->file);
    }
    free(dev);
  }
}

bool mcp23017_pin_state(uint8_t bank, int pin)
{
  return (bank >> pin) & 1;
}