#ifndef I2C_SIMPLE_H
#define I2C_SIMPLE_H

#include <SI_EFM8BB1_Register_Enums.h>
#include <stdint.h>



#define I2C_WRITE 0x00
#define I2C_READ  0x01

// Définitions d'états SMBus pour compatibilité (à adapter selon vos headers)
#ifndef SMB_MTSTA
#define SMB_MTSTA 0xE0
#endif
#ifndef SMB_MTDB
#define SMB_MTDB 0xC0
#endif
#ifndef SMB_MRDB
#define SMB_MRDB 0x80
#endif
#ifndef READ
#define READ  1
#endif
#ifndef WRITE
#define WRITE 0
#endif


// Variables globales nécessaires au SMBus/I2C (compatibilité Keil C51)
extern volatile unsigned char SMB_BUSY;
extern volatile unsigned char SMB_RW;
extern volatile unsigned char SMB_SENDWORDADDR;
extern volatile unsigned char SMB_RANDOMREAD;
extern volatile unsigned char SMB_ACKPOLL;
extern unsigned char* pSMB_DATA_IN;
extern unsigned char* pSMB_DATA_OUT;
extern unsigned char SMB_DATA_LEN;
extern unsigned char WORD_ADDR;
extern unsigned char TARGET;


unsigned char I2C_ReadRegister(unsigned char addr, unsigned char reg,unsigned char* dataaaa,unsigned char len);

// Fonction de scan I2C
unsigned char I2C_ScanDevices(unsigned char *, unsigned char);

// Fonctions spécifiques au MCP9808
unsigned char MCP9808_TestDevice(unsigned char);
unsigned char MCP9808_Configure(unsigned char);
unsigned char I2C_ReadDirect(unsigned char addr, unsigned char *buffer, unsigned char len);


#endif // I2C_SIMPLE_H
