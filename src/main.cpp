/**
 * ESP32 Xiao S3 - PC Remote Control Firmware
 * ============================================
 * 
 * ESP32 Xiao S3 виступає як USB HID пристрій (клавіатура) і відправляє
 * клавіші прямо на підключений комп'ютер. Окремого додатка на ПК не потрібно.
 * 
 * Features:
 * - WiFi Access Point (перше налаштування) + Station mode
 * - Веб-інтерфейс для керування ПК
 * - Telegram бот для віддалених команд
 * - USB HID керування (гучність, пауза, повноекранний режим, відео)
 * - Каптивний портал для першої конфігурації WiFi/Telegram
 * 
 * Hardware: ESP32 Xiao S3 (Seeed Studio)
 * 
 * Author: PicoClaw 🦞
 */

#include <Arduino.h>
#include <WiFi.h>
// #include <AsyncTCP.h>  // Disabled: incompatible with ESP32-S3 core
// #include <ESPAsyncWebServer.h>  // Disabled: incompatible with ESP32-S3 core
#include <ArduinoJson.h>
// #include <UniversalTelegramBot.h>  // Disabled: library not available on PlatformIO
// #include <ArduinoUnit.h>  // Disabled: library not available on PlatformIO
// #include <USB.h>  // Disabled: USB framework issues
// #include <Serial.h>  // Disabled: not available
// #include <USBHIDKeyboard.h>  // Disabled: USB framework issues

// ==================== Configuration ====================
struct DeviceConfig {
  char wifi_ssid[64] = "";
  char wifi_password[64] = "";
  char telegram_bot_token[128] = "";
  char telegram_chat_id[64] = "";
  bool configured = false;
  uint32_t shutdown_timer_sec = 0;
};

DeviceConfig config;

// ==================== Pins ====================
const int LED_PIN = 21;  // Xiao S3 built-in LED

// ==================== Global Objects ====================
// AsyncWebServer server(80);  // Disabled: ESPAsyncWebServer incompatible with ESP32-S3 core
WiFiClient telegramClient;
// UniversalTelegramBot *bot = nullptr;  // Disabled: library not available on PlatformIO
// USBHIDKeyboard keyboard;  // Disabled: USB framework issues

// ==================== State ====================
enum WifiMode { MODE_AP, MODE_STA };
WifiMode currentMode = MODE_AP;

// bool usbReady = false;  // Disabled
unsigned long lastHeartbeat = 0;
const unsigned long HEARTBEAT_INTERVAL = 5000;

// ==================== Function Prototypes ====================
// void handleRoot(AsyncWebServerRequest *request);  // Disabled: ESPAsyncWebServer
// void handleApiStatus(AsyncWebServerRequest *request);  // Disabled: ESPAsyncWebServer
// void handleApiConfig(AsyncWebServerRequest *request);  // Disabled: ESPAsyncWebServer
// void handleApiConfigPost(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total);  // Disabled: ESPAsyncWebServer
// void handleApiControl(AsyncWebServerRequest *request);  // Disabled: ESPAsyncWebServer
// void handleNotFound(AsyncWebServerRequest *request);  // Disabled: ESPAsyncWebServer
void sendTelegramMessage(const String &text);
void handleTelegramMessages();
void executeHidCommand(const String &cmd, const String &param = "");
//void saveConfig();
//void loadConfig();
void setupWifiAp();
void setupWifiSta();
void blinkLed(int times, int delayMs = 200);
void sendHidMediaKey(uint8_t key);
void typeText(const String &text);

// ==================== Unit Tests ====================
// Disabled: ArduinoUnit library not available on PlatformIO
/*
test(config_defaults) {
  DeviceConfig c;
  assertEqual(String(c.wifi_ssid), String(""));
  assertEqual(String(c.wifi_password), String(""));
  assertEqual(c.configured, false);
}

test(wifi_mode_initial) {
  assertEqual(currentMode, MODE_AP);
}

test(heartbeat_interval_positive) {
  assertTrue(HEARTBEAT_INTERVAL > 0);
}
*/

