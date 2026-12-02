// USB keyboard controlled from Telegram — ESP32-S3 (English version)
// Copyright (c) 2026 Alexandre Ferreira
// https://github.com/alexandreafz/Esp-32-S3-Teclado
// MIT License (see the LICENSE file) · SPDX-License-Identifier: MIT
//
// To compile: board "ESP32S3 Dev Module", USB Mode "USB-OTG (TinyUSB)".
// Settings (Wi-Fi, token, chat) go in secrets.h: copy secrets.example.h.

#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>
#include <time.h>
#include "USB.h"
#include "USBHIDKeyboard.h"
#include "keyboardLayout/Keyboard_pt_BR.h"
#include <esp_task_wdt.h>

#if __has_include("secrets.h")
#include "secrets.h"
#else
#error "Copy secrets.example.h to secrets.h and fill in your own data."
#endif

// Timings (milliseconds, unless stated otherwise)
const unsigned long WIFI_TIMEOUT       = 30000;
const unsigned long RECONNECT_INTERVAL = 10000;
const unsigned long BOT_INTERVAL       = 500;
const uint32_t      WDT_TIMEOUT        = 60000;  // restarts if the loop hangs for 60 s
const long          MAX_MESSAGE_AGE    = 120;    // seconds; older messages are ignored
const unsigned long KEY_HOLD_TIME      = 20;     // how long each key stays pressed
const unsigned long KEY_GAP_TIME       = 20;     // pause between one key and the next

WiFiClientSecure securedClient;
UniversalTelegramBot bot(BOT_TOKEN, securedClient);
USBHIDKeyboard Keyboard;

unsigned long lastUpdateTime = 0;
bool abnt2Layout = false;

// ============ WATCHDOG ============
void startWatchdog() {
  // The core already starts the task watchdog (5 s); we raise the timeout and add the loop.
  esp_task_wdt_config_t cfg = {
    .timeout_ms = WDT_TIMEOUT,
    .idle_core_mask = (1 << 0),
    .trigger_panic = true
  };
  esp_err_t ret = esp_task_wdt_reconfigure(&cfg);
  if (ret == ESP_ERR_INVALID_STATE) ret = esp_task_wdt_init(&cfg);
  if (ret != ESP_OK) {
    Serial.printf("Watchdog not configured: %d\n", ret);
    return;
  }
  enableLoopWDT();
  Serial.println("Watchdog active");
}

void feedWatchdog() {
  esp_task_wdt_reset();  // ignored if the task is not on the watchdog
}

// ============ KEYBOARD ============
void setLayout(bool abnt2) {
  abnt2Layout = abnt2;
  Keyboard.begin(abnt2 ? KeyboardLayout_pt_BR : KeyboardLayout_en_US);
}

void pressKey(uint8_t key) {
  Keyboard.press(key);
  delay(15);
  Keyboard.release(key);
  delay(10);
}

// Press and release with a pause in between: too fast, and the computer may drop keys.
void typeKey(uint8_t c) {
  Keyboard.press(c);
  delay(KEY_HOLD_TIME);
  Keyboard.release(c);
  delay(KEY_GAP_TIME);
}

void pressWithShift(uint8_t key) {
  Keyboard.press(KEY_LEFT_SHIFT);
  Keyboard.press(key);
  delay(15);
  Keyboard.releaseAll();
  delay(10);
}

// In ABNT2, ~ ^ ` ´ ¨ are dead keys: on their own they need a space after them.
bool isDeadKey(char c) {
  return c == '~' || c == '^' || c == '`';
}

