// Teclado USB controlado pelo Telegram — ESP32-S3
// Copyright (c) 2026 Alexandre Ferreira
// https://github.com/alexandreafz/Esp-32-S3-Teclado
// Licença MIT (veja o arquivo LICENSE) · SPDX-License-Identifier: MIT
//
// Para compilar: placa "ESP32S3 Dev Module", USB Mode "USB-OTG (TinyUSB)".
// As configurações (Wi-Fi, token, chat) ficam em secrets.h: copie o secrets.example.h.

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
#error "Copie secrets.example.h para secrets.h e preencha com os seus dados."
#endif

// Tempos (em milissegundos, exceto quando indicado)
const unsigned long WIFI_TIMEOUT       = 30000;
const unsigned long RECONNECT_INTERVAL = 10000;
const unsigned long BOT_INTERVAL       = 500;
const uint32_t      WDT_TIMEOUT        = 60000;  // reinicia se o loop travar por 60 s
const long          MAX_IDADE_MENSAGEM = 120;    // segundos; mensagens mais antigas são ignoradas
const unsigned long TECLA_PRESSIONADA  = 20;     // tempo com a tecla apertada
const unsigned long TECLA_INTERVALO    = 20;     // pausa entre uma tecla e a próxima

WiFiClientSecure securedClient;
UniversalTelegramBot bot(BOT_TOKEN, securedClient);
USBHIDKeyboard Keyboard;

unsigned long lastUpdateTime = 0;
bool layoutAbnt2 = false;

// ============ WATCHDOG ============
void iniciarWatchdog() {
  // O core já inicia o watchdog de tarefas (5 s); aumentamos o tempo e incluímos o loop.
  esp_task_wdt_config_t cfg = {
    .timeout_ms = WDT_TIMEOUT,
    .idle_core_mask = (1 << 0),
    .trigger_panic = true
  };
  esp_err_t ret = esp_task_wdt_reconfigure(&cfg);
  if (ret == ESP_ERR_INVALID_STATE) ret = esp_task_wdt_init(&cfg);
  if (ret != ESP_OK) {
    Serial.printf("Watchdog não configurado: %d\n", ret);
    return;
  }
  enableLoopWDT();
  Serial.println("Watchdog ativo");
}

void alimentarWatchdog() {
  esp_task_wdt_reset();  // ignorado se a tarefa não estiver no watchdog
}

// ============ TECLADO ============
void definirLayout(bool abnt2) {
  layoutAbnt2 = abnt2;
  Keyboard.begin(abnt2 ? KeyboardLayout_pt_BR : KeyboardLayout_en_US);
}

void pressKey(uint8_t key) {
  Keyboard.press(key);
  delay(15);
  Keyboard.release(key);
  delay(10);
}

// Aperta e solta com uma pausa entre os dois: rápido demais, o computador pode perder teclas.
void escreverTecla(uint8_t c) {
  Keyboard.press(c);
  delay(TECLA_PRESSIONADA);
  Keyboard.release(c);
  delay(TECLA_INTERVALO);
}

void pressionarComShift(uint8_t key) {
  Keyboard.press(KEY_LEFT_SHIFT);
  Keyboard.press(key);
  delay(15);
  Keyboard.releaseAll();
  delay(10);
}

// No ABNT2, ~ ^ ` ´ ¨ são teclas mortas: sozinhas precisam de um espaço depois.
bool ehTeclaMorta(char c) {
  return c == '~' || c == '^' || c == '`';
}

