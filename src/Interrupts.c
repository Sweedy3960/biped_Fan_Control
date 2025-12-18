//=========================================================
// src/Interrupts.c: Interrupt handlers for temperature controlled fan
//=========================================================

#include <SI_EFM8BB1_Register_Enums.h>
#include "i2c_simple.h"
//-----------------------------------------------------------------------------
// Global Constants
//-----------------------------------------------------------------------------
#define SAMPLING_NUMBER              256 // Number of samples per calculation
#define TRUE                         1
#define FALSE                        0
// SMBus Buffer Size
#define  SMB_BUFF_SIZE            0x08 // Defines the maximum number of bytes
                                       // that can be sent or received in a
                                       // single transfer

// Status vector - top 4 bits only
#define  SMB_MTSTA                0xE0 // (MT) start transmitted
#define  SMB_MTDB                 0xC0 // (MT) data byte transmitted
#define  SMB_MRDB                 0x80 // (MR) data byte received
//-----------------------------------------------------------------------------
// Global Variables (extern from main)
//-----------------------------------------------------------------------------
extern uint32_t ADC_SUM;
extern bool CONV_COMPLETE;
extern bool temp_reading_ready;
extern volatile unsigned char SMB_READ_LEN;
//-----------------------------------------------------------------------------
// Timer variables
//-----------------------------------------------------------------------------
volatile uint16_t timer_1sec_count = 0;

//-----------------------------------------------------------------------------
// ADC0EOC_ISR
//-----------------------------------------------------------------------------
// ADC End of Conversion interrupt
// Averages 256 samples then sets conversion complete flag
//-----------------------------------------------------------------------------
SI_INTERRUPT(ADC0EOC_ISR, ADC0EOC_IRQn)
  {
    static uint32_t accumulator = 0;         // Accumulator for averaging
    static uint16_t measurements = SAMPLING_NUMBER;// Measurement counter

    ADC0CN0_ADINT = 0;// Clear ADC0 conversion complete flag

    // Check if we have obtained the necessary number of samples
    if(measurements == 0)
      {
        ADC_SUM = accumulator;              // Copy total into ADC_SUM
        measurements = SAMPLING_NUMBER;// Reset counter
        accumulator = 0;// Reset accumulator
        CONV_COMPLETE = TRUE;// Set result ready flag
      }
    else
      {
        accumulator += ADC0 >> 6;        // Add sample, shifting out unused bits
        measurements--;
      }
  }

//-----------------------------------------------------------------------------
// TIMER0_ISR
//-----------------------------------------------------------------------------
// Timer 0 interrupt - used for 1 second timing
// Called every ~4ms, counts to 250 for 1 second interval
//-----------------------------------------------------------------------------
SI_INTERRUPT(TIMER0_ISR, TIMER0_IRQn)
  {
    // Clear Timer0 interrupt flag
    TCON_TF0 = 0;

    // Increment counter
    timer_1sec_count++;

    // Check if 1 second has elapsed (250 * 4ms = 1000ms)
    if (timer_1sec_count >= 250)
      {
        timer_1sec_count = 0;
        temp_reading_ready = TRUE;          // Signal time to read temperature ONLY once per second
      }
  }

//-----------------------------------------------------------------------------
// End Of File
//-----------------------------------------------------------------------------
//-----------------------------------------------------------------------------
// TIMER1_ISR
//-----------------------------------------------------------------------------
//
// TIMER1 ISR Content goes here. Remember to clear flag bits:
// TCON::TF1 (Timer 1 Overflow Flag)
//
//-----------------------------------------------------------------------------
SI_INTERRUPT (TIMER1_ISR, TIMER1_IRQn)
  {

  }
//-----------------------------------------------------------------------------
// ADC0EOC_ISR
//-----------------------------------------------------------------------------
//
// ADC0EOC ISR Content goes here. Remember to clear flag bits:
// ADC0CN0::ADINT (Conversion Complete Interrupt Flag)
//
//-----------------------------------------------------------------------------

