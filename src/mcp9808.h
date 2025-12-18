#ifndef MCP9808_H
#define MCP9808_H

#include <SI_EFM8BB1_Register_Enums.h>
#include <stdint.h>

// Adresse I2C du MCP9808 (7 bits, 0x18 par défaut)
#define MCP9808_ADDR 0x18

// Registres du MCP9808
#define MCP9808_REG_TEMP 0x05

// Lit la température en degrés Celsius
float MCP9808_ReadTemp(void);

uint8_t MCP9808_DiagnosticRead(void);
#endif // MCP9808_H
