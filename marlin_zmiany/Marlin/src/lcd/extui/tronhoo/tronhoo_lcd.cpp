/**
 * Marlin 3D Printer Firmware
 * Copyright (c) 2020 MarlinFirmware [https://github.com/MarlinFirmware/Marlin]
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 */

/**
 * TronHoo / Alfawise U30 (board THC601) DWIN DGUS II touch screen.
 *
 * The screen keeps its original TronHoo DGUS project. This module speaks the
 * protocol of the original "Marlin T300 V1.2" firmware, reconstructed from a
 * disassembly of that firmware and a capture of the serial line:
 *
 *   board -> screen : 5A A5 len 82 VPhi VPlo data...   (write VP, screen answers 4F 4B)
 *   screen -> board : 5A A5 06 83 VPhi VPlo 01 00 key  (button press)
 *
 * See marlin_wsad/PROTOKOL_EKRANU.md for the VP map.
 */

#include "../../../inc/MarlinConfigPre.h"

#if ALL(TRONHOO_DGUS_LCD, EXTENSIBLE_UI)

#include "../ui_api.h"
#include "../../../inc/MarlinConfig.h"
#if ENABLED(PRINTCOUNTER)
  #include "../../../module/printcounter.h"
#endif

namespace ExtUI {

  // ---------------------------------------------------------------------------
  // Pages of the original screen project
  // ---------------------------------------------------------------------------
  enum : uint8_t {
    PG_MAIN = 0, PG_MOVE = 1, PG_FILES = 2, PG_FILAMENT = 3, PG_TEMP = 4,
    PG_RECOVERY = 5, PG_SETTINGS = 6, PG_LEVEL = 7, PG_PRINT = 8, PG_STATS = 9,
    PG_STOP_CONFIRM = 10, PG_NO_FILAMENT = 11, PG_PRINT_CONFIRM = 12,
    PG_FINISHED = 13, PG_ADJUST = 14
  };

  // Button VPs (screen -> board)
  enum : uint16_t {
    KEY_MAIN = 0x1100, KEY_MOVE = 0x1140, KEY_TEMP = 0x1180, KEY_SETTINGS = 0x11B0,
    KEY_LEVEL = 0x1200, KEY_FILAMENT = 0x1240, KEY_ABOUT = 0x1280, KEY_FILES = 0x1300,
    KEY_PRINT_CONFIRM = 0x1400, KEY_STOP_CONFIRM = 0x1440, KEY_PAUSE_MENU = 0x1480,
    KEY_14B0 = 0x14B0, KEY_PRINTING = 0x1500, KEY_ADJUST = 0x1600, KEY_RECOVERY = 0x1700
  };

  // Data VPs (board -> screen)
  enum : uint16_t {
    VP_PAGE = 0x0084, VP_POS = 0x1150, VP_TEMP = 0x1190, VP_FILAMENT = 0x1250,
    VP_FILE_PAGE = 0x1310, VP_FILE0 = 0x1320, VP_FILE_STRIDE = 0x30,
    VP_PRINT_TEMP = 0x1510, VP_PRINT_FAN = 0x1514, VP_PRINT_MINSEC = 0x1517,
    VP_PRINT_TIME = 0x1540, VP_PRINT_STATUS = 0x1580, VP_PRINT_FILE = 0x15C0,
    VP_ADJUST = 0x1620, VP_PROGRESS_BAR = 0x1700, VP_PAUSE_ICON = 0x2000,
    VP_STATS = 0x12D0,
    // About page text fields (found by probing, 2026-12-13); 0x12B0 = screen firmware, left to the screen
    VP_ABOUT_MODEL = 0x1290, VP_ABOUT_SIZE = 0x12A0, VP_ABOUT_BOARD_FW = 0x12C0, ABOUT_WIDTH = 30
  };

  static constexpr uint8_t TEXT_WIDTH = 25;
  static constexpr uint8_t FILES_PER_PAGE = 4;

  static uint8_t  cur_page = PG_MAIN;
  static uint8_t  move_step = 10;          // 100 / 10 / 1  ->  10 / 1 / 0.1 mm
  static uint8_t  temp_step = 10;          // 1 or 10
  static uint8_t  filament_mode = 0;       // 0 off, 1 load, 2 unload
  static uint16_t file_offset = 0;
  static uint8_t  file_sel = 0;            // 1..4, 0 = none
  static char     print_name[TEXT_WIDTH + 1] = "";
  static millis_t next_refresh = 0;