// Digita um caractere acentuado (Unicode) no layout ABNT2. Retorna false se não souber.
bool digitarAcentuado(uint32_t cp) {
  if (cp == 0xE7) { escreverTecla(KEY_C_CEDILLA); return true; }       // ç
  if (cp == 0xC7) { pressionarComShift(KEY_C_CEDILLA); return true; }  // Ç
  if (cp == 0xB4) { escreverTecla(KEY_ACUTE); escreverTecla(' '); return true; }  // ´

  // Linhas: agudo, grave, circunflexo, til, trema. Colunas: letra base em baseMin.
  static const char* baseMin[] = { "aeiou", "aeiou", "aeiou", "aon", "aeiou" };
  static const uint16_t tabela[5][5] = {
    { 0xE1, 0xE9, 0xED, 0xF3, 0xFA },
    { 0xE0, 0xE8, 0xEC, 0xF2, 0xF9 },
    { 0xE2, 0xEA, 0xEE, 0xF4, 0xFB },
    { 0xE3, 0xF5, 0xF1, 0, 0 },
    { 0xE4, 0xEB, 0xEF, 0xF6, 0xFC },
  };

  bool maiuscula = false;
  uint32_t minus = cp;
  if (cp >= 0xC0 && cp <= 0xDE && cp != 0xD7) {  // maiúsculas Latin-1
    minus = cp + 0x20;
    maiuscula = true;
  }

  for (int acento = 0; acento < 5; acento++) {
    for (int i = 0; i < 5 && tabela[acento][i]; i++) {
      if (tabela[acento][i] != minus) continue;
      switch (acento) {
        case 0: escreverTecla(KEY_ACUTE); break;
        case 1: escreverTecla('`'); break;
        case 2: escreverTecla('^'); break;
        case 3: escreverTecla('~'); break;
        case 4: pressionarComShift(KEY_UMLAUT); break;
      }
      char base = baseMin[acento][i];
      escreverTecla(maiuscula ? base - 32 : base);
      return true;
    }
  }
  return false;
}

// Digita um texto UTF-8. Retorna quantos caracteres não puderam ser digitados.
int typeText(const String& text) {
  int naoDigitados = 0;
  size_t i = 0;
  while (i < text.length()) {
    uint8_t b = text[i];

    if (b < 0x80) {  // ASCII
      escreverTecla(b);
      if (layoutAbnt2 && ehTeclaMorta(b)) escreverTecla(' ');
      i++;
      continue;
    }

    // Sequência UTF-8 de 2 bytes (inclui os acentos do português)
    if ((b & 0xE0) == 0xC0 && i + 1 < text.length()) {
      uint32_t cp = ((b & 0x1F) << 6) | (text[i + 1] & 0x3F);
      if (!(layoutAbnt2 && digitarAcentuado(cp))) naoDigitados++;
      i += 2;
      continue;
    }

    // 3 ou 4 bytes (emojis, símbolos): não há como digitar
    naoDigitados++;
    i++;
    while (i < text.length() && (text[i] & 0xC0) == 0x80) i++;
  }
  return naoDigitados;
}

int contarCaracteres(const String& s) {
  int n = 0;
  for (size_t i = 0; i < s.length(); i++) {
    if ((s[i] & 0xC0) != 0x80) n++;
  }
  return n;
}

