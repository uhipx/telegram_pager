#include <Wire.h>
#include <LiquidCrystal_I2C.h>     //библиотека для работы дисплея
#include <ESP8266WiFi.h>           //http://arduino.esp8266.com/stable/package_esp8266com_index.json файл/настройки/Дополнительные ссылки менеджера плат
#include <WiFiClientSecure.h>      // инструменты/плата/менеджер плат в поиске ESP8266 и качаете
#include <UniversalTelegramBot.h>  //библиотека для работы телеграм бота https://t.me/BotFather

// Настройки Wi-Fi
const char* ssid = "yourSSID";           //название wifi
const char* password = "yourPASSWORD";   //пароль wifi

// Настройки Telegram Bot
const char* botToken = "yourAPI";        //API который дал botfather https://t.me/BotFather

// Настройки дисплея
const int lcdAddress = 0x27;  // Адрес I2C дисплея
const int lcdColumns = 16;    // Количество столбцов
const int lcdRows = 2;        // Количество строк
LiquidCrystal_I2C lcd(lcdAddress, lcdColumns, lcdRows);

WiFiClientSecure client;
UniversalTelegramBot bot(botToken, client);

int lastUpdateId = 0;
unsigned long lastMessageTime = 0;
bool scrollingMessage = false;
String currentMessage = "";

void setup() {
  Serial.begin(115200);

  // Инициализация дисплея
  lcd.init();       // Инициализация дисплея
  lcd.backlight();  // Включение подсветки

  // Отображение "Connecting..."
  lcd.setCursor(0, 0);
  lcd.print("Connecting Wi-Fi...");
  lcd.setCursor(0, 1);        //удалить если не нужно
    lcd.print("yourSSID");    //название wifi(опционально, удалить две строчки 1 и эта

  // Подключение к Wi-Fi
  WiFi.begin(ssid, password);
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    attempts++;
  }

  // Проверка подключения и отображение статуса
  if (WiFi.status() == WL_CONNECTED) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connected!");
    delay(3000);
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Telegram Pager");
    lcd.setCursor(0, 1);
    lcd.print("Wait message"); //  вместо Wait message можете вписать ник бота (если не длиннее 16 символов)  
  } else {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Connection Fail");
    delay(3000);
    return;
  }

  // Настройка клиента для работы с Telegram
  client.setInsecure(); // Обход проверки сертификата
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    // Получаем обновления
    int numUpdates = bot.getUpdates(lastUpdateId);

    // Если есть новые обновления
    if (numUpdates > 0) {
      for (int i = 0; i < numUpdates; i++) {
        String message = bot.messages[i].text; // Получаем текст сообщения
        String chatId = String(bot.messages[i].chat_id); // Получаем chat_id

        if (message.startsWith("/start")) {
          String response = WiFi.status() == WL_CONNECTED ? "Pager connected" : "Not connected"; // Not connected глупо так как пейджер не отправит сообщение потому что не в сети
          bot.sendMessage(chatId, response, "");
        } else if (message.startsWith("/message ")) {
          currentMessage = message.substring(9); // Извлекаем текст сообщения после "/message "
          lcd.clear();
          lcd.backlight();
          lastMessageTime = millis();
          scrollingMessage = currentMessage.length() > 32;

          if (!scrollingMessage) {
            lcd.setCursor(0, 0);
            lcd.print(currentMessage.substring(0, min((int)currentMessage.length(), 16)));
            lcd.setCursor(0, 1);
            lcd.print(currentMessage.substring(16, min((int)currentMessage.length(), 32)));
          }
        } else {
          lcd.clear();
          lcd.setCursor(0, 0);
          lcd.print("Invalid command");
        }

        lastUpdateId = bot.messages[i].update_id + 1;
      }
    }

    if (scrollingMessage) {
      unsigned long currentMillis = millis();
      if (currentMillis - lastMessageTime < 60000) {  // Бегущая строка в течение минуты
        scrollText(currentMessage);
      } else {
        scrollingMessage = false;
        lcd.noBacklight(); // Отключаем подсветку через минуту
      }
    }
  } else {
    Serial.println("WiFi not connected");
  }
  delay(1000);
}

void scrollText(String msg) {
  int len = msg.length();
  for (int i = 0; i < len; i++) {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print(msg.substring(i, min(i + 16, len)));
    delay(500);  // Задержка для медленной прокрутки
  }
}