  // ---------------------------------------------------------------------------
  // Transmit
  // ---------------------------------------------------------------------------
  static void tx(const uint8_t b) { LCD_SERIAL.write(b); }

  static void txHeader(const uint8_t len, const uint16_t vp) {
    tx(0x5A); tx(0xA5); tx(len); tx(0x82); tx(vp >> 8); tx(vp & 0xFF);
  }

  static void writeWords(const uint16_t vp, const int16_t *w, const uint8_t n) {
    txHeader(3 + 2 * n, vp);
    for (uint8_t i = 0; i < n; ++i) { tx(uint16_t(w[i]) >> 8); tx(uint16_t(w[i]) & 0xFF); }
  }

  static void writeWord(const uint16_t vp, const int16_t w) { writeWords(vp, &w, 1); }

  // Write text padded with spaces to 'width' characters (25 for names/status,
  // exact length for short fields such as the print time "hh:mm").
  static void writeText(const uint16_t vp, const char *s, const uint8_t width=TEXT_WIDTH) {
    txHeader(3 + width, vp);
    const size_t len = s ? strlen(s) : 0;
    for (uint8_t i = 0; i < width; ++i) tx(i < len ? s[i] : ' ');
  }

  static void writeText_P(const uint16_t vp, PGM_P s, const uint8_t width=TEXT_WIDTH) {
    char buf[32];
    const uint8_t n = width < sizeof(buf) - 1 ? width : sizeof(buf) - 1;
    strncpy_P(buf, s, n); buf[n] = '\0';
    writeText(vp, buf, width);
  }

  static int16_t temp(const heater_t h)   { return int16_t(getActualTemp_celsius(h)); }
  static int16_t target(const heater_t h) { return int16_t(getTargetTemp_celsius(h)); }
  static int16_t fan255() { return int16_t((getTargetFan_percent(FAN0) * 255 + 50) / 100); }

  // ---------------------------------------------------------------------------
  // Page content
  // ---------------------------------------------------------------------------
  static void sendPosition() {
    const int16_t w[] = {
      int16_t(getAxisPosition_mm(X) * 10), int16_t(getAxisPosition_mm(Y) * 10),
      int16_t(getAxisPosition_mm(Z) * 10), int16_t(move_step)
    };
    writeWords(VP_POS, w, COUNT(w));
  }

  static void sendTemps() {
    const int16_t w[] = { temp(H0), target(H0), temp(BED), target(BED), int16_t(temp_step) };
    writeWords(VP_TEMP, w, COUNT(w));
  }

  static void sendFilament() {
    const int16_t w[] = { temp(H0), target(H0), int16_t(temp_step) };
    writeWords(VP_FILAMENT, w, COUNT(w));
  }

  static void sendAdjust() {
    const int16_t w[] = { temp(H0), target(H0), temp(BED), target(BED), fan255(),
                          int16_t(getFeedrate_percent()), int16_t(temp_step) };
    writeWords(VP_ADJUST, w, COUNT(w));
  }

  static void sendFileList() {
    #if HAS_MEDIA
      FileList files;
      const uint16_t count = isMediaMounted() ? files.count() : 0;
      const int16_t pg[] = { int16_t(file_offset / FILES_PER_PAGE + 1),
                             int16_t((count + FILES_PER_PAGE - 1) / FILES_PER_PAGE) };
      writeWords(VP_FILE_PAGE, pg, COUNT(pg));
      for (uint8_t i = 0; i < FILES_PER_PAGE; ++i) {
        const uint16_t vp = VP_FILE0 + i * VP_FILE_STRIDE;
        if (file_offset + i < count && files.seek(file_offset + i))
          writeText(vp, files.filename());
        else
          writeText(vp, "");
        // Text colour of the entry (SP pointer): highlight the selected one
        writeWord(0x8003 + ((i + 1) << 8), file_sel == i + 1 ? int16_t(0xF800) : int16_t(0xFFFF));
      }
    #endif
  }