void pressTerminalShortcut(int terminalNumber) {
  static const uint8_t teclasF[] = { KEY_F1, KEY_F2, KEY_F3, KEY_F4, KEY_F5, KEY_F6, KEY_F7 };
  if (terminalNumber < 1 || terminalNumber > 7) return;

  Keyboard.releaseAll();
  delay(10);
  Keyboard.press(KEY_LEFT_CTRL);
  Keyboard.press(KEY_LEFT_ALT);
  Keyboard.press(teclasF[terminalNumber - 1]);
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

// ============ MENSAGENS ============
void enviar(const String& texto) {
  if (!bot.sendMessage(CHAT_ID, texto, "")) {
    Serial.println("Falha ao enviar mensagem");
  }
}

String nomeLayout() {
  return layoutAbnt2 ? "ABNT2 (pt_BR)" : "americano (US)";
}

void handleStartCommand() {
  String welcome = "🖥️ *Teclado HID Remoto* 🖥️\n\n";
  welcome += "*Para digitar um texto*, comece a mensagem com echo e um espaço:\n";
  welcome += "• echo teste - digita teste (sem apertar Enter)\n";
  welcome += "• /seq echo teste; enter - digita teste e aperta Enter\n";
  welcome += "• Só teste, sem o echo, não é digitado.\n";
  welcome += "• O texto vai para a janela que estiver com o cursor no computador.\n";
  welcome += "• Para acentos (é, ç, ã...), envie /br antes.\n";
  welcome += "• Cuidado com o corretor do celular: ele pode trocar echo por eco.\n";
  welcome += "• Depois de digitar, o bot confirma com ✅. Sem confirmação, a mensagem não chegou.\n\n";
  welcome += "*Bot exclusivo*\n";
  welcome += "• Este bot do Telegram tem que ser usado só pelo teclado.\n";
  welcome += "• Se outra placa ou programa usar o mesmo token, ela pega algumas mensagens e o teclado não as recebe (sem ✅ e sem erro).\n";
  welcome += "• Para outro projeto, crie outro bot com /newbot no @BotFather.\n\n";
  welcome += "*Comandos*\n";
  welcome += "• /start - Mostra esta ajuda\n";
  welcome += "• /seq cmd1; cmd2 - Executa sequência\n";
  welcome += "• /t1 ... /t7 - Terminal (Ctrl+Alt+F1 ... F7)\n";
  welcome += "• /r - Ctrl+Alt+Del\n";
  welcome += "• /us e /br - Layout americano ou ABNT2 (agora: " + nomeLayout() + ")\n";
  welcome += "• backspace - Tecla de apagar\n";
  welcome += "• enter - Tecla Enter\n";
  welcome += "• Um caractere sozinho (a, 7, ç...) - digita essa tecla\n\n";
  welcome += "• Na sequência: echo texto digita o texto; \\; digita um ponto e vírgula\n";
  welcome += "• Exemplo: /seq echo Teste; enter\n";
  welcome += "• Mensagens com mais de 2 minutos (enviadas com o teclado offline) são ignoradas.\n\n";

  if (strlen(AJUDA_PESSOAL) > 0) {
    welcome += AJUDA_PESSOAL;
  }

  if (!bot.sendMessage(CHAT_ID, welcome, "Markdown")) {
    // Se o Markdown tiver algum erro, manda como texto simples
    enviar(welcome);
  }
}

// Executa um comando. Em caso de falha, preenche "erro".
bool processSingleCommand(String cmd, String& erro) {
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
  else if (lowerCmd == "t4") {  // compatibilidade com a versão anterior
    pressTerminalShortcut(4);
  }
  else if (lowerCmd == "/r") {  // só "/r": a letra "r" sozinha é digitada normalmente
    pressCtrlAltDel();
  }
  else if (lowerCmd.startsWith("echo ")) {
    int falhas = typeText(cmd.substring(5));
    if (falhas > 0) {
      erro = String(falhas) + " caractere(s) não puderam ser digitados no layout " + nomeLayout();
      return false;
    }
  }
  else if (contarCaracteres(cmd) == 1) {
    if (typeText(cmd) > 0) {
      erro = "Caractere não disponível no layout " + nomeLayout();
      return false;
    }
  }
  else {
    erro = "Comando desconhecido: " + cmd;
    return false;
  }
  return true;
}

// Separa os comandos por ";". Use "\;" para digitar um ponto e vírgula.
void handleSequence(String seq) {
  seq = seq.substring(4);  // remove "/seq"
  seq.trim();

  int executados = 0;
  String atual;
  for (size_t i = 0; i <= seq.length(); i++) {
    bool fim = (i == seq.length());
    char c = fim ? ';' : seq[i];

    if (!fim && c == '\\' && i + 1 < seq.length() && seq[i + 1] == ';') {
      atual += ';';
      i++;
      continue;
    }
    if (c != ';') {
      atual += c;
      continue;
    }

    atual.trim();
    if (atual.length() > 0) {
      String erro;
      if (!processSingleCommand(atual, erro)) {
        enviar("⚠️ Parou no comando " + String(executados + 1) + ". " + erro);
        return;
      }
      executados++;
      delay(100);
      alimentarWatchdog();
    }
    atual = "";
  }
  enviar("✅ Sequência executada (" + String(executados) + " comando(s))");
}

// ============ CONEXÃO ============
bool connectToWiFi() {
  Serial.println("Conectando ao WiFi...");
  WiFi.disconnect();
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < WIFI_TIMEOUT) {
    delay(500);
    Serial.print(".");
    alimentarWatchdog();
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nConectado ao WiFi!");
    return true;
  }
  Serial.println("\nFalha na conexão WiFi");
  return false;
}

