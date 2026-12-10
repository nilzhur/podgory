#include <WiFiManager.h>
#include <ESP8266httpUpdate.h>

const uint8_t BTN = 0;
const uint32_t LONG_MS = 3000; //Долгое нажание 3 сек - вызов WiFiManager
const uint32_t SHORT_MS = 25; // Короткое нажание 50 мс - вызов update_github
const uint32_t DEBOUNCE_MS = 20;

//для таймера
uint32_t lastSend = 0;
const uint32_t SEND_INTERVAL = 10000;  // 10 сек

WiFiClientSecure clientS;

volatile uint32_t tPress = 0;
volatile uint32_t tRelease = 0;
volatile bool     pressedNow = false;

void ICACHE_RAM_ATTR btnISR() { // обработка изменения состояния кнопки
  static uint32_t lastEdge = 0;
  uint32_t now = millis();
  if (now - lastEdge < DEBOUNCE_MS) return;   // антидребезг: игнорируем дёрганье < 20 мс
  lastEdge = now;
  
  if (digitalRead(BTN) == LOW) {
    tPress = now;
    pressedNow = true;
  } else {
    tRelease = now;
    pressedNow = false;
  }
}

void enterConfig() {
  WiFiManager wm;
  wm.setConfigPortalTimeout(180);          // 3 минуты на настройку, потом перезагрузка
  if (!wm.startConfigPortal("TempSensor-Setup", "12345678")) {
    ESP.restart();                          // не настроили — рестарт и снова пробуем сохранённую сеть
  }
  // сюда попадаем, если сеть настроена и подключена
}

//----------------Update_github-----------
void update_github() { //HTTP_UPDATE_FAILD Error (-1): HTTP error: connection failed
  Serial.println("---update_github---");
  Serial.printf("размер кучи: %u\n", ESP.getFreeHeap());
  clientS.setInsecure(); // без проверки сертификата
  t_httpUpdate_return ret = ESPhttpUpdate.update(clientS, "https://nilzhur.github.io/podgory/wifiman.bin");
//  ESPhttpUpdate.update(clientS, "https://nilzhur.github.io/podgory/wifiman.bin");
  switch (ret) {
    case HTTP_UPDATE_FAILED: Serial.printf("HTTP_UPDATE_FAILD Error (%d): %s\n", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str()); break;
    case HTTP_UPDATE_NO_UPDATES: Serial.println("HTTP_UPDATE_NO_UPDATES"); break;
    case HTTP_UPDATE_OK: Serial.println("HTTP_UPDATE_OK"); break; //А вот это сообщение не факт, что вы увидите, потому что esp будет перезагружена
    }
}

void sendTemps(){
  Serial.println("sendTemps_updateGithub3");
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("==================");
  pinMode(BTN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(BTN), btnISR, CHANGE);

  WiFiManager wm;
  if (!wm.autoConnect("TempSensor-Setup", "12345678")) {
    // не подключились ни к сохранённой сети, ни через портал — рестарт
    ESP.restart();
  }
}

void loop() {
   //обработка кнопки GPIO0
  static bool longFired = false;
  static bool wasPressed = false;

  bool pressedNowLocal = pressedNow;
   if (pressedNowLocal && !wasPressed) longFired = false;  // новое нажатие — сброс флага
  wasPressed = pressedNowLocal;
  
  if (pressedNow) {
      // длинное нажатие — срабатывает сразу по достижении порога удержания
      if (!longFired && millis() - tPress >= LONG_MS) {
        longFired = true;
        tPress = 0;      // тапы во время портала не сработают после выхода
        enterConfig();   // обработка WiFiManager
      }
    } else if (tPress) {
      // кнопка отпущена — теперь можно решить, что это было
      uint32_t tP = tPress, tR = tRelease;   // снимки от гонки с ISR
      tPress = 0;    // «событие обработано»
      uint32_t held = tR - tP;
      Serial.printf("held=%u longFired=%d heap=%u\n", held, longFired, ESP.getFreeHeap());
      
      if (!longFired && held >= SHORT_MS) {
        update_github();         // короткое нажатие
      }
      longFired = false;         // к следующему нажатию
    }

  // таймер
  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();
    sendTemps();   // Blynk.run() или HTTP-запрос — здесь, в главном потоке
  }

  // ... измерение температуры
}