  static void sendPrintScreen() {
    const int16_t t[] = { temp(H0), target(H0), temp(BED), target(BED) };
    writeWords(VP_PRINT_TEMP, t, COUNT(t));
    const uint8_t pct = getProgress_percent();
    const int16_t f[] = { fan255(), int16_t(getAxisPosition_mm(Z) * 10), int16_t(pct) };
    writeWords(VP_PRINT_FAN, f, COUNT(f));        // 0x1514 fan, 0x1515 Z*10, 0x1516 progress %

    const uint32_t s = getProgress_seconds_elapsed();
    // Remaining time: M73 R from the slicer/host if given, else estimated from progress
    const uint32_t left_min = TERN(SHOW_REMAINING_TIME, getProgress_seconds_remaining(),
                                   pct ? (s * (100 - pct) / pct) : 0) / 60;
    const int16_t rem[] = { int16_t(left_min / 60), int16_t(left_min % 60) };
    writeWords(VP_PRINT_MINSEC, rem, COUNT(rem)); // 0x1517 remaining hours, 0x1518 minutes
    char buf[TEXT_WIDTH + 1];
    const uint16_t h = s / 3600, m = (s / 60) % 60;
    sprintf_P(buf, PSTR("%02u:%02u"), h, m);
    writeText(VP_PRINT_TIME, buf, 5);             // exactly "hh:mm" like the original

    writeText_P(VP_PRINT_STATUS, isPrintingPaused() ? PSTR("Pause print...") : PSTR("Printing...  "));
    writeText(VP_PRINT_FILE, print_name);
    writeWord(VP_PAUSE_ICON, isPrintingPaused() ? 0 : 1);

    // Progress bar: DGUS basic graphics, filled rectangle (21,229)-(x,251)
    // Never send a zero-width rectangle (x1 == x0 at 0 %): the DGUS screen may hang on it.
    const int16_t x1 = _MAX(int16_t(23), int16_t(21 + int16_t(pct) * 240 / 100));
    const int16_t bar[] = { 0x0004, 0x0001, 21, 229, x1, 251, int16_t(0x6DFF), int16_t(0xFF00) };
    writeWords(VP_PROGRESS_BAR, bar, COUNT(bar));
  }

  static void sendStats() {
    char buf[ABOUT_WIDTH + 1];
    writeText_P(VP_ABOUT_MODEL, PSTR(CUSTOM_MACHINE_NAME), ABOUT_WIDTH);
    sprintf_P(buf, PSTR("%d*%d*%dmm"), int(X_BED_SIZE), int(Y_BED_SIZE), int(Z_MAX_POS));
    writeText(VP_ABOUT_SIZE, buf, ABOUT_WIDTH);
    writeText_P(VP_ABOUT_BOARD_FW, PSTR("Marlin " SHORT_BUILD_VERSION), ABOUT_WIDTH);
    // "Total printing Time": accumulated print time (PRINTCOUNTER), else uptime
    const uint32_t s = TERN(PRINTCOUNTER, print_job_timer.getStats().printTime, millis() / 1000UL);
    sprintf_P(buf, PSTR("%luh %lum  "), (unsigned long)(s / 3600), (unsigned long)((s / 60) % 60));
    writeText(VP_STATS, buf, strlen(buf));
  }

  static void refreshPage() {
    switch (cur_page) {
      case PG_MOVE:     sendPosition(); break;
      case PG_FILAMENT: sendFilament(); break;
      case PG_TEMP:     sendTemps();    break;
      case PG_PRINT:    sendPrintScreen(); break;
      case PG_ADJUST:   sendAdjust();   break;
      default: break;
    }
  }

  static void gotoPage(const uint8_t p) {
    cur_page = p;
    txHeader(7, VP_PAGE); tx(0x5A); tx(0x01); tx(0x00); tx(p);
    switch (p) {
      case PG_FILES: sendFileList(); break;
      case PG_STATS: sendStats();    break;
      default:       refreshPage();  break;
    }
  }

  // ---------------------------------------------------------------------------
  // Helpers for buttons
  // ---------------------------------------------------------------------------
  static void setHotend(int16_t t) { setTargetTemp_celsius(constrain(t, 0, 260), H0); }
  static void setBed(int16_t t, const int16_t mx) { setTargetTemp_celsius(constrain(t, 0, mx), BED); }

