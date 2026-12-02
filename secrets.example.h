// ============ CONFIGURAÇÕES / SETTINGS ============
// Copie este arquivo para "secrets.h" e preencha com os seus dados.
// Copy this file to "secrets.h" and fill in your own data.
// O secrets.h está no .gitignore: nunca envie o seu token para o GitHub.

#pragma once

const char* WIFI_SSID     = "nome-da-rede";
const char* WIFI_PASSWORD = "senha-da-rede";
// Use um bot exclusivo para o teclado (crie com /newbot no @BotFather). Se outra placa ou
// programa usar o mesmo token, ela pega mensagens do teclado e elas se perdem.
// Use a bot just for the keyboard: another board or program on the same token steals its messages.
const char* BOT_TOKEN     = "123456789:token-do-BotFather";
const char* CHAT_ID       = "123456789";  // só este chat pode controlar o teclado

// Layout ao ligar: false = americano (US), true = ABNT2 (pt_BR).
// Pode ser trocado a qualquer momento com /us e /br.
const bool LAYOUT_ABNT2_AO_LIGAR = false;

// Texto extra enviado junto com o /start (anotações suas). Pode ficar vazio.
const char* AJUDA_PESSOAL = "";
