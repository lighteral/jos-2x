/*  [RASPBERRY PI PICO IMPLEMENTATION]
    JOS REWRITTEN v2.0.2
    src/WasmRunner.ino
    Wasm3 Runtime & JOS Hardware Bindings (OLED, Buttons, Buzzer, SD)
*/

#include <wasm3.h>
#include <m3_env.h>

static const char* wasmLaunchArg = "";

// Explicit prototype so Arduino's auto-prototype generator keeps the default arg
void runWasmFile(const String& filePath, const char* fileName, const char* argPath = "");

// --- Display Bindings ---
m3ApiRawFunction(wasm_clear) {
  display.clearDisplay();
  m3ApiSuccess();
}

m3ApiRawFunction(wasm_display) {
  display.display();
  m3ApiSuccess();
}

m3ApiRawFunction(wasm_pixel) {
  m3ApiGetArg(int32_t, x)
  m3ApiGetArg(int32_t, y)
  m3ApiGetArg(int32_t, color) // 1 = WHITE, 0 = BLACK
  display.drawPixel(x, y, color ? SSD1306_WHITE : SSD1306_BLACK);
  m3ApiSuccess();
}

m3ApiRawFunction(wasm_rect) {
  m3ApiGetArg(int32_t, x)
  m3ApiGetArg(int32_t, y)
  m3ApiGetArg(int32_t, w)
  m3ApiGetArg(int32_t, h)
  m3ApiGetArg(int32_t, fill)
  if (fill) display.fillRect(x, y, w, h, SSD1306_WHITE);
  else      display.drawRect(x, y, w, h, SSD1306_WHITE);
  m3ApiSuccess();
}

// Backward-compatible 3-arg print (fixes demo.wasm & html-parser.wasm!)
// Backward-compatible 3-arg print (fixes demo.wasm & html-parser.wasm!)
m3ApiRawFunction(wasm_print_legacy) {
  m3ApiGetArg(int32_t, x)
  m3ApiGetArg(int32_t, y)
  m3ApiGetArgMem(const char*, str)
  if (str) {
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(x, y);
    display.print(str);
  }
  m3ApiSuccess();
}

// 4-arg colored print for browser.wasm (1 = WHITE, 0 = BLACK)
m3ApiRawFunction(wasm_print_color) {
  m3ApiGetArg(int32_t, x)
  m3ApiGetArg(int32_t, y)
  m3ApiGetArg(int32_t, color)
  m3ApiGetArgMem(const char*, str)
  if (str) {
    display.setTextSize(1);
    display.setTextColor(color ? SSD1306_WHITE : SSD1306_BLACK);
    display.setCursor(x, y);
    display.print(str);
  }
  m3ApiSuccess();
}


// --- Input, Audio & System Bindings ---
// Returns bitmask: 1=UP, 2=DOWN, 4=SELECT, 8=BACK
m3ApiRawFunction(wasm_buttons) {
  m3ApiReturnType(uint32_t)
  uint32_t mask = 0;
  if (digitalRead(UP_BUTTON) == LOW)     mask |= 1;
  if (digitalRead(DOWN_BUTTON) == LOW)   mask |= 2;
  if (digitalRead(SELECT_BUTTON) == LOW) mask |= 4;
  if (digitalRead(BACK_BUTTON) == LOW)   mask |= 8;
  m3ApiReturn(mask);
}

m3ApiRawFunction(wasm_delay) {
  m3ApiGetArg(uint32_t, ms)
  delay(ms);
  yield();
  m3ApiSuccess();
}

m3ApiRawFunction(wasm_millis) {
  m3ApiReturnType(uint32_t)
  m3ApiReturn((uint32_t)millis());
}

m3ApiRawFunction(wasm_tone) {
  m3ApiGetArg(uint32_t, freq)
  m3ApiGetArg(uint32_t, duration)
  if (freq == 0) noTone(BUZZER);
  else           tone(BUZZER, freq, duration);
  m3ApiSuccess();
}