  static bool idleForCommands() { return !isPrinting() && !commandsInQueue(); }

  static void jog(const char axis, const bool positive) {
    if (!idleForCommands()) return;
    static char cmd[40];
    const char *dist = move_step >= 100 ? "10" : move_step >= 10 ? "1" : "0.1";
    sprintf_P(cmd, PSTR("G91\nG0 F2000 %c%s%s\nG90"), axis, positive ? "" : "-", dist);
    injectCommands(cmd);
  }

  static void levelPoint(PGM_P xy) {
    if (!idleForCommands()) return;
    static char cmd[64];
    sprintf_P(cmd, PSTR("%sG1 F500 Z10\nG1 F2000 %S\nG1 F500 Z0"),
      isPositionKnown() ? "" : "G28\n", xy);
    injectCommands(cmd);
  }

  static bool hotEnoughToExtrude() {
    return target(H0) >= 170 && getActualTemp_celsius(H0) >= 170;
  }

  // ---------------------------------------------------------------------------
  // Buttons
  // ---------------------------------------------------------------------------
  static void handleKey(const uint16_t vp, const uint16_t key) {
    switch (vp) {

      case KEY_MAIN:
        switch (key) {
          case 1: gotoPage(PG_MOVE); break;
          case 2: file_offset = 0; file_sel = 0; gotoPage(PG_FILES); break;
          case 3: gotoPage(PG_FILAMENT); break;
          case 4: gotoPage(PG_TEMP); break;
          case 5: if (isPrinting()) gotoPage(PG_PRINT); break;
          case 6: gotoPage(PG_SETTINGS); break;
        }
        break;

      case KEY_MOVE:
        switch (key) {
          case 1:  gotoPage(PG_MAIN); break;
          case 2:  if (idleForCommands()) injectCommands_P(PSTR("G28 X")); break;
          case 3:  if (idleForCommands()) injectCommands_P(PSTR("G28 Y")); break;
          case 4:  if (idleForCommands()) injectCommands_P(PSTR("G28")); break;
          case 5:  if (idleForCommands()) injectCommands_P(PSTR("G28 Z")); break;
          case 6:  jog('X', false); break;
          case 7:  jog('X', true);  break;
          case 8:  jog('Y', true);  break;
          case 9:  jog('Y', false); break;
          case 10: jog('Z', true);  break;
          case 11: jog('Z', false); break;
          case 12: if (idleForCommands()) injectCommands_P(PSTR("M84")); break;
          case 13: move_step = move_step >= 100 ? 1 : move_step * 10; sendPosition(); break;
        }
        break;

      case KEY_TEMP:
        switch (key) {
          case 1: setHotend(target(H0) - temp_step); break;
          case 2: setHotend(target(H0) + temp_step); break;
          case 3: temp_step = temp_step == 10 ? 1 : 10; break;
          case 4: setBed(target(BED) - temp_step, 115); break;
          case 5: setBed(target(BED) + temp_step, 115); break;
          case 6: setHotend(200); setBed(60, 115); break;   // PLA
          case 7: setHotend(230); setBed(80, 115); break;   // ABS
          case 8: setHotend(210); setBed(50, 115); break;
          case 9: gotoPage(PG_MAIN); return;
        }
        sendTemps();
        break;

      case KEY_SETTINGS:
        switch (key) {
          case 1: gotoPage(PG_LEVEL); break;
          case 2: gotoPage(PG_STATS); break;
          case 3: gotoPage(PG_MAIN);  break;
        }
        break;

      case KEY_LEVEL:
        switch (key) {
          case 1: levelPoint(PSTR("X20 Y200"));  break;
          case 2: levelPoint(PSTR("X200 Y200")); break;
          case 3: levelPoint(PSTR("X200 Y20"));  break;
          case 4: levelPoint(PSTR("X20 Y20"));   break;
          case 5: levelPoint(PSTR("X110 Y110")); break;
          case 6: if (idleForCommands()) injectCommands_P(PSTR("M84 XY")); break;
          case 7: gotoPage(PG_SETTINGS); break;
        }
        break;

      case KEY_FILAMENT:
        switch (key) {
          case 1: setHotend(target(H0) < 180 ? 180 : target(H0) + temp_step); break;
          case 2: if (hotEnoughToExtrude()) filament_mode = 1; break;
          case 3: temp_step = temp_step == 10 ? 1 : 10; break;
          case 4: setHotend(target(H0) < 180 ? 0 : target(H0) - temp_step); break;
          case 5: if (hotEnoughToExtrude()) filament_mode = 2; break;
          case 6: filament_mode = 0; break;
          case 7: filament_mode = 0; gotoPage(isPrinting() ? PG_PRINT : PG_MAIN); return;
        }
        sendFilament();
        break;

      case KEY_ABOUT:
        gotoPage(PG_SETTINGS);
        break;

      case KEY_FILES:
        switch (key) {
          case 1: case 2: case 3: case 4: file_sel = key; sendFileList(); break;
          case 5: if (file_offset >= FILES_PER_PAGE) { file_offset -= FILES_PER_PAGE; file_sel = 0; sendFileList(); } break;
          case 6:
            #if HAS_MEDIA
            { FileList files;
              if (file_offset + FILES_PER_PAGE < files.count()) { file_offset += FILES_PER_PAGE; file_sel = 0; sendFileList(); } }
            #endif
            break;
          case 7: if (file_sel) gotoPage(PG_PRINT_CONFIRM); break;
          case 8: gotoPage(PG_MAIN); break;
        }
        break;

      case KEY_PRINT_CONFIRM:
        if (key == 1) gotoPage(PG_FILES);
        else if (key == 2) {
          #if HAS_MEDIA
            FileList files;
            if (file_sel && files.seek(file_offset + file_sel - 1) && !files.isDir()) {
              strncpy(print_name, files.filename(), TEXT_WIDTH); print_name[TEXT_WIDTH] = '\0';
              printFile(files.shortFilename());
              gotoPage(PG_PRINT);
            }
          #endif
        }
        break;

      case KEY_STOP_CONFIRM:
        if (key == 1) gotoPage(PG_PRINT);
        else if (key == 2) { stopPrint(); gotoPage(PG_MAIN); }
        break;

      case KEY_PAUSE_MENU:   // page 11 "No filament, change?": 2 = Yes -> filament page, 1 = No -> print page
        if (key == 2) gotoPage(PG_FILAMENT);
        else if (key == 1) gotoPage(PG_PRINT);
        break;

      case KEY_14B0:         // page 13 "Finish job printing": OK -> file list
        file_offset = 0; file_sel = 0;
        gotoPage(PG_FILES);
        break;

      case KEY_PRINTING:
        switch (key) {
          case 1:
            if (awaitingUserConfirm()) setUserConfirmed();       // e.g. filament change: "continue"
            else if (isPrintingPaused()) resumePrint();
            else pausePrint();
            sendPrintScreen();
            break;
          case 2: gotoPage(PG_STOP_CONFIRM); break;
          case 3: gotoPage(PG_ADJUST); break;
        }
        break;

      case KEY_ADJUST:
        switch (key) {
          case 1:  setHotend(target(H0) + temp_step); break;
          case 2:  setHotend(target(H0) - temp_step); break;
          case 3:  setBed(target(BED) + temp_step, 100); break;
          case 4:  setBed(target(BED) - temp_step, 100); break;
          case 5:  setTargetFan_percent(constrain(fan255() + temp_step, 0, 255) * 100.0f / 255, FAN0); break;
          case 6:  setTargetFan_percent(constrain(fan255() - temp_step, 0, 255) * 100.0f / 255, FAN0); break;
          case 7:  setFeedrate_percent(constrain(int16_t(getFeedrate_percent()) + temp_step, 10, 999)); break;
          case 8:  setFeedrate_percent(constrain(int16_t(getFeedrate_percent()) - temp_step, 10, 999)); break;
          case 9:  temp_step = temp_step == 10 ? 1 : 10; break;
          case 10: gotoPage(PG_PRINT); return;
        }
        sendAdjust();
        break;

      case KEY_RECOVERY:   // power-loss recovery is not enabled: just leave the page
        gotoPage(PG_MAIN);
        break;
    }
  }

