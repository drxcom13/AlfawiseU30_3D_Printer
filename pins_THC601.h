/**
 * Marlin 2.x - plyta THC601_V1.1 (Alfawise U30 / TronHoo T300), ATmega2560
 * Piny odczytane z oryginalnego firmware "Marlin T300 V1.2".
 * Uzycie: skopiuj do Marlin/src/pins/mega/ i dodaj wpis w pins.h
 * albo podmien zawartosc pliku wybranej plyty "custom".
 */
#pragma once

#define REQUIRE_MEGA2560
#include "env_validate.h"

#define BOARD_INFO_NAME "THC601 V1.1"

// Krancowki
#define X_STOP_PIN          64   // PK2
#define Y_STOP_PIN          31   // PC6
#define Z_STOP_PIN          68   // PK6
#define FIL_RUNOUT_PIN      63   // PK1

// Silniki
#define X_STEP_PIN          58   // PF4
#define X_DIR_PIN           57   // PF3
#define X_ENABLE_PIN        56   // PF2

#define Y_STEP_PIN          33   // PC4
#define Y_DIR_PIN           34   // PC3
#define Y_ENABLE_PIN        32   // PC5

#define Z_STEP_PIN          60   // PF6
#define Z_DIR_PIN           61   // PF7
#define Z_ENABLE_PIN        59   // PF5

#define E0_STEP_PIN          2   // PE4
#define E0_DIR_PIN           5   // PE3
#define E0_ENABLE_PIN        3   // PE5

// Temperatury (numery wejsc analogowych)
#define TEMP_0_PIN           8   // A8  / PK0
#define TEMP_BED_PIN        15   // A15 / PK7

// Grzalki i wentylator
#define HEATER_0_PIN         6   // PH3
#define HEATER_BED_PIN       4   // PG5
#ifndef FAN0_PIN
  #define FAN0_PIN          12   // PB6
#endif

// Karta SD (SPI sprzetowe)
#define SD_SS_PIN           53
#define SDSS                53

// Niepewne:
// #define POWER_LOSS_PIN    7   // PH4 - wejscie z pull-upem, do weryfikacji
// #define PS_ON_PIN        55   // PF1 - na liscie chronionych pinow oryginalu
