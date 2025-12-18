//-----------------------------------------------------------------------------
// PCA0_8Bit_PWM_Output.c
//-----------------------------------------------------------------------------
// Copyright 2014 Silicon Laboratories, Inc.
// http://developer.silabs.com/legal/version/v11/Silicon_Labs_Software_License_Agreement.txt
//
// Program Description:
//
// This program sends a PWM waveform out of an I/O pin, using the PCA's
// 8-bit PWM Output Mode.  The duty cycle of the waveform is modified
// periodically within the main loop.
//
// In this example, PCA Module 0 is used to generate the waveform, and the
// crossbar is configured to send the CEX0 pin out on P1.4.
//
// The frequency of the PWM signal generated at the CEX0 pin is equal to the
// PCA main timebase frequency divided by 256.
//
// The PCA time base in this example is configured to use SYSCLK, and SYSCLK
// is set up to use the internal oscillator running at 24.5 MHz.  Therefore,
// the frequency of the PWM signal will be 24.5 MHz / 256 = 95.7 kHz.
// Using different PCA clock sources or a different processor clock will
// result in a different frequency for the PWM signal.
//
//    -------------------------------------------------------------------------
//    How "8-Bit PWM Mode" Works:
//
//       The PCA's 8-bit PWM Mode works by setting an output pin low every
//    time the main PCA counter low byte (PCA0L) overflows, and then setting
//    the pin high whenever a specific match condition is met.
//
//    Upon a PCA0L overflow (PCA0L incrementing from 0xFF to 0x00), two things
//    happen:
//
//    1) The CEXn pin will be set low.
//    2) The contents of the PCA0CPHn register for the module are copied into
//       the PCA0CPLn register for the module.
//
//    When the PCA0L register increments and matches the PCA0CPLn register for
//    the selected module, the CEXn pin will be set high, except when the
//    ECOMn bit in PCA0CPMn is cleared to '0'.  By varying the value of the
//    PCA0CPHn register, the duty cycle of the waveform can also be varied.
//
//    When ECOMn = '1', the duty cycle of the PWM waveform is:
//
//       8-bit PWM Duty Cycle = (256 - PCA0CPLn) / 256
//
//    To set the duty cycle to 100%, a value of 0x00 should be loaded into the
//    PCA0CPHn register for the module being used (with ECOMn set to '1').
//    When the value of PCA0CPLn is equal to 0x00, the pin will never be
//    set low.
//
//    To set the duty cycle to 0%, the ECOMn bit in the PCA0CPMn register
//    should be cleared to 0.  This prevents the PCA0CPLn match from occurring,
//    which results in the pin never being set high.
//    -------------------------------------------------------------------------
//
//-----------------------------------------------------------------------------
//
// How To Test:
//
// 1) Connect the EFM8BB1 LCK board to a PC using a micro USB cable.
// 2) Compile and download code to the EFM8BB1 LCK board.
//    In Simplicity Studio IDE, select Run -> Debug from the menu bar,
//    click the Debug button in the quick menu, or press F11.
// 3) Run the code.
//    In Simplicity Studio IDE, select Run -> Resume from the menu bar,
//    click the Resume button in the quick menu, or press F8.
// 4) Connect an oscilloscope to P1.4.
// 5) Verify that the duty cycle of the waveform varies smoothly between
//    minimum and maximum values.
//
//
//
// Target:         EFM8BB1
// Tool chain:     Simplicity Studio / Keil C51 9.51
// Command Line:   None
//
// Release 1.0 (BL)
//    - Initial Release
//    - 13 JAN 2015
//

//-----------------------------------------------------------------------------
// Includes
//-----------------------------------------------------------------------------

#include "bsp.h"
#include "InitDevice.h"
#include "pca_0.h"
#include "mcp9808.h"
#include "i2c_simple.h"
#include <stdio.h>
#include <SI_EFM8BB1_Register_Enums.h>
#include <stdint.h>
#include <stdbool.h>


uint32_t ADC_SUM = 0;
bool CONV_COMPLETE = 0;
bool temp_reading_ready = 0;

//-----------------------------------------------------------------------------
// SiLabs_Startup() Routine
// ----------------------------------------------------------------------------
// This function is called immediately after reset, before the initialization
// code is run in SILABS_STARTUP.A51 (which runs before main() ). This is a
// useful place to disable the watchdog timer, which is enable by default
// and may trigger before main() in some instances.
//-----------------------------------------------------------------------------
void SiLabs_Startup (void)
{
  // Disable the watchdog here
}
 
//-----------------------------------------------------------------------------
// main() Routine
//-----------------------------------------------------------------------------

void main(void)
{
  uint16_t delay_count;
  float temp_i2c = 0;
  uint8_t duty_cycle = 0xF9;
  uint8_t found_addresses[8] = {0};


  enter_DefaultMode_from_RESET();

  // Initialisation SMBus/I2C et interruptions (identique à TempControlledFan.c)
  EIE1 |= 0x02;      // Active l'interruption SMBus
  SMB0CF |= 0x80;    // Active le contrôleur SMBus/I2C

  // Scan du bus I2C pour détecter les périphériques présents (comme dans la référence)
  I2C_ScanDevices(found_addresses, 8);

  // Initialisation Timer0 pour 1Hz (identique à TempControlledFan.c)
  TMOD &= ~0x0F;     // Timer0 en mode 1 (16 bits)
  TMOD |= 0x01;
  CKCON0 &= ~0x08;   // Timer0 clock = SYSCLK/12 (identique à TempControlledFan.c)
  TH0 = 0x3C;        // Valeur de reload pour 1s à 24.5MHz/12
  TL0 = 0xB0;
  TCON_TR0 = 1;      // Démarre Timer0
  IE_ET0  = 1;       // Active interruption Timer0
  IE_EA   = 1;       // Active interruptions globales

  while (1)
  {
    if (temp_reading_ready)
    {
      temp_reading_ready = 0;
      // Reset SMBus/I2C avant chaque lecture (comme TempControlledFan.c)
      SMB0CF &= ~0x80;
      SMB0CF |= 0x80;
      // Lecture température I2C (MCP9808)
      temp_i2c = MCP9808_ReadTemp();
      printf("Température I2C = %.2f C\r\n", temp_i2c);

      // PWM : duty cycle dépend de la température (exemple simple)
      if (temp_i2c < 20.0f) {
        duty_cycle = 0xF0;
      } else if (temp_i2c > 40.0f) {
        duty_cycle = 0x10;
      } else {
        duty_cycle = 0xF0 - (uint8_t)((temp_i2c - 20.0f) * (0xE0 / 20.0f));
      }

      if ((PCA0CPM0 & PCA0CPM0_ECOM__BMASK) == PCA0CPM0_ECOM__DISABLED)
      {
        PCA0CPM0 |= PCA0CPM0_ECOM__ENABLED;   // Set ECOM0 if it is '0'
      }
      if ((PCA0CPM1 & PCA0CPM1_ECOM__BMASK) == PCA0CPM1_ECOM__DISABLED)
      {
        PCA0CPM1 |= PCA0CPM1_ECOM__ENABLED;   // Set ECOM1 if it is '0'
      }
      PCA0_writeChannel(PCA0_CHAN0, duty_cycle << 8);
      PCA0_writeChannel(PCA0_CHAN1, duty_cycle << 8);
    }
    // Laisser tourner la boucle, tout est déclenché par l'interruption timer
  }
}

//-----------------------------------------------------------------------------
// End Of File
//-----------------------------------------------------------------------------