  // ---------------------------------------------------------------------------
  // Receive
  // ---------------------------------------------------------------------------
  static void pollSerial() {
    static uint8_t state = 0, len = 0, pos = 0, buf[16];
    while (LCD_SERIAL.available()) {
      const uint8_t c = LCD_SERIAL.read();
      switch (state) {
        case 0: if (c == 0x5A) state = 1; break;
        case 1: state = (c == 0xA5) ? 2 : (c == 0x5A ? 1 : 0); break;
        case 2:
          if (c == 0 || c > sizeof(buf)) { state = 0; break; }
          len = c; pos = 0; state = 3; break;
        case 3:
          buf[pos++] = c;
          if (pos == len) {
            state = 0;
            // 83 VPhi VPlo nwords dataHi dataLo
            if (buf[0] == 0x83 && len >= 6)
              handleKey((uint16_t(buf[1]) << 8) | buf[2], (uint16_t(buf[4]) << 8) | buf[5]);
          }
          break;
      }
    }
  }

  // ---------------------------------------------------------------------------
  // ExtUI events
  // ---------------------------------------------------------------------------
  void onStartup() {
    LCD_SERIAL.begin(LCD_BAUDRATE);
    gotoPage(PG_MAIN);
  }

  void onIdle() {
    pollSerial();

    if (filament_mode && !isMoving()) {
      if (hotEnoughToExtrude())
        setAxisPosition_mm(getAxisPosition_mm(E0) + (filament_mode == 1 ? 10 : -10), E0, filament_mode == 1 ? 5 : 10);
      else
        filament_mode = 0;
    }

    const millis_t ms = millis();
    if (ELAPSED(ms, next_refresh)) {
      next_refresh = ms + 1000;
      refreshPage();
    }
  }