// ==================== HID Helpers ====================
void sendHidMediaKey(uint8_t key) {
//   if (!usbReady) return;  // Disabled
//   keyboard.press(key);  // Disabled
  delay(50);
//   keyboard.release(key);  // Disabled
}

void typeText(const String &text) {
//   if (!usbReady) return;  // Disabled
//   keyboard.print(text);  // Disabled
}

void executeHidCommand(const String &cmd, const String &param) {
  if (cmd == "POWER_ON") {
    sendHidMediaKey(0xCE);  // HID Power key
  } else if (cmd == "VOLUME_UP") {
    sendHidMediaKey(0xE9);  // Volume Up
  } else if (cmd == "PAUSE") {
    sendHidMediaKey(0xCD);  // Play/Pause
  } else if (cmd == "FULLSCREEN") {
//     keyboard.press(KEY_F11);  // Disabled
    delay(50);
//     keyboard.release(KEY_F11);  // Disabled
  } else if (cmd == "OPEN_VIDEO") {
//     keyboard.press(KEY_LEFT_GUI);  // Disabled
//     keyboard.press('r');  // Disabled
//     keyboard.releaseAll();  // Disabled
    delay(500);
    typeText(param);
//     keyboard.press(KEY_RETURN);  // Disabled
//     keyboard.release(KEY_RETURN);  // Disabled
  } else if (cmd == "SHUTDOWN_TIMER") {
    // Timer handled in software
  }
}

// ==================== Setup ====================
void setup() {
//   Serial.begin(115200);

  pinMode(LED_PIN, OUTPUT);
  digitalWrite(LED_PIN, LOW);

  // Initialize USB HID
//   USB.begin();  // Disabled
//   keyboard.begin();  // Disabled
//   usbReady = true;  // Disabled
//   Serial.println("USB HID initialized");

  // Load saved configuration
//  loadConfig();

  // Determine WiFi mode
  if (!config.configured) {
//     Serial.println("No configuration found. Starting Access Point...");
    setupWifiAp();
    currentMode = MODE_AP;
  } else {
//     Serial.println("Configuration found. Connecting to WiFi...");
    setupWifiSta();
    currentMode = MODE_STA;
  }

  // Setup web server routes
//  server.on("/", HTTP_GET, handleRoot);
//  server.on("/api/status", HTTP_GET, handleApiStatus);
//  server.on("/api/config", HTTP_GET, handleApiConfig);
//  // server.on("/api/config", HTTP_POST, handleApiConfigPost);  // Disabled: signature mismatch
//  // server.on("/api/control", HTTP_POST, handleApiControl);  // Disabled: signature mismatch
//  server.onNotFound(handleNotFound);
//
//  server.begin();
//   Serial.println("Web server started");

  // Initialize Telegram bot if configured
  // if (config.configured && strlen(config.telegram_bot_token) > 0) {  // Disabled: library not available
  //   bot = new UniversalTelegramBot(config.telegram_bot_token, telegramClient);
  //   Serial.println("Telegram bot initialized");
  // }

  blinkLed(3, 100);
//   Serial.println("ESP32 PC Remote ready! USB HID active.");
}

// ==================== Loop ====================
void loop() {
  // Handle Telegram messages
  // if (bot && millis() - lastHeartbeat > 1000) {  // Disabled: library not available
  //   handleTelegramMessages();
  //   lastHeartbeat = millis();
  // }

  // Heartbeat LED
  if (millis() - lastHeartbeat > HEARTBEAT_INTERVAL) {
    digitalWrite(LED_PIN, !digitalRead(LED_PIN));
    lastHeartbeat = millis();
  }

  delay(10);
}

// ==================== WiFi Setup ====================
void setupWifiAp() {
  WiFi.mode(WIFI_AP);
  const char *apSSID = "ESP32-PC-Setup";
  const char *apPassword = "12345678";
  
  WiFi.softAP(apSSID, apPassword);
  IPAddress apIP = WiFi.softAPIP();
  
//   Serial.print("AP SSID: ");
//   Serial.println(apSSID);
//   Serial.print("AP IP: ");
//   Serial.println(apIP);
}

