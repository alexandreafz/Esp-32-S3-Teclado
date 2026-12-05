# Esp-32 S3 - Teclado

**A USB keyboard you type on from Telegram: the ESP32-S3 plugs into the computer and types what you send to a bot.**
**Um teclado USB que você usa pelo Telegram: o ESP32-S3 fica ligado no computador e digita o que você manda para um bot.**

🇺🇸 [English](#english) · 🇧🇷 [Português](#português)

---

## English

### What it is

An **ESP32-S3** connected to a computer's USB port shows up as an ordinary **keyboard**. It joins
your Wi-Fi and listens to a **Telegram bot**: every message you send to the bot is typed on the
computer.

It is useful when the computer is not reachable over the network yet, or has no remote access at
all: you can type in a text console, switch terminals, log in or restart it from your phone,
anywhere. To the computer it is just a keyboard, so it needs no software or driver.

### 🌐 Two versions: English and Portuguese

The code comes in two versions that work exactly the same way. Only the language changes: the bot
messages, the `/start` help and the code comments. Pick one:

| Version | Folder | Sketch |
|---|---|---|
| 🇺🇸 **English** | [`english/esp32-s3-telegram-keyboard/`](english/esp32-s3-telegram-keyboard) | `esp32-s3-telegram-keyboard.ino` |
| 🇧🇷 Portuguese | repository root | `esp32-s3-teclado-telegram.ino` |

The commands are the same in both (`echo`, `enter`, `/seq`…). Each folder has its own
`secrets.example.h`: in the English version the settings are named `ABNT2_LAYOUT_AT_BOOT` and
`PERSONAL_HELP`.

### ✨ Features

- **Types any text**, including Portuguese accents (á, ã, ç…) in the ABNT2 layout.
- **Special keys**: Enter, Backspace, **Ctrl+Alt+F1…F7** (switch terminals) and **Ctrl+Alt+Del**.
- **Sequences**: several commands in one message, separated by `;`.
- **US or ABNT2 layout**, switchable at any time with `/us` and `/br`.
- **Only your chat** can control the keyboard; anyone else gets "unauthorized".
- **Ignores old messages**: what you sent while the keyboard was offline is never typed later
  by surprise.
- **Verified TLS** connection to Telegram (the bot certificate is checked).
- **Recovers on its own**: reconnects to the Wi-Fi and restarts if it hangs (watchdog).

### 💬 Commands

| Message | What it does |
|---|---|
| `/start` | Shows the help |
| `echo text` | Types `text` (without Enter); the bot replies ✅ when done |
| `/seq echo text; enter` | Runs a sequence: types `text` and presses Enter |
| `/t1` … `/t7` | Ctrl+Alt+F1 … F7 |
| `/r` | Ctrl+Alt+Del |
| `/us` · `/br` | US or ABNT2 (Brazilian) layout |
| `enter` · `backspace` | Presses that key |
| one character (`a`, `7`, `ç`…) | Types that character |

Text without `echo` is not typed. Inside `/seq`, write `\;` to type a semicolon.

**Which layout?** It must match the keyboard layout set **on the computer**. On many Linux systems
the console before login uses the US layout and the desktop uses ABNT2; switch with `/us` and
`/br` as needed. Characters like `|`, `/`, `?` and accents depend on it.

### 🔧 What you need

- An **ESP32-S3** board with native USB (e.g. ESP32-S3 DevKitC), connected through its **USB**
  port (not the UART one).
- **Arduino IDE** with the **esp32** boards package (3.x) and the libraries
  **UniversalTelegramBot** and **ArduinoJson**.
- A Telegram bot: talk to [@BotFather](https://t.me/BotFather), send `/newbot` and copy the token.
  **The keyboard needs a bot of its own.** Do not reuse the token of another board or program:
  Telegram delivers each message only once, to whoever asks first, so the keyboard would
  sometimes miss messages, with no ✅ and no error.
- Your chat ID: send any message to [@userinfobot](https://t.me/userinfobot).

### 🛒 Where to buy

| Part | Link |
|---|---|
| ESP32-S3 development board with **two USB-C ports** | [AliExpress](https://s.click.aliexpress.com/e/_c3AbwGkp) |

The listing has several options. Any option with **two USB-C ports** works (one is the
keyboard, the other is for power and uploading): the program uses about 1 MB and no PSRAM, so
smaller ones like N8R2 are fine too. I use the **N16R8**, the board this project was tested with.
Avoid options with **N32** or ending in **V** (e.g. N32R8V): their octal flash needs other upload
settings.

**Cable:** on a computer with a USB-A port, use an ordinary USB-A → USB-C cable. On a computer
with USB-C or on a phone, a USB-C → USB-C cable is enough (tested with the board linked above, with
no OTG adapter). Use a data cable: some cheap cables only charge. If another board does not power
up with a USB-C → USB-C cable, use a USB-C → USB-A OTG adapter plus the ordinary cable.

> [!NOTE]
> This is an affiliate link: you pay the same price and I get a small commission, which helps
> keep the project going.

### 📥 Installing

1. Open the folder of the version you chose (for English,
   `english/esp32-s3-telegram-keyboard/`). Copy its `secrets.example.h` to **`secrets.h`** in
   the same folder and fill in the Wi-Fi, the bot token and your chat ID. `secrets.h` is in
   `.gitignore`, so it is never committed.
2. In the Arduino IDE: **Tools → Board → ESP32S3 Dev Module** and
   **Tools → USB Mode → USB-OTG (TinyUSB)**.
3. Upload, plug the board into the computer and send `/start` to your bot.

> [!WARNING]
> Everything you type goes through Telegram and stays in the chat history. If you send
> passwords, delete those messages afterwards, and never share your bot token.

> [!NOTE]
> Tested only with an ESP32-S3 DevKit on **Debian** computers.

### ☕ Support the project

If this project helped you, consider buying me a coffee:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Buy me a coffee" height="60" width="217"></a>

**Author:** Alexandre Ferreira — [github.com/alexandreafz/alexandreafz](https://github.com/alexandreafz/alexandreafz)

**License:** [MIT](LICENSE). Uses [UniversalTelegramBot](https://github.com/witnessmenow/Universal-Arduino-Telegram-Bot)
(MIT). Not affiliated with or endorsed by Telegram.

---

## Português

### O que é

Um **ESP32-S3** ligado na porta USB de um computador aparece para ele como um **teclado** comum.
Ele se conecta ao seu Wi-Fi e escuta um **bot do Telegram**: cada mensagem que você manda para o
bot é digitada no computador.

Serve para quando o computador ainda não está acessível pela rede, ou não tem acesso remoto
nenhum: dá para digitar no console de texto, trocar de terminal, fazer login ou reiniciar a
máquina pelo celular, de qualquer lugar. Para o computador é só um teclado, então não precisa de
programa nem driver.

### 🌐 Duas versões: português e inglês

O código vem em duas versões, que funcionam exatamente igual. Só muda o idioma: as mensagens do
bot, a ajuda do `/start` e os comentários do código. Escolha uma:

| Versão | Pasta | Sketch |
|---|---|---|
| 🇧🇷 **Português** | raiz do repositório | `esp32-s3-teclado-telegram.ino` |
| 🇺🇸 Inglês | [`english/esp32-s3-telegram-keyboard/`](english/esp32-s3-telegram-keyboard) | `esp32-s3-telegram-keyboard.ino` |

Os comandos são os mesmos nas duas (`echo`, `enter`, `/seq`…). Cada pasta tem o seu próprio
`secrets.example.h`: na versão em inglês, as configurações se chamam `ABNT2_LAYOUT_AT_BOOT` e
`PERSONAL_HELP`.

### ✨ O que ele faz

- **Digita qualquer texto**, inclusive acentos (á, ã, ç…) no layout ABNT2.
- **Teclas especiais**: Enter, Backspace, **Ctrl+Alt+F1…F7** (trocar de terminal) e
  **Ctrl+Alt+Del**.
- **Sequências**: vários comandos numa mensagem só, separados por `;`.
- **Layout americano ou ABNT2**, trocado a qualquer momento com `/us` e `/br`.
- **Só o seu chat** controla o teclado; qualquer outra pessoa recebe "acesso não autorizado".
- **Ignora mensagens antigas**: o que você mandou com o teclado desligado nunca é digitado depois
  de surpresa.
- Conexão **TLS verificada** com o Telegram (o certificado é conferido).
- **Se recupera sozinho**: reconecta ao Wi-Fi e reinicia se travar (watchdog).

### 💬 Comandos

| Mensagem | O que faz |
|---|---|
| `/start` | Mostra a ajuda |
| `echo texto` | Digita `texto` (sem Enter); o bot confirma com ✅ |
| `/seq echo texto; enter` | Executa uma sequência: digita `texto` e aperta Enter |
| `/t1` … `/t7` | Ctrl+Alt+F1 … F7 |
| `/r` | Ctrl+Alt+Del |
| `/us` · `/br` | Layout americano ou ABNT2 |
| `enter` · `backspace` | Aperta essa tecla |
| um caractere (`a`, `7`, `ç`…) | Digita esse caractere |

Texto sem o `echo` não é digitado. Dentro do `/seq`, escreva `\;` para digitar um ponto e vírgula.

**Qual layout?** Ele tem que ser igual ao layout de teclado configurado **no computador**. Em
muitos Linux o console antes do login usa o americano e a área de trabalho usa o ABNT2; troque
com `/us` e `/br` quando precisar. Caracteres como `|`, `/`, `?` e os acentos dependem disso.

### 🔧 O que você precisa

- Uma placa **ESP32-S3** com USB nativo (ex.: ESP32-S3 DevKitC), ligada pela porta **USB** (não
  pela UART).
- **Arduino IDE** com o pacote de placas **esp32** (3.x) e as bibliotecas
  **UniversalTelegramBot** e **ArduinoJson**.
- Um bot do Telegram: converse com o [@BotFather](https://t.me/BotFather), mande `/newbot` e
  copie o token.
  **O teclado precisa de um bot só para ele.** Não use o token de outra placa ou programa:
  o Telegram entrega cada mensagem uma vez só, para quem pedir primeiro, e o teclado às vezes
  ficaria sem a mensagem, sem ✅ e sem erro.
- O ID do seu chat: mande qualquer mensagem para o [@userinfobot](https://t.me/userinfobot).

### 🛒 Onde comprar

| Peça | Link |
|---|---|
| Placa ESP32-S3 com **dois conectores USB-C** | [AliExpress](https://s.click.aliexpress.com/e/_c3AbwGkp) |

O anúncio tem várias opções. Qualquer opção com **dois conectores USB-C** serve (um é o teclado,
o outro serve para energia e gravação): o programa ocupa cerca de 1 MB e não usa PSRAM, então as
menores, como a N8R2, também funcionam. Eu uso a **N16R8**, a placa com que o projeto foi
testado. Evite as opções com **N32** ou terminadas em **V** (ex.: N32R8V): a flash octal delas
precisa de outras configurações de gravação.

**Cabo:** num computador com porta USB-A, use um cabo USB-A → USB-C comum. Num computador com
USB-C ou num celular, um cabo USB-C → USB-C basta (testado com a placa do link acima, sem adaptador
OTG). Use um cabo de dados: alguns cabos baratos só carregam. Se outra placa não ligar com o cabo
USB-C → USB-C, use um adaptador OTG USB-C → USB-A e o cabo comum.

> [!NOTE]
> Este é um link de afiliado: você paga o mesmo preço e eu recebo uma pequena comissão, que
> ajuda a manter o projeto.

### 📥 Instalação

1. Abra a pasta da versão escolhida (para português, a raiz do repositório). Copie o
   `secrets.example.h` dela para **`secrets.h`** na mesma pasta e preencha o Wi-Fi, o token do
   bot e o ID do seu chat. O `secrets.h` está no `.gitignore`, então nunca vai para o git.
2. Na Arduino IDE: **Ferramentas → Placa → ESP32S3 Dev Module** e
   **Ferramentas → USB Mode → USB-OTG (TinyUSB)**.
3. Grave, ligue a placa no computador e mande `/start` para o seu bot.

> [!WARNING]
> Tudo o que você digita passa pelo Telegram e fica no histórico da conversa. Se mandar senhas,
> apague essas mensagens depois, e nunca compartilhe o token do seu bot.

> [!NOTE]
> Testado apenas com um ESP32-S3 DevKit em computadores com **Debian**.

### ☕ Apoie o projeto

Se este projeto foi útil para você, considere me pagar um café:

<a href="https://buymeacoffee.com/alexandreafz"><img src="https://cdn.buymeacoffee.com/buttons/v2/default-yellow.png" alt="Me pague um café" height="60" width="217"></a>

**Autor:** Alexandre Ferreira — [github.com/alexandreafz/alexandreafz](https://github.com/alexandreafz/alexandreafz)

**Licença:** [MIT](LICENSE). Usa a [UniversalTelegramBot](https://github.com/witnessmenow/Universal-Arduino-Telegram-Bot)
(MIT). Não é afiliado nem endossado pelo Telegram.
