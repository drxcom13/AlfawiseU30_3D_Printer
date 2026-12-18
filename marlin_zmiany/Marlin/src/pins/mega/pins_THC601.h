/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */
#pragma once

/**
 * THC601 V1.1 (Alfawise U30 / TronHoo T300) - ATmega2560 16 MHz
 * Piny odczytane z oryginalnego firmware "Marlin T300 V1.2".
 */

#include "env_validate.h"

#ifndef BOARD_INFO_NAME
  #define BOARD_INFO_NAME "THC601 V1.1"
#endif

//
// Limit Switches (+ filament runout)
//
#define X_MIN_PIN                             64  // PK2
#define Y_MIN_PIN                             31  // PC6
#define Z_MIN_PIN                             68  // PK6

#ifndef FIL_RUNOUT_PIN
  #define FIL_RUNOUT_PIN                      63  // PK1
#endif

//
// Steppers
//
#define X_STEP_PIN                            58  // PF4
#define X_DIR_PIN                             57  // PF3
#define X_ENABLE_PIN                          56  // PF2

#define Y_STEP_PIN                            33  // PC4
#define Y_DIR_PIN                             34  // PC3
#define Y_ENABLE_PIN                          32  // PC5

#define Z_STEP_PIN                            60  // PF6
#define Z_DIR_PIN                             61  // PF7
#define Z_ENABLE_PIN                          59  // PF5

#define E0_STEP_PIN                            2  // PE4
#define E0_DIR_PIN                             5  // PE3
#define E0_ENABLE_PIN                          3  // PE5

//
// Temperature Sensors (analog input numbers)
//
#define TEMP_0_PIN                             8  // A8  / PK0
#define TEMP_BED_PIN                          15  // A15 / PK7

//
// Heaters / Fans
//
#define HEATER_0_PIN                           6  // PH3
#define HEATER_BED_PIN                         4  // PG5
#ifndef FAN0_PIN
  #define FAN0_PIN                            12  // PB6
#endif

//
// SD Card (hardware SPI)
//
#define SD_SS_PIN                             53
#define SD_DETECT_PIN                         -1

//
// Niepewne - do weryfikacji na plycie:
//
//#define POWER_LOSS_PIN                       7  // PH4 - wejscie z pull-upem czytane przy starcie
//#define PS_ON_PIN                           55  // PF1 - na liscie chronionych pinow oryginalu
