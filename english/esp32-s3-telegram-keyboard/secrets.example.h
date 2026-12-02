// ============ SETTINGS ============
// Copy this file to "secrets.h" and fill in your own data.
// secrets.h is in .gitignore: never push your token to GitHub.

#pragma once

const char* WIFI_SSID     = "network-name";
const char* WIFI_PASSWORD = "network-password";
// Use a bot just for the keyboard (create it with /newbot on @BotFather). If another board or
// program uses the same token, it takes some of the keyboard's messages and they are lost.
const char* BOT_TOKEN     = "123456789:token-from-BotFather";
const char* CHAT_ID       = "123456789";  // only this chat can control the keyboard

// Layout at boot: false = US, true = ABNT2 (Brazilian).
// It can be switched at any time with /us and /br.
const bool ABNT2_LAYOUT_AT_BOOT = false;

// Extra text sent along with /start (your own notes). It can be left empty.
const char* PERSONAL_HELP = "";