// Types an accented (Unicode) character in the ABNT2 layout. Returns false if it can't.
bool typeAccented(uint32_t cp) {
  if (cp == 0xE7) { typeKey(KEY_C_CEDILLA); return true; }       // ç
  if (cp == 0xC7) { pressWithShift(KEY_C_CEDILLA); return true; }  // Ç
  if (cp == 0xB4) { typeKey(KEY_ACUTE); typeKey(' '); return true; }  // ´

  // Rows: acute, grave, circumflex, tilde, diaeresis. Columns: base letter in baseLower.
  static const char* baseLower[] = { "aeiou", "aeiou", "aeiou", "aon", "aeiou" };
  static const uint16_t table[5][5] = {
    { 0xE1, 0xE9, 0xED, 0xF3, 0xFA },
    { 0xE0, 0xE8, 0xEC, 0xF2, 0xF9 },
    { 0xE2, 0xEA, 0xEE, 0xF4, 0xFB },
    { 0xE3, 0xF5, 0xF1, 0, 0 },
    { 0xE4, 0xEB, 0xEF, 0xF6, 0xFC },
  };

  bool upper = false;
  uint32_t lower = cp;
  if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) {  // Latin-1 capitals
    lower = cp + 0x20;
    upper = true;
  }

  for (int accent = 0; accent < 5; accent++) {
    for (int i = 0; i < 5 && table[accent][i]; i++) {
      if (table[accent][i] != lower) continue;
      switch (accent) {
        case 0: typeKey(KEY_ACUTE); break;
        case 1: typeKey('`'); break;
        case 2: typeKey('^'); break;
        case 3: typeKey('~'); break;
        case 4: pressWithShift(KEY_UMLAUT); break;
      }
      char base = baseLower[accent][i];
      typeKey(upper ? base - 32 : base);
      return true;
    }
  }
  return false;
}

// Types a UTF-8 text. Returns how many characters could not be typed.
int typeText(const String& text) {
  int notTyped = 0;
  size_t i = 0;
  while (i < text.length()) {
    uint8_t b = text[i];

    if (b < 0x80) {  // ASCII
      typeKey(b);
      if (abnt2Layout && isDeadKey(b)) typeKey(' ');
      i++;
      continue;
    }

    // 2-byte UTF-8 sequence (includes the Portuguese accents)
    if ((b & 0xE0) == 0xC0 && i + 1 < text.length()) {
      uint32_t cp = ((b & 0x1F) << 6) | (text[i + 1] & 0x3F);
      if (!(abnt2Layout && typeAccented(cp))) notTyped++;
      i += 2;
      continue;
    }

    // 3 or 4 bytes (emojis, symbols): cannot be typed
    notTyped++;
    i++;
    while (i < text.length() && (text[i] & 0xC0) == 0x80) i++;
  }
  return notTyped;
}

int countCharacters(const String& s) {
  int n = 0;
  for (size_t i = 0; i < s.length(); i++) {
    if ((s[i] & 0xC0) != 0x80) n++;
  }
  return n;
}

void pressTerminalShortcut(int terminalNumber) {
  static const uint8_t fKeys[] = { KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7 };
  if (terminalNumber < 1 || terminalNumber > 7) return;

  Keyboard.releaseAll();
  delay(10);
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(KEY_LEFT_ALT);
  Keyboard.press(fKeys[terminalNumber - 1]);
  delay(100);
  Keyboard.releaseAll();
}

void pressCtrlAltDel() {
  Keyboard.releaseAll();
  delay(10);
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(KEY_LEFT_ALT);
  Keyboard.press(KEY_DELETE);
  delay(100);
  Keyboard.releaseAll();
}

// ============ MESSAGES ============
void sendText(const String& text) {
  if (!bot.sendMessage(CHAT_ID, text, "")) {
    Serial.println("Failed to send message");
  }
}

String layoutName() {
  return abnt2Layout ? "ABNT2 (Brazilian)" : "US";
}

void handleStartCommand() {
  String welcome = "🖥️ *Remote HID Keyboard* 🖥️\n\n";
  welcome += "*To type a text*, start the message with echo and a space:\n";
  welcome += "• echo test - types test (without pressing Enter)\n";
  welcome += "• /seq echo test; enter - types test and presses Enter\n";
  welcome += "• Just test, without echo, is not typed.\n";
  welcome += "• The text goes to the window that has the cursor on the computer.\n";
  welcome += "• For Portuguese accents (é, ç, ã...), send /br first.\n";
  welcome += "• After typing, the bot confirms with ✅. No confirmation means the message did not arrive.\n\n";
  welcome += "*Dedicated bot*\n";
  welcome += "• This Telegram bot must be used by the keyboard only.\n";
  welcome += "• If another board or program uses the same token, it takes some messages and the keyboard never gets them (no ✅ and no error).\n";
  welcome += "• For another project, create another bot with /newbot on @BotFather.\n\n";
  welcome += "*Commands*\n";
  welcome += "• /start - Shows this help\n";
  welcome += "• /seq cmd1; cmd2 - Runs a sequence\n";
  welcome += "• /t1 ... /t7 - Terminal (Ctrl+Alt+F1 ... F7)\n";
  welcome += "• /r - Ctrl+Alt+Del\n";
  welcome += "• /us and /br - US or ABNT2 layout (now: " + layoutName() + ")\n";
  welcome += "• backspace - Backspace key\n";
  welcome += "• enter - Enter key\n";
  welcome += "• A single character (a, 7, ç...) - types that key\n\n";
  welcome += "• In a sequence: echo text types the text; \\; types a semicolon\n";
  welcome += "• Example: /seq echo Test; enter\n";
  welcome += "• Messages older than 2 minutes (sent while the keyboard was offline) are ignored.\n\n";

  if (strlen(PERSONAL_HELP) > 0) {
    welcome += PERSONAL_HELP;
  }

  if (!bot.sendMessage(CHAT_ID, welcome, "Markdown")) {
    // If the Markdown has an error, send it as plain text
    sendText(welcome);
  }
}

// Runs one command. On failure, fills in "error".
bool processSingleCommand(String cmd, String& error) {
  cmd.trim();
  String lowerCmd = cmd;
  lowerCmd.toLowerCase();

  if (lowerCmd == "backspace") {
    pressKey(KEY_BACKSPACE);
  }
  else if (lowerCmd == "enter") {
    pressKey(KEY_RETURN);
  }
  else if (lowerCmd.length() == 3 && lowerCmd.startsWith("/t") && lowerCmd[2] >= '1' && lowerCmd[2] <= '7') {
    pressTerminalShortcut(lowerCmd[2] - '0');
  }
  else if (lowerCmd == "t4") {  // compatibility with the previous version
    pressTerminalShortcut(4);
  }
  else if (lowerCmd == "/r") {  // only "/r": the letter "r" on its own is typed normally
    pressCtrlAltDel();
  }
  else if (lowerCmd.startsWith("echo ")) {
    int failed = typeText(cmd.substring(5));
    if (failed > 0) {
      error = String(failed) + " character(s) could not be typed in the " + layoutName() + " layout";
      return false;
    }
  }
  else if (countCharacters(cmd) == 1) {
    if (typeText(cmd) > 0) {
      error = "Character not available in the " + layoutName() + " layout";
      return false;
    }
  }
  else {
    error = "Unknown command: " + cmd;
    return false;
  }
  return true;
}

// Splits the commands on ";". Use "\;" to type a semicolon.
void handleSequence(String seq) {
  seq = seq.substring(4);  // removes "/seq"
  seq.trim();

  int done = 0;
  String current;
  for (size_t i = 0; i <= seq.length(); i++) {
    bool end = (i == seq.length());
    char c = end ? ';' : seq[i];

    if (!end && c == '\\' && i + 1 < seq.length() && seq[i + 1] == ';') {
      current += ';';
      i++;
      continue;
    }
    if (c != ';') {
      current += c;
      continue;
    }

    current.trim();
    if (current.length() > 0) {
      String error;
      if (!processSingleCommand(current, error)) {
        sendText("⚠️ Stopped at command " + String(done + 1) + ". " + error);
        return;
      }
      done++;
      delay(100);
      feedWatchdog();
    }
    current = "";
  }
  sendText("✅ Sequence done (" + String(done) + " command(s))");
}