// --- SD File & Launch Argument Bindings ---
m3ApiRawFunction(wasm_read_file) {
  m3ApiReturnType(int32_t)
  m3ApiGetArgMem(const char*, path)
  m3ApiGetArgMem(char*, outBuf)
  m3ApiGetArg(uint32_t, maxLen)

  if (!path || !outBuf || maxLen == 0) m3ApiReturn(-1);
  fs::File f = SD.open(path, FILE_READ);
  if (!f) m3ApiReturn(-1);

  size_t toRead = min((size_t)(maxLen - 1), (size_t)f.size());
  size_t bytesRead = f.read((uint8_t*)outBuf, toRead);
  outBuf[bytesRead] = '\0';
  f.close();
  m3ApiReturn((int32_t)bytesRead);
}

m3ApiRawFunction(wasm_get_arg) {
  m3ApiReturnType(int32_t)
  m3ApiGetArgMem(char*, outBuf)
  m3ApiGetArg(uint32_t, maxLen)

  if (!outBuf || maxLen == 0) m3ApiReturn(0);
  strncpy(outBuf, wasmLaunchArg, maxLen - 1);
  outBuf[maxLen - 1] = '\0';
  m3ApiReturn((int32_t)strlen(outBuf));
}


void runWasmFile(const String& filePath, const char* fileName, const char* argPath) {
  wasmLaunchArg = argPath ? argPath : "";

  fs::File f = SD.open(filePath.c_str(), FILE_READ);
  if (!f) {
    showSDStatus("WASM ERR", "Cannot open file!", nullptr, 1000);
    return;
  }

  size_t wasmSize = f.size();
  if (wasmSize == 0 || wasmSize > 48000) {
    f.close();
    showSDStatus("WASM ERR", "Invalid/Large file!", nullptr, 1000);
    return;
  }

  uint8_t* wasmBuf = (uint8_t*)malloc(wasmSize);
  if (!wasmBuf) {
    f.close();
    showSDStatus("WASM ERR", "Out of RAM!", nullptr, 1000);
    return;
  }

  f.read(wasmBuf, wasmSize);
  f.close();

  while (digitalRead(SELECT_BUTTON) == LOW || digitalRead(BACK_BUTTON) == LOW) {
    delay(10);
  }

  IM3Environment env = m3_NewEnvironment();
  IM3Runtime runtime = m3_NewRuntime(env, 4096, NULL);
  IM3Module module;

  M3Result res = m3_ParseModule(env, &module, wasmBuf, wasmSize);
  if (res == m3Err_none) res = m3_LoadModule(runtime, module);

  if (res == m3Err_none) {
    m3_LinkRawFunction(module, "env", "jos_clear",     "v()",       &wasm_clear);
    m3_LinkRawFunction(module, "env", "jos_display",   "v()",       &wasm_display);
    m3_LinkRawFunction(module, "env", "jos_pixel",     "v(iii)",    &wasm_pixel);
    m3_LinkRawFunction(module, "env", "jos_rect",      "v(iiiii)",  &wasm_rect);
    m3_LinkRawFunction(module, "env", "jos_print",     "v(ii*)",    &wasm_print_legacy);
    m3_LinkRawFunction(module, "env", "jos_print_c",   "v(iii*)",   &wasm_print_color);
    m3_LinkRawFunction(module, "env", "jos_buttons",   "i()",       &wasm_buttons);
    m3_LinkRawFunction(module, "env", "jos_delay",     "v(i)",      &wasm_delay);
    m3_LinkRawFunction(module, "env", "jos_millis",    "i()",       &wasm_millis);
    m3_LinkRawFunction(module, "env", "jos_tone",      "v(ii)",     &wasm_tone);
    m3_LinkRawFunction(module, "env", "jos_read_file", "i(**i)",    &wasm_read_file);
    m3_LinkRawFunction(module, "env", "jos_get_arg",   "i(*i)",     &wasm_get_arg);
    IM3Function entry;
    res = m3_FindFunction(&entry, runtime, "app_main");
    if (res == m3Err_none) {
      display.clearDisplay();
      display.display();
      res = m3_CallV(entry);
    }
  }

  if (res != m3Err_none) {
    showSDStatus("WASM FAULT", fileName, res, 1500);
  }

  noTone(BUZZER);
  while (digitalRead(BACK_BUTTON) == LOW) {
    delay(10);
  }

  m3_FreeRuntime(runtime);
  m3_FreeEnvironment(env);
  free(wasmBuf);
}