void checkConnection() {
  static unsigned long lastCheck = 0;
  if (millis() - lastCheck > RECONNECT_INTERVAL) {
    lastCheck = millis();
    if (WiFi.status() != WL_CONNECTED) {
      Serial.println("WiFi desconectado, tentando reconectar...");
      if (connectToWiFi()) {
        enviar("🔌 Reconectado ao WiFi!");
      }
    }
  }
}

// Descarta as mensagens que chegaram enquanto o teclado estava desligado.
void descartarMensagensPendentes() {
  // offset -1 traz só a última; a próxima leitura (last_message_received + 1) confirma todas
  bot.getUpdates(-1);
  alimentarWatchdog();
}

bool mensagemAntiga(const String& data, long& idade) {
  time_t agora = time(nullptr);
  if (agora < 1700000000) return false;  // relógio ainda não sincronizado
  idade = (long)agora - data.toInt();
  return idade > MAX_IDADE_MENSAGEM;
}

// ============ SETUP ============
void setup() {
  Serial.begin(115200);

  USB.begin();
  definirLayout(LAYOUT_ABNT2_AO_LIGAR);

  iniciarWatchdog();

  if (!connectToWiFi()) {
    Serial.println("Reiniciando devido a falha na conexão WiFi...");
    delay(1000);
    ESP.restart();
  }

  // Verifica o certificado do Telegram (protege o token e o que é digitado)
  securedClient.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  // Relógio, para reconhecer mensagens antigas
  configTime(0, 0, "pool.ntp.org", "time.google.com");

  descartarMensagensPendentes();

  enviar("🔌 Teclado HID conectado! Mensagens pendentes foram descartadas.");
  delay(1000);
  handleStartCommand();
}

// ============ LOOP PRINCIPAL ============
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
        bot.sendMessage(chat_id, "⚠️ Acesso não autorizado", "");
        continue;
      }

      long idade = 0;
      if (mensagemAntiga(bot.messages[i].date, idade)) {
        enviar("⏭️ Mensagem ignorada: foi enviada há " + String(idade) + " s, com o teclado offline.");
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
        definirLayout(lower == "/br");
        enviar("⌨️ Layout: " + nomeLayout());
      }
      else if (lower == "/r") {
        pressCtrlAltDel();
        enviar("Ctrl+Alt+Del pressionado");
      }
      else if (lower.length() == 3 && lower.startsWith("/t") && lower[2] >= '1' && lower[2] <= '7') {
        pressTerminalShortcut(lower[2] - '0');
        enviar("Terminal F" + String(lower[2]) + " ativado (Ctrl+Alt+F" + String(lower[2]) + ")");
      }
      else {
        String erro;
        if (!processSingleCommand(text, erro)) {
          String dica = "";
          if (lower.startsWith("eco ")) dica = "\nO corretor trocou echo por eco? Envie: echo texto";
          enviar("⚠️ " + erro + dica + "\nEnvie /start para ver os comandos.");
        }
        else if (lower.startsWith("echo ")) {
          String digitado = text.substring(5);
          enviar("✅ Digitado: " + digitado + " (" + String(contarCaracteres(digitado)) + " caractere(s))");
        }
        else {
          enviar("✅ OK: " + text);
        }
      }
      alimentarWatchdog();
    }

    lastUpdateTime = millis();
  }

  delay(100);
}