//-----------------------------------------------------------------------------
// SMBUS0_ISR
//-----------------------------------------------------------------------------
//
// SMBUS0 ISR Content goes here. Remember to clear flag bits:
// SMB0CN::SI (SMBus Interrupt Flag)
//
//
// SMBus ISR state machine
// - Master only implementation - no slave or arbitration states defined
// - All incoming data is written starting at the global pointer <pSMB_DATA_IN>
// - All outgoing data is read from the global pointer <pSMB_DATA_OUT>
//
//-----------------------------------------------------------------------------
SI_INTERRUPT(SMBUS0_ISR, SMBUS0_IRQn)
{
  static unsigned char FAIL = 0;      // Used by the ISR to flag failed transfers
  static unsigned char i;              // Used by the ISR to count the number of data bytes sent or received
  static unsigned char SEND_START = 0; // Send a start

  switch (SMB0CN0 & 0xF0)// Status vector
  {
    // Master Transmitter/Receiver: START condition transmitted.
    case SMB_MTSTA:
    SMB0DAT = TARGET;// Load address of the target slave
    SMB0DAT &= 0xFE;// Clear the LSB of the address for the
            // R/W bit
    SMB0DAT |= (unsigned char) SMB_RW;// Load R/W bit
    SMB0CN0_STA = 0;// Manually clear START bit
    i = 0;// Reset data byte counter
    break;

    // Master Transmitter: Data byte (or Slave Address) transmitted
    case SMB_MTDB:
    if (SMB0CN0_ACK)// Slave Address or Data Byte
    {                             // Acknowledged?
      if (SEND_START)
      {
        SMB0CN0_STA = 1;
        SEND_START = 0;
        break;
      }
      if(SMB_SENDWORDADDR)       // Are we sending the word address?
      {
        SMB_SENDWORDADDR = 0;   // Clear flag
        SMB0DAT = WORD_ADDR;// Send word address

        if (SMB_RANDOMREAD)
        {
          SEND_START = 1; // Send a START after the next SMB0CN_ACK cycle
          SMB_RW = I2C_READ; // Utiliser la constante correcte
        }

        break;
      }

      if (SMB_RW == I2C_WRITE)         // Is this transfer a WRITE?
      {

        if (i < SMB_DATA_LEN)   // Is there data to send?
        {
          // send data byte
          SMB0DAT = *pSMB_DATA_OUT;

          // increment data out pointer
          pSMB_DATA_OUT++;

          // increment number of bytes sent
          i++;
        }
        else
        {
          SMB0CN0_STO = 1;       // Set SMB0CN_STO to terminte transfer
          SMB_BUSY = 0;// Clear software busy flag
        }
      }
      else {}                    // If this transfer is a READ,
                     // then take no action. Slave
                     // address was transmitted. A
                     // separate 'case' is defined
                     // for data byte recieved.
    }
    else                          // If slave NACK,
    {
      if(SMB_ACKPOLL)
      {
        SMB0CN0_STA = 1;                // Restart transfer
      }
      else
      {
        FAIL = 1;               // Indicate failed transfer
      }                          // and handle at end of ISR
    }
    break;

    // Master Receiver: byte received
    case SMB_MRDB:
    if ( i < SMB_DATA_LEN )// Is there any data remaining?
    {
      *pSMB_DATA_IN = SMB0DAT;   // Store received byte
      pSMB_DATA_IN++;// Increment data in pointer
      i++;// Increment number of bytes received
      SMB0CN0_ACK = 1;// Set SMB0CN_ACK bit (may be cleared later
      // in the code)

    }

    if (i == SMB_DATA_LEN)        // This is the last byte
    {
      SMB_BUSY = 0;              // Free SMBus interface
      SMB0CN0_ACK = 0;// Send NACK to indicate last byte
      // of this transfer
      SMB0CN0_STO = 1;// Send STOP to terminate transfer
    }

    break;

    default:
    FAIL = 1;                     // Indicate failed transfer
                    // and handle at end of ISR
    break;
  }

  if (FAIL)                           // If the transfer failed,
  {
    SMB0CF &= ~0x80;                 // Reset communication
    SMB0CF |= 0x80;
    SMB0CN0_STA = 0;
    SMB0CN0_STO = 0;
    SMB0CN0_ACK = 0;

    SMB_BUSY = 0;// Free SMBus

    FAIL = 0;
  }

  SMB0CN0_SI = 0;                             // Clear interrupt flag
}