// ============ CONNECTION ============
bool connectToWiFi() {
  Serial.println("Connecting to WiFi...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_TIMEOUT) {
    delay(500);
    Serial.print(".");
    feedWatchdog();
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConnected to WiFi!");
    return true;
  }
  Serial.println("\nWiFi connection failed");
  return false;
}

void checkConnection() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > RECONNECT_INTERVAL) {
    lastCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi disconnected, trying to reconnect...");
      if (connectToWiFi()) {
        sendText("🔌 Reconnected to WiFi!");
      }
    }
  }
}

// Drops the messages that arrived while the keyboard was off.
void dropPendingMessages() {
  // offset -1 fetches only the last one; the next read (last_message_received + 1) confirms them all
  bot.getUpdates(-1);
  feedWatchdog();
}

bool isOldMessage(const String& date, long& age) {
  time_t now = time(nullptr);
  if (now < 1700000000) return false;  // clock not synced yet
  age = (long)now - date.toInt();
  return age > MAX_MESSAGE_AGE;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);

  USB.begin();
  setLayout(ABNT2_LAYOUT_AT_BOOT);

  startWatchdog();

  if (!connectToWiFi()) {
    Serial.println("Restarting because the WiFi connection failed...");
    delay(1000);
    ESP.restart();
  }

  // Checks Telegram's certificate (protects the token and what is typed)
  securedClient.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  // Clock, to recognize old messages
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  dropPendingMessages();

  sendText("🔌 HID keyboard connected! Pending messages were dropped.");
  delay(1000);
  handleStartCommand();
}

// ============ MAIN LOOP ============
void loop() {
  checkConnection();

  if (WiFi.status() != WL_CONNECTED) {
    delay(1000);
    return;
  }

  if (millis() - lastUpdateTime > BOT_INTERVAL) {
    int newMessages = bot.getUpdates(bot.last_message_received + 1);

    for (int i = 0; i < newMessages; i++) {
      String chat_id = String(bot.messages[i].chat_id);
      String text = bot.messages[i].text;

      if (chat_id != CHAT_ID) {
        bot.sendMessage(chat_id, "⚠️ Unauthorized access", "");
        continue;
      }

      long age = 0;
      if (isOldMessage(bot.messages[i].date, age)) {
        sendText("⏭️ Message ignored: it was sent " + String(age) + " s ago, while the keyboard was offline.");
        continue;
      }

      String lower = text;
      lower.toLowerCase();

      if (lower == "/start") {
        handleStartCommand();
      }
      else if (lower.startsWith("/seq")) {
        handleSequence(text);
      }
      else if (lower == "/us" || lower == "/br") {
        setLayout(lower == "/br");
        sendText("⌨️ Layout: " + layoutName());
      }
      else if (lower == "/r") {
        pressCtrlAltDel();
        sendText("Ctrl+Alt+Del pressed");
      }
      else if (lower.length() == 3 && lower.startsWith("/t") && lower[2] >= '1' && lower[2] <= '7') {
        pressTerminalShortcut(lower[2] - '0');
        sendText("Terminal F" + String(lower[2]) + " activated (Ctrl+Alt+F" + String(lower[2]) + ")");
      }
      else {
        String error;
        if (!processSingleCommand(text, error)) {
          sendText("⚠️ " + error + "\nSend /start to see the commands.");
        }
        else if (lower.startsWith("echo ")) {
          String typed = text.substring(5);
          sendText("✅ Typed: " + typed + " (" + String(countCharacters(typed)) + " character(s))");
        }
        else {
          sendText("✅ OK: " + text);
        }
      }
      feedWatchdog();
    }

    lastUpdateTime = millis();
  }

  delay(100);
}
