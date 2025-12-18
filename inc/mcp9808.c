
#include "mcp9808.h"
#include "i2c_simple.h"

// Lit la température du MCP9808 via SMBus/I2C
float MCP9808_ReadTemp(void)
{
    uint8_t xdata temp_raw[2] = {0};
    float xdata temp_c = 0;
    uint8_t ret = 0;
    uint16_t xdata  t;
    // Lecture de 2 octets à partir du registre température
    ret = I2C_ReadRegister(MCP9808_ADDR, MCP9808_REG_TEMP, temp_raw, 2);
    if (ret == 0) {
        // Échec de la lecture I2C
        return 1; // Valeur d'erreur
    }
    // Conversion selon datasheet MCP9808
    // Les données arrivent en Big Endian (MSB first)
    t = ((uint16_t)temp_raw[0] << 8) | temp_raw[1];
    t &= 0x1FFF; // 13 bits utiles
    if (t & 0x1000) // négatif
        temp_c = ((int16_t)(t | 0xE000)) * 0.0625f;
    else
        temp_c = t * 0.0625f;
    return temp_c;
}

void MCP9808_Init(void)
{
    // Rien à faire si SMBus déjà initialisé globalement
}

// Fonction de diagnostic pour vérifier la communication avec le MCP9808
uint8_t MCP9808_DiagnosticRead(void)
{
    uint8_t xdata config_data[2] = {0};
    uint8_t xdata  device_id[2] = {0};
    uint8_t xdata temp_data[2] = {0};
    uint8_t xdata  ret;
    uint16_t xdata id;
    // Test 1: Lire le registre de configuration (0x01)
    ret = I2C_ReadRegister(MCP9808_ADDR, 0x01, config_data, 2);
    if (ret == 0) {
        return 1; // Échec lecture config
    }
    // Test 2: Lire le Device ID (0x07) - devrait retourner 0x0054
    ret = I2C_ReadRegister(MCP9808_ADDR, 0x07, device_id, 2);
    if (ret == 0) {
        return 2; // Échec lecture device ID
    }
    // Test 3: Vérifier que le Device ID est correct
    id = ((uint16_t)device_id[0] << 8) | device_id[1];
    if (id != 0x0054) {
        return 3; // Device ID incorrect
    }
    // Test 4: Lire la température
    ret = I2C_ReadRegister(MCP9808_ADDR, MCP9808_REG_TEMP, temp_data, 2);
    if (ret == 0) {
        return 4; // Échec lecture température
    }
    return 0; // Tout est OK
}
