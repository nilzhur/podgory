#include <WiFiManager.h>
#include <ESP8266httpUpdate.h>
//MAC 24:62:AB:08:BE:5C - родной

const uint8_t BTN = 0;  //порт кнопки GPIO_0
const uint32_t LONG_MS = 3000; //Долгое нажание 3 сек - вызов WiFiManager
const uint32_t SHORT_MS = 100; // Короткое нажание 100 мсек - вызов update_github

//для таймера
uint32_t lastSend = 0;
const uint32_t SEND_INTERVAL = 10000;  // 10 сек

WiFiClientSecure clientS;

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
//  Serial.printf("размер кучи: %u\n", ESP.getFreeHeap());
  clientS.setInsecure(); // без проверки сертификата
//  t_httpUpdate_return ret = ESPhttpUpdate.update(clientS, "https://nilzhur.github.io/podgory/wifiman.bin");
  ESPhttpUpdate.update(clientS, "https://nilzhur.github.io/podgory/wifiman.bin");
//  switch (ret) {
//    case HTTP_UPDATE_FAILED: Serial.printf("HTTP_UPDATE_FAILD Error (%d): %s\n", ESPhttpUpdate.getLastError(), ESPhttpUpdate.getLastErrorString().c_str()); break;
//    case HTTP_UPDATE_NO_UPDATES: Serial.println("HTTP_UPDATE_NO_UPDATES"); break;
//    case HTTP_UPDATE_OK: Serial.println("HTTP_UPDATE_OK"); break; //А вот это сообщение не факт, что вы увидите, потому что esp будет перезагружена
//    }
}

void sendTemps(){
  Serial.println("sendTemps_updateGithub1");
}

void setup() {
  Serial.begin(115200);
  Serial.println();
  Serial.println("==================");
  pinMode(BTN, INPUT_PULLUP);
 
  WiFiManager wm;
  if (!wm.autoConnect("TempSensor-Setup", "12345678")) {
    // не подключились ни к сохранённой сети, ни через портал — рестарт
    ESP.restart();
  }
}

void loop() {
  //обработка кнопки GPIO0
  static uint32_t tDown = 0;
  bool down = (digitalRead(BTN) == LOW);

  if (down) {
    if (tDown == 0) tDown = millis();          // первое «зажато» — запомнить момент
    } else if (tDown) {                          // кнопка отпущена после удержания
        uint32_t held = millis() - tDown;
        tDown = 0;
        if (held >= LONG_MS) {
          enterConfig();                           // держали 3+ секунд — WiFiManager
        } else if (held >= SHORT_MS) {
            update_github();                         // держали 100 миллисекунд — обновление
          }
        // короче 100 милисекунд — ничего, дребезг и случайные касания отфильтрованы сами
      }

  // таймер
  if (millis() - lastSend >= SEND_INTERVAL) {
    lastSend = millis();
    sendTemps();   // Blynk.run() или HTTP-запрос — здесь, в главном потоке
  }

  // ... измерение температуры
}