  void onPrintTimerStarted() {
    if (!print_name[0]) strcpy_P(print_name, PSTR("USB"));
    if (cur_page != PG_PRINT && cur_page != PG_ADJUST) gotoPage(PG_PRINT);
  }
  void onPrintTimerPaused() { if (cur_page == PG_PRINT) sendPrintScreen(); }
  void onPrintTimerStopped() {}
  void onPrintDone() {
    print_name[0] = '\0';
    // Called only when an SD print completes normally (M1001); a stopped print does not get here.
    gotoPage(PG_FINISHED);
  }

  void onMediaMounted() { if (cur_page == PG_FILES) { file_offset = 0; file_sel = 0; sendFileList(); } }
  void onMediaRemoved() { if (cur_page == PG_FILES) { file_offset = 0; file_sel = 0; sendFileList(); } }

  // Runout is reported before M600 runs: show the "No filament" dialog (page 11).
  void onFilamentRunout(const extruder_t) { if (isPrinting()) gotoPage(PG_NO_FILAMENT); }

  void onPrinterKilled(FSTR_P const, FSTR_P const) {}

  // Protocol probing over USB:
  //   M117 VP12E0 TEXT  -> write "TEXT" to VP 0x12E0
  //   M117 PG9          -> switch the screen to page 9
  static int16_t parseHex4(const char *s) {
    int16_t v = 0;
    for (uint8_t i = 0; i < 4; ++i) {
      const char c = s[i];
      const int8_t d = (c >= '0' && c <= '9') ? c - '0' : (c >= 'A' && c <= 'F') ? c - 'A' + 10 : (c >= 'a' && c <= 'f') ? c - 'a' + 10 : -1;
      if (d < 0) return -1;
      v = (v << 4) | d;
    }
    return v;
  }
  void onStatusChanged(const char * const msg) {
    if (!msg) return;
    if (msg[0] == 'V' && msg[1] == 'P') {
      const int16_t vp = parseHex4(msg + 2);
      if (vp >= 0 && msg[6] == ' ') writeText(uint16_t(vp), msg + 7, strlen(msg + 7));
    }
    else if (msg[0] == 'P' && msg[1] == 'G' && msg[2] >= '0' && msg[2] <= '9')
      gotoPage(uint8_t(atoi(msg + 2)));
  }

  // Pause/filament-change prompts: show the print page; its pause/resume button confirms.
  // Keep the runout dialog / filament page open while M600 waits; otherwise show the print page.
  void onUserConfirmRequired(const char * const) {
    if (isPrinting() && cur_page != PG_NO_FILAMENT && cur_page != PG_FILAMENT) gotoPage(PG_PRINT);
  }

} // namespace ExtUI

#endif // TRONHOO_DGUS_LCD