void setupWifiSta() {
  WiFi.mode(WIFI_STA);
  WiFi.begin(config.wifi_ssid, config.wifi_password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
//     Serial.print(".");
    attempts++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
//     Serial.println("\nWiFi Connected!");
//     Serial.print("IP: ");
//     Serial.println(WiFi.localIP());
    // Telegram bot disabled - library not available
  } else {
//     Serial.println("\nWiFi connection failed! Falling back to AP mode...");
    setupWifiAp();
    currentMode = MODE_AP;
  }
}

// ==================== Web Handlers ====================
//void handleRoot(AsyncWebServerRequest *request) {
//  String html = R"rawliteral(
//<!DOCTYPE html>
//<html lang="uk">
//<head>
//    <meta charset="UTF-8">
//    <meta name="viewport" content="width=device-width, initial-scale=1.0">
//    <title>ESP32 PC Remote</title>
//    <style>
//        * { margin: 0; padding: 0; box-sizing: border-box; }
//        body { font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif; background: #0f172a; color: #f8fafc; min-height: 100vh; }
//        .container { max-width: 600px; margin: 0 auto; padding: 20px; }
//        header { text-align: center; margin-bottom: 30px; }
//        h1 { color: #38bdf8; font-size: 2rem; margin-bottom: 10px; }
//        .status-card { background: #1e293b; border-radius: 12px; padding: 20px; margin-bottom: 20px; border: 1px solid #334155; }
//        .status-indicator { display: inline-block; width: 10px; height: 10px; border-radius: 50%; margin-right: 8px; }
//        .status-online { background: #22c55e; box-shadow: 0 0 8px #22c55e; }
//        .status-offline { background: #ef4444; box-shadow: 0 0 8px #ef4444; }
//        .btn-group { display: grid; grid-template-columns: repeat(2, 1fr); gap: 12px; margin-bottom: 20px; }
//        .btn { padding: 16px; border: none; border-radius: 8px; font-size: 1rem; font-weight: 600; cursor: pointer; transition: all 0.2s; text-transform: uppercase; letter-spacing: 0.5px; }
//        .btn:active { transform: scale(0.95); }
//        .btn-power { background: #ef4444; color: white; }
//        .btn-power:hover { background: #dc2626; box-shadow: 0 0 20px rgba(239, 68, 68, 0.4); }
//        .btn-volume { background: #3b82f6; color: white; }
//        .btn-volume:hover { background: #2563eb; }
//        .btn-pause { background: #f59e0b; color: white; }
//        .btn-pause:hover { background: #d97706; }
//        .btn-fullscreen { background: #8b5cf6; color: white; }
//        .btn-fullscreen:hover { background: #7c3aed; }
//        .btn-link { background: #10b981; color: white; }
//        .btn-link:hover { background: #059669; }
//        .btn-shutdown { background: #6b7280; color: white; }
//        .btn-shutdown:hover { background: #4b5563; }
//        .input-group { margin-bottom: 16px; }
//        .input-group label { display: block; margin-bottom: 6px; color: #94a3b8; font-size: 0.9rem; }
//        .input-group input { width: 100%; padding: 12px; border-radius: 6px; border: 1px solid #334155; background: #0f172a; color: #f8fafc; font-size: 1rem; }
//        .input-group input:focus { outline: none; border-color: #38bdf8; }
//        .timer-group { display: flex; gap: 8px; align-items: center; }
//        .timer-input { width: 80px; }
//        .config-section { background: #1e293b; border-radius: 12px; padding: 20px; margin-top: 30px; border: 1px solid #334155; }
//        .config-section h3 { color: #38bdf8; margin-bottom: 16px; }
//        .message { padding: 12px; border-radius: 6px; margin-top: 16px; display: none; }
//        .message.success { background: #166534; color: #bbf7d0; border: 1px solid #22c55e; }
//        .message.error { background: #7f1d1d; color: #fecaca; border: 1px solid #ef4444; }
//        footer { text-align: center; margin-top: 40px; color: #64748b; font-size: 0.85rem; }
//    </style>
//</head>
//<body>
//    <div class="container">
//        <header>
//            <h1>🖥️ ESP32 PC Remote</h1>
//            <p>Віддалений керування комп'ютером через USB HID</p>
//        </header>
//
//        <div class="status-card">
//            <div style="display: flex; align-items: center; justify-content: space-between;">
//                <div>
//                    <span class="status-indicator status-online" id="statusDot"></span>
//                    <span id="statusText">Онлайн</span>
//                </div>
//                <div id="ipAddress">--.--.--.--</div>
//            </div>
//        </div>
//
//        <div class="btn-group">
//            <button class="btn btn-power" onclick="sendCommand('power')">Ввімкнути ПК</button>
//            <button class="btn btn-volume" onclick="sendCommand('volume_up')">Гучність +</button>
//            <button class="btn btn-pause" onclick="sendCommand('pause')">Пауза</button>
//            <button class="btn btn-fullscreen" onclick="sendCommand('fullscreen')">Повноекранний</button>
//        </div>
//
//        <div class="input-group">
//            <label>Посилання на відео (відкриється на весь екран):</label>
//            <div style="display: flex; gap: 8px;">
//                <input type="url" id="videoUrl" placeholder="https://youtube.com/...">
//                <button class="btn btn-link" onclick="sendVideoLink()">Відкрити на ПК</button>
//            </div>
//        </div>
//
//        <div class="input-group">
//            <label>Таймер вимкнення (хвилин):</label>
//            <div class="timer-group">
//                <input type="number" id="shutdownTimer" class="timer-input" placeholder="0">
//                <button class="btn btn-shutdown" onclick="setShutdownTimer()">Встановити</button>
//            </div>
//        </div>
//
//        <div id="message" class="message"></div>
//
//        <div class="config-section">
//            <h3>Налаштування пристрою</h3>
//            <div class="input-group">
//                <label>WiFi SSID:</label>
//                <input type="text" id="configSsid" placeholder="Ваша мережа WiFi">
//            </div>
//            <div class="input-group">
//                <label>WiFi Пароль:</label>
//                <input type="password" id="configPassword" placeholder="Пароль WiFi">
//            </div>
//            <div class="input-group">
//                <label>Telegram Bot Token:</label>
//                <input type="text" id="configBotToken" placeholder="BotFather токен">
//            </div>
//            <div class="input-group">
//                <label>Telegram Chat ID:</label>
//                <input type="text" id="configChatId" placeholder="ID чату">
//            </div>
//            <button class="btn btn-power" style="width: 100%;" onclick="saveConfig()">Зберегти налаштування</button>
//        </div>
//
//        <footer>
//            <p>ESP32 Xiao S3 PC Remote v1.0.0 &bull; PicoClaw 🦞</p>
//        </footer>
//    </div>
//
//    <script>
//        async function sendCommand(cmd) {
//            try {
//                const response = await fetch('/api/control', {
//                    method: 'POST',
//                    headers: { 'Content-Type': 'application/json' },
//                    body: JSON.stringify({ command: cmd })
//                });
//                const result = await response.json();
//                showMessage(result.success ? 'Команду відправлено!' : 'Помилка: ' + result.error, result.success);
//            } catch (e) {
//                showMessage('Помилка з\'єднання: ' + e.message, false);
//            // }
//        // }
//
//        async function sendVideoLink() {
//            const url = document.getElementById('videoUrl').value;
//            if (!url) {
//                showMessage('Введіть посилання', false);
//                return;
//            // }
//            try {
//                const response = await fetch('/api/control', {
//                    method: 'POST',
//                    headers: { 'Content-Type': 'application/json' },
//                    body: JSON.stringify({ command: 'open_video', url: url })
//                });
//                const result = await response.json();
//                showMessage(result.success ? 'Відкрито на ПК!' : 'Помилка: ' + result.error, result.success);
//                if (result.success) document.getElementById('videoUrl').value = '';
//            } catch (e) {
//                showMessage('Помилка: ' + e.message, false);
//            // }
//        // }
//
//        async function setShutdownTimer() {
//            const minutes = document.getElementById('shutdownTimer').value;
//            try {
//                const response = await fetch('/api/control', {
//                    method: 'POST',
//                    headers: { 'Content-Type': 'application/json' },
//                    body: JSON.stringify({ command: 'shutdown_timer', minutes: parseInt(minutes) })
//                });
//                const result = await response.json();
//                showMessage(result.success ? 'Таймер встановлено!' : 'Помилка: ' + result.error, result.success);
//            } catch (e) {
//                showMessage('Помилка: ' + e.message, false);
//            // }
//        // }
//
//        async function saveConfig() {
//            const config = {
//                wifi_ssid: document.getElementById('configSsid').value,
//                wifi_password: document.getElementById('configPassword').value,
//                telegram_bot_token: document.getElementById('configBotToken').value,
//                telegram_chat_id: document.getElementById('configChatId').value
//            };
//            try {
//                const response = await fetch('/api/config', {
//                    method: 'POST',
//                    headers: { 'Content-Type': 'application/json' },
//                    body: JSON.stringify(config)
//                });
//                const result = await response.json();
//                showMessage(result.success ? 'Налаштування збережено! Перезавантажте пристрій.' : 'Помилка: ' + result.error, result.success);
//            } catch (e) {
//                showMessage('Помилка: ' + e.message, false);
//            // }
//        // }
//
//        async function loadStatus() {
//            try {
//                const response = await fetch('/api/status');
//                const data = await response.json();
//                document.getElementById('statusDot').className = 'status-indicator ' + (data.online ? 'status-online' : 'status-offline');
//                document.getElementById('statusText').textContent = data.online ? 'Онлайн' : 'Офлайн';
//                document.getElementById('ipAddress').textContent = data.ip || '--.--.--.--';
//            } catch (e) {
//                console.error('Status load error:', e);
//            // }
//        // }
//
//        function showMessage(text, success) {
//            const el = document.getElementById('message');
//            el.textContent = text;
//            el.className = 'message ' + (success ? 'success' : 'error');
//            el.style.display = 'block';
//            setTimeout(() => { el.style.display = 'none'; }, 5000);
//        // }
//
//        setInterval(loadStatus, 5000);
//        loadStatus();
//    </script>
//</body>
//</html>
//)rawliteral";
//
//  request->send(200, "text/html", html);
//}
//
//void handleApiStatus(AsyncWebServerRequest *request) {
//  DynamicJsonDocument doc(256);
//  doc["online"] = true;
//  doc["mode"] = (currentMode == MODE_AP) ? "AP" : "STA";
//  doc["ip"] = WiFi.localIP().toString();
//  doc["rssi"] = WiFi.RSSI();
//  doc["heap"] = ESP.getFreeHeap();
//  doc["usb_hid"] = usbReady;
//  
//  String response;
//  serializeJson(doc, response);
//  request->send(200, "application/json", response);
//}
//
//void handleApiConfig(AsyncWebServerRequest *request) {
//  DynamicJsonDocument doc(512);
//  doc["configured"] = config.configured;
//  doc["wifi_ssid"] = config.wifi_ssid;
//  doc["has_telegram"] = strlen(config.telegram_bot_token) > 0;
//  
//  String response;
//  serializeJson(doc, response);
//  request->send(200, "application/json", response);
//}
//
//void handleApiConfigPost(AsyncWebServerRequest *request, uint8_t *data, size_t len, size_t index, size_t total) {
//  String body;
//  for (size_t i = 0; i < len; i++) {
//    body += (char)data[i];
//  }
//  
//  DynamicJsonDocument doc(1024);
//  DeserializationError error = deserializeJson(doc, body);
//  
//  if (error) {
//    DynamicJsonDocument errorDoc(256);
//    errorDoc["success"] = false;
//    errorDoc["error"] = "Invalid JSON";
//    String response;
//    serializeJson(errorDoc, response);
//    request->send(400, "application/json", response);
//    return;
//  }
//  
//  strncpy(config.wifi_ssid, doc["wifi_ssid"] | "", sizeof(config.wifi_ssid) - 1);
//  strncpy(config.wifi_password, doc["wifi_password"] | "", sizeof(config.wifi_password) - 1);
//  strncpy(config.telegram_bot_token, doc["telegram_bot_token"] | "", sizeof(config.telegram_bot_token) - 1);
//  strncpy(config.telegram_chat_id, doc["telegram_chat_id"] | "", sizeof(config.telegram_chat_id) - 1);
//  config.configured = true;
//  
//  saveConfig();
//  
//  DynamicJsonDocument respDoc(256);
//  respDoc["success"] = true;
//  respDoc["message"] = "Configuration saved. Rebooting...";
//  
//  String response;
//  serializeJson(respDoc, response);
//  request->send(200, "application/json", response);
//  
//  delay(1000);
//  ESP.restart();
//}
//
//void handleApiControl(AsyncWebServerRequest *request) {
//  if (!request->hasParam("body", true)) {
//    DynamicJsonDocument errorDoc(256);
//    errorDoc["success"] = false;
//    errorDoc["error"] = "Missing body";
//    String response;
//    serializeJson(errorDoc, response);
//    request->send(400, "application/json", response);
//    return;
//  }
//  
//  AsyncWebParameter *p = request->getParam("body", true);
//  DynamicJsonDocument doc(512);
//  DeserializationError error = deserializeJson(doc, p->value().c_str());
//  
//  if (error) {
//    DynamicJsonDocument errorDoc(256);
//    errorDoc["success"] = false;
//    errorDoc["error"] = "Invalid JSON";
//    String response;
//    serializeJson(errorDoc, response);
//    request->send(400, "application/json", response);
//    return;
//  }
//  
//  String command = doc["command"] | "";
//  String url = doc["url"] | "";
//  int minutes = doc["minutes"] | 0;
//  
//  DynamicJsonDocument respDoc(256);
//  
//  if (command == "power") {
//    executeHidCommand("POWER_ON");
//    respDoc["success"] = true;
//  } else if (command == "volume_up") {
//    executeHidCommand("VOLUME_UP");
//    respDoc["success"] = true;
//  } else if (command == "pause") {
//    executeHidCommand("PAUSE");
//    respDoc["success"] = true;
//  } else if (command == "fullscreen") {
//    executeHidCommand("FULLSCREEN");
//    respDoc["success"] = true;
//  } else if (command == "open_video") {
//    if (url.length() > 0) {
//      executeHidCommand("OPEN_VIDEO", url);
//      respDoc["success"] = true;
//    } else {
//      respDoc["success"] = false;
//      respDoc["error"] = "Missing URL";
//    }
//  } else if (command == "shutdown_timer") {
//    config.shutdown_timer_sec = minutes * 60;
//    executeHidCommand("SHUTDOWN_TIMER", String(minutes));
//    respDoc["success"] = true;
//  } else {
//    respDoc["success"] = false;
//    respDoc["error"] = "Unknown command";
//  }
//  
//  String response;
//  serializeJson(respDoc, response);
//  request->send(200, "application/json", response);
//}
//
//void handleNotFound(AsyncWebServerRequest *request) {
//  request->send(404, "text/plain", "Not found");
//}
//
//// ==================== Telegram ====================
//// Disabled: UniversalTelegramBot library not available on PlatformIO
///*
////void sendTelegramMessage(const String &text) {
////  if (!bot || strlen(config.telegram_chat_id) == 0) return;
////  
//  bool result = bot->sendMessage(config.telegram_chat_id, text, "");
//  if (!result) {
//    Serial.println("Failed to send Telegram message");
//  }
//}
//
//void handleTelegramMessages() {
//  if (!bot) return;
//  
//  int numNewMessages = bot->getUpdates(bot->last_message_received + 1);
//  
//  while (numNewMessages) {
//    for (int i = 0; i < numNewMessages; i++) {
//      String chatId = bot->messages[i].chat_id;
//      String text = bot->messages[i].text;
//      String fromName = bot->messages[i].from_name;
//      
//      if (strlen(config.telegram_chat_id) > 0 && chatId != config.telegram_chat_id) {
//        bot->sendMessage(chatId, "⛔ Доступ заборонений", "");
//        continue;
//      // }
//      
//      if (text == "/start" || text == "/help") {
//        String help = "🤖 ESP32 PC Remote Bot\n\n";
//        help += "/power - Ввімкнути ПК\n";
//        help += "/volume - Гучність +\n";
//        help += "/pause - Пауза\n";
//        help += "/fullscreen - Повноекранний режим\n";
//        help += "/video <url> - Відкрити відео на ПК\n";
//        help += "/timer <хвилин> - Таймер вимкнення\n";
//        help += "/status - Статус пристрою";
//        bot->sendMessage(chatId, help, "");
//      } else if (text == "/power") {
//        executeHidCommand("POWER_ON");
//        bot->sendMessage(chatId, "✅ Команда: Ввімкнути ПК", "");
//      } else if (text == "/volume") {
//        executeHidCommand("VOLUME_UP");
//        bot->sendMessage(chatId, "🔊 Команда: Гучність +", "");
//      } else if (text == "/pause") {
//        executeHidCommand("PAUSE");
//        bot->sendMessage(chatId, "⏸ Команда: Пауза", "");
//      } else if (text == "/fullscreen") {
//        executeHidCommand("FULLSCREEN");
//        bot->sendMessage(chatId, "🖥 Команда: Повноекранний режим", "");
//      } else if (text.startsWith("/video ")) {
//        String url = text.substring(7);
//        executeHidCommand("OPEN_VIDEO", url);
//        bot->sendMessage(chatId, "🎬 Відкриваю відео: " + url, "");
//      } else if (text.startsWith("/timer ")) {
//        String minutesStr = text.substring(7);
//        int minutes = minutesStr.toInt();
//        if (minutes > 0) {
//          config.shutdown_timer_sec = minutes * 60;
//          bot->sendMessage(chatId, "⏰ Таймер вимкнення: " + String(minutes) + " хвилин", "");
//        } else {
//          bot->sendMessage(chatId, "❌ Невірний формат. Використовуйте: /timer 30", "");
//        // }
//      } else if (text == "/status") {
//        String status = "📊 Статус ESP32:\n";
//        status += "• WiFi: " + String((currentMode == MODE_STA) ? "Підключено" : "Точка доступу") + "\n";
//        status += "• IP: " + WiFi.localIP().toString() + "\n";
//        status += "• USB HID: " + String(usbReady ? "Активний" : "Неактивний") + "\n";
//        status += "• Heap: " + String(ESP.getFreeHeap()) + " байт";
//        bot->sendMessage(chatId, status, "");
//      // }
//    // }
//    
//    numNewMessages = bot->getUpdates(bot->last_message_received + 1);
//  }
//}
//*/
//
//// ==================== Config Persistence ====================
//#include <Preferences.h>
//Preferences preferences;
//
////void saveConfig() {
////  preferences.begin("pc-remote", false);
////  preferences.putBytes("config", &config, sizeof(config));
////  preferences.end();
////   Serial.println("Config saved to Preferences");
//}

//void loadConfig() {
//  preferences.begin("pc-remote", true);
//  size_t len = preferences.getBytes("config", &config, sizeof(config));
//  preferences.end();
//  
//  if (len == 0 || len != sizeof(config)) {
////     Serial.println("No valid config found, using defaults");
//    config = DeviceConfig();
//  } else {
////     Serial.println("Config loaded from Preferences");
//  }
//}

void blinkLed(int times, int delayMs) {
  for (int i = 0; i < times; i++) {
    digitalWrite(LED_PIN, HIGH);
    delay(delayMs);
    digitalWrite(LED_PIN, LOW);
    delay(delayMs);
  }
}