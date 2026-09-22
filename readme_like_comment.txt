

// ============================================================
// ESP32 POCKET COMPUTER
// Prototype v2
// ============================================================
//
// HARDWARE
//
// OLED:
//   SDA = 21
//   SCL = 22
//
// RTC:
//   DS3231 on I2C
//
// SD:
//   CS   = 5
//   MOSI = 23
//   MISO = 19
//   SCK  = 18
//
// BUTTONS (no longer used for menu scrolling):
//   B1 = 16   -> SELECT (default)
//   B2 = 17   -> BACK   (default)
//
// JOYSTICK (analog, 2-axis):
//   X = GPIO34 (ADC1_CH6)
//   Y = GPIO35 (ADC1_CH7)
//
//   Pins 34/35 are ADC1 inputs, so they keep working even
//   while WiFi is active (ADC2 pins do not). They are
//   input-only pins, which is fine for an analog joystick.
//
//   Up/Down   -> scroll lists / move selection (fast, responsive)
//   Left/Right-> change page (deliberately less sensitive, so
//                accidental sideways drift doesn't skip pages)
//
//   Y axis is inverted (JOY_INVERT_Y) so pushing the stick up
//   moves the selection up, not down.
//
// KEYPAD:
//
//   D C B A
//   # 9 6 3
//   0 8 5 2
//   * 7 4 1
//
// CONTROLS (default, everywhere)
//
// Joystick Up/Down   = scroll / move selection
// Joystick Left/Right= change page
// B1 (Button 1)      = SELECT / confirm
// B2 (Button 2)      = BACK / cancel
//
// The physical keypad's 'D' and '*' keys still work as
// select/back too (B1/B2 are just aliases for them), and the
// keypad is still used for typing, calculator digits, etc.
//
// TEXT ENTRY (Nokia-style multi-tap / T9)
//
//   2=ABC2  3=DEF3  4=GHI4  5=JKL5
//   6=MNO6  7=PQRS7 8=TUV8  9=WXYZ9
//   0 = space, then 0
//   1 = . , ? ! ' - 1   (punctuation)
//   Press a key repeatedly (within ~0.9s) to cycle its letters.
//   #        = toggle CAPS
//   C        = backspace
//   B1 (D)   = save / confirm
//   B2 (*)   = cancel
//
// ============================================================



------



// ============================================================
// ESP32 POCKET COMPUTER
// Prototype v2
// ============================================================
//
// HARDWARE
//
// OLED:
//   SDA = 21
//   SCL = 22
//
// RTC:
//   DS3231 on I2C
//
// SD:
//   CS   = 5
//   MOSI = 23
//   MISO = 19
//   SCK  = 18
//
// BUTTONS (no longer used for menu scrolling):
//   B1 = 16   -> SELECT (default)
//   B2 = 17   -> BACK   (default)
//
// JOYSTICK (analog, 2-axis):
//   X = GPIO34 (ADC1_CH6)
//   Y = GPIO35 (ADC1_CH7)
//
//   Pins 34/35 are ADC1 inputs, so they keep working even
//   while WiFi is active (ADC2 pins do not). They are
//   input-only pins, which is fine for an analog joystick.
//
//   Up/Down   -> scroll lists / move selection (fast, responsive)
//   Left/Right-> change page (deliberately less sensitive, so
//                accidental sideways drift doesn't skip pages)
//
//   Y axis is inverted (JOY_INVERT_Y) so pushing the stick up
//   moves the selection up, not down.
//
// KEYPAD:
//
//   D C B A
//   # 9 6 3
//   0 8 5 2
//   * 7 4 1
//
// CONTROLS (default, everywhere)
//
// Joystick Up/Down   = scroll / move selection
// Joystick Left/Right= change page
// B1 (Button 1)      = SELECT / confirm
// B2 (Button 2)      = BACK / cancel
//
// The physical keypad's 'D' and '*' keys still work as
// select/back too (B1/B2 are just aliases for them), and the
// keypad is still used for typing, calculator digits, etc.
//
// TEXT ENTRY (Nokia-style multi-tap / T9)
//
//   2=ABC2  3=DEF3  4=GHI4  5=JKL5
//   6=MNO6  7=PQRS7 8=TUV8  9=WXYZ9
//   0 = space, then 0
//   1 = . , ? ! ' - 1   (punctuation)
//   Press a key repeatedly (within ~0.9s) to cycle its letters.
//   #        = toggle CAPS
//   C        = backspace
//   B1 (D)   = save / confirm
//   B2 (*)   = cancel
//
// ============================================================
22 September 2026
