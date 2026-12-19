#include <Arduino.h>
#include <setting.h>

//Рассчет md5 ключа api для narodmon обязательный параметр для GET запроса
void md5(char * apimd5) {
  unsigned char * hash = MD5::make_hash(apimd5);
  char * md5str = MD5::make_digest(hash, 16);
  strlcpy(mydata.NarodmoonApiMD5, md5str, sizeof(mydata.NarodmoonApiMD5));
  free(hash);   // make_hash/make_digest выделяют память через malloc
  free(md5str);
}
//Функция возврата десятичного представления символа
uint8_t getCharCode(char symb) {
  if (symb < 32 || symb > 176) return 0;
  if (symb >= 97 && symb <= 175) {
    if (symb <= 122) symb -= 32; // to lowercase
    else symb -= 26; // 123..126       
  }
  if (symb == 176) symb -= 75;
  return pgm_read_byte(_segCharMap + (symb - 32));
}

// Синхронизация с NTP. Время меняем только при настоящем ответе сервера
// (раньше при неудачном запросе выставлялось время эпохи 0 + часовой пояс, напр. 07:00).
// force — запросить сервер, даже если интервал обновления ещё не прошёл.
bool TimeUpdate(bool force = false) {
  if (WiFi.status() != WL_CONNECTED) return false;
  if (ntpMutex) xSemaphoreTake(ntpMutex, portMAX_DELAY);
  if (!ntp_begun) { timeClient.begin(); ntp_begun = true; }
  bool ok = (force || !time_synced) ? timeClient.forceUpdate() : timeClient.update();
  // защита от мусорного пакета: UTC должно быть позже 2023 года
  if (ok && timeClient.getEpochTime() - 3600L * mydata.GMT < 1700000000UL) ok = false;
  if (ok) {
    hour = timeClient.getHours();
    minute = timeClient.getMinutes();
    second = timeClient.getSeconds();
  }
  if (ntpMutex) xSemaphoreGive(ntpMutex);
  if (ok && !time_synced) {
    time_synced = true;
    log_add('I', "NTP time %02d:%02d:%02d", hour, minute, second);
  }
  return ok;
}
void ValueTempUpdate() {
  if (mydata.displaytemperature == 0) TempValue = bmetemperature;
  if (mydata.displaytemperature == 1) TempValue = narodtemperature;
  if (mydata.displaytemperature == 2) TempValue = optemperature;
}
//обновляем часовой пояс 
void NTPClientUpdate(bool force = false) {
  timeClient.setPoolServerName(mydata.NTPserver);
  timeClient.setTimeOffset(3600 * mydata.GMT);
  TimeUpdate(force);
}

String httpGETRequest(const char * serverName) {
  HTTPClient http;
  String a;
  http.begin(serverName);
  http.setConnectTimeout(5000); // не висеть ~20 с, если сервис недоступен
  http.setTimeout(5000);
  //if (!http.connected()) return a;
  int httpResponseCode = http.GET();
  
  String payload = "{}";
  if (httpResponseCode == HTTP_CODE_OK) {
    payload = http.getString();
  } else { 
    http.end();
   return a;
  }
  // Free resources
  http.end();
  return payload;
}

#include "getCrypto.h"
#include "getTemp.h"
#include "calcTime.h"

void ScanWiFi(){
  WiFI_List = "";
  int n = WiFi.scanNetworks();
  for (int i = 0; i < n; ++i)
  {
    WiFI_List += WiFi.SSID(i);
    if (i < n - 1)
      WiFI_List += ",";
    // delay(10);
  }
  WiFi.scanDelete();
}

// Если SSID в настройках потерян — берём последнюю сеть, которую ESP32 сам хранит в NVS
// (WiFi.begin(ssid, pass) по умолчанию сохраняет её туда)
void restoreWiFiFromNVS() {
  wifi_config_t conf;
  if (esp_wifi_get_config(WIFI_IF_STA, &conf) != ESP_OK || conf.sta.ssid[0] == 0) return;
  char s[33], p[65];
  memcpy(s, conf.sta.ssid, 32); s[32] = 0;
  memcpy(p, conf.sta.password, 64); p[64] = 0;
  strlcpy(mydata.ssid, s, sizeof(mydata.ssid));
  strlcpy(mydata.pass, p, sizeof(mydata.pass));
  if (strlen(p) >= sizeof(mydata.pass)) log_add('W', "NVS WiFi password too long for settings");
  data.updateNow();
  log_add('W', "WiFi credentials restored from NVS: %s", mydata.ssid);
}

bool initWiFi() { //Функция инициализации wifi
  WiFi.mode(WIFI_STA);
  if (mydata.ssid[0] == '\0') restoreWiFiFromNVS();
  if (mydata.ssid[0] == '\0') { // пустой SSID (раньше сравнивался указатель, условие было всегда ложным)
    Serial.println("Не определен SSID ");
    return false;
  }

  // localIP.fromString(ip.c_str());
  // localGateway.fromString(gateway.c_str());

  /*
    if (!WiFi.config(localIP, localGateway, subnet)){
      Serial.println("STA Failed to configure");
      return false;
    }
  */
  // Сканирование сетей (2–3 с) при загрузке больше не делаем: оно нужно только
  // для списка в настройках — выполняется при неудачном подключении и по кнопке «Скан»
  WiFi.setAutoReconnect(true);
  WiFi.begin(mydata.ssid, mydata.pass);
  Serial.println("Подключаемся к WiFi...");

  unsigned long currentMillis = millis();
  previousMillis = currentMillis;
  //Если в течении 10сек нет подключения к вайфай создаем точку доступа
  while (WiFi.status() != WL_CONNECTED) {
    currentMillis = millis();
    if (currentMillis - previousMillis >= 10000) {
      Serial.println("Ошибка подключения к WIFI");
      return false;
    }
    delay(50);
  }
  ///WiFi.
  Serial.println(WiFi.localIP());
  return true;
}
void ConnectionToServices() {
  NTPClientUpdate();
  if (strlen(mydata.owMapApiKey) > 0 && strlen(mydata.owCity) > 0) getTemp2(0);
  getCrypto();
  if (strlen(mydata.NarodmoonApi) > 0 && strlen(mydata.NarodmoonID) > 0) getTemp2(1);
}
//Инициализация WiFI
void WiFiConnect_APcreate() {
  if (initWiFi()) {
    Serial.println("WiFi успешно подключен");
    // Сразу только время; погоду, курсы и narodmon Task0 запросит в фоне,
    // чтобы индикаторы не ждали ~20 с окончания setup()
    NTPClientUpdate(true);
    cryptoCount = 5;
    ap_show_scroll = false;
  } else {
    // запускаем точку доступа если нет подключения
    Serial.println("WiFi не подключен, создаем точку");
    ScanWiFi(); // список сетей для настройки через 13-AP
    // AP_STA: точка 13-AP для настройки + STA продолжает попытки подключения
    // (Task1 повторяет WiFi.begin и сам выключит точку, когда WiFi появится)
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP("13-AP");
    if (mydata.ssid[0]) WiFi.begin(mydata.ssid, mydata.pass);
    wifi_dc_state = true;
    IPAddress IP = WiFi.softAPIP();
    Serial.print("AP IP address: ");
    Serial.println(IP);
    timerTIME.stop();
    //mydata.display=4;

    ap_show_scroll = true;
    ap_scroll_pos = 0;

    Serial.println(lost.length());
  }
}

void OtaUpdate() {
  //Обновление по воздуху   
  ArduinoOTA.setHostname("iv13-clock");

  ArduinoOTA.onStart([]() {
      String type;
      if (ArduinoOTA.getCommand() == U_FLASH)
        type = "sketch";
      else // U_SPIFFS
        type = "filesystem";

      // NOTE: if updating SPIFFS this would be the place to unmount SPIFFS using SPIFFS.end()
      Serial.println("Start updating " + type);
    })
    .onEnd([]() {
      Serial.println("\nEnd");
    })
    .onProgress([](unsigned int progress, unsigned int total) {
      Serial.printf("Progress: %u%%\r", (progress / (total / 100)));
    })
    .onError([](ota_error_t error) {
      Serial.printf("Error[%u]: ", error);
      if (error == OTA_AUTH_ERROR) Serial.println("Auth Failed");
      else if (error == OTA_BEGIN_ERROR) Serial.println("Begin Failed");
      else if (error == OTA_CONNECT_ERROR) Serial.println("Connect Failed");
      else if (error == OTA_RECEIVE_ERROR) Serial.println("Receive Failed");
      else if (error == OTA_END_ERROR) Serial.println("End Failed");
    });

  ArduinoOTA.begin();

  Serial.println("Ready");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());
  //Обновление по воздуху 
}
//переводим символы из char в десятичные
void set_dec_buffer() {
  if (seg_anim_active) return;
  for (byte i = 0; i <= 5; i++) {
    dec_buffer[i] = getCharCode(buffer[i]);
  }
}

void DisplayTimeUpdate() {
  if (!time_synced) { // время ещё не получено — прочерки вместо неверного времени
    strcpy(textbuffer, mydata.seconds_switch ? "------" : " ---- ");
    return;
  }
  if (mydata.seconds_switch) {
    sprintf_P(textbuffer, (PGM_P) F("%02d%02d%02d"), hour, minute, second);
  } else {
    // numbers+=hour;
    // numbers+=minute;
    // int len=numbers.length()+1;
    // numbers.toCharArray(textbuffer, len);
    //sprintf_P(buffer,PSTR( "The column header is %S") ,(char)text2);
    sprintf_P(textbuffer, (PGM_P) F(" %02d%02d "), hour, minute);
  }
}

// Источник показывается в списке автопоказа?
// Группы, которых нет (BME280 не найден, OWM не настроен), не показываются; narodmon — по числу найденных.
bool srcIncluded(byte k) {
  if (k >= SRC_BME_T && k <= SRC_BME_ALT) return bme_ok;
  if (k >= SRC_OWM_T && k <= SRC_OWM_H) return mydata.owMapApiKey[0] && mydata.owCity[0];
  if (k >= SRC_NAROD) return k - SRC_NAROD < narod_count;
  return true;
}

// Собирает два выровненных списка: значения для индикаторов и подписи для веб-интерфейса.
// Индекс 0 — «нет». Вызывается из Task1.
void buildSourceLists() {
  String vals, labels = "-";
  xSemaphoreTake(srcMutex, portMAX_DELAY);
  for (byte k = 0; k < SRC_NAROD + NAROD_MAX; k++) {
    if (!srcIncluded(k)) continue;
    vals += ',';
    vals += SensorsAutoShow[k];
    labels += ',';
    if (k < SRC_NAROD) labels += SRC_NAMES[k];
    else { labels += "NM "; labels += narod_sensors[k - SRC_NAROD].name; }
    labels += ": ";
    if (SensorsAutoShow[k].length()) { String v = SensorsAutoShow[k]; v.replace("*", "°"); labels += v; }
    else labels += "—";
  }
  xSemaphoreGive(srcMutex);
  SensorsAutoShowSelect2 = vals;
  SensorsAutoShowSelect = labels;
}

void AutoShowUpdate(byte i) {
  memset(textbuffer, 0, sizeof(textbuffer)); //очистка буфера
  if (GPlistIdx(SensorsAutoShowSelect2, mydata.autoshow_select[i]).length() == 0) {
    mydata.display = 0;
    DisplayTimeUpdate();
    timerTIME.stop();
    timerTIME.setInterval(40);
    // Serial.print("Reset"); Serial.println(textbuffer);
    return;
  }
  String item = GPlistIdx(SensorsAutoShowSelect2, mydata.autoshow_select[i]);
  const char* pad = item.length() <= 3 ? "  " : (item.length() == 4 ? " " : "");
  // snprintf: не больше 6 символов + '\0' (раньше sprintf переполнял textbuffer[7])
  snprintf(textbuffer, sizeof(textbuffer), "%s%s", pad, item.c_str());

  // set_dec_buffer();
}

void RunDots() {
  //Случайное переключение точек раз в минуту
  if (mydata.dots_switch == true && DotRandomTimer.isReady()) mydata.animdots = random(0, 2);
  byte first, last;
  if (mydata.seconds_switch) {first=0; last=5;}
  else {first=1; last=4;}
  switch (mydata.animdots) {
  case 0:
    
    //Первый режим последовательное переключение точек по лампам вперед и обратно
    if ((mydata.display == 0) && timeon) {
      if (DotTimer.isReady()) {
        if (dmooveright) dmoove++;
        if (dmooveleft) dmoove--;
        if (dmoove >= last) {
          dmoove = last;
          dmooveleft = true;
          dmooveright = false;
        }
        if (dmoove <= first) {
          dmoove = first;
          dmooveleft = false;
          dmooveright = true;
        }
      }
      dec_buffer[dmoove] |= SEG_DP;
    }
    break;

  case 1:
    //Второй режим одновременное мигание в 3 и 4 индикаторе при увеличении на 1 сек
    if ((mydata.display == 0) && timeon) {
      if (second & 0x01) { //если не четная секунда
        dec_buffer[3] |= SEG_DP;
        dec_buffer[2] |= SEG_DP;
      }
    }
    break;
  case 2:
    //Третий режим попеременное мигание в 3 и 4 индикаторе при увеличении на 1 сек
    if ((mydata.display == 0) && timeon) {
      if (second & 0x01) dec_buffer[2] |= SEG_DP;
      else dec_buffer[3] |= SEG_DP;
    }
    break;
  }

}

// Отпраляем данные по SPI на tpic6b595
void UpdateDisplay() {
  set_dec_buffer();
  RunDots();

  hspi -> beginTransaction(SPISettings(100000, MSBFIRST, SPI_MODE3));

  int8_t i = 5;
  while (i > -1) {
    hspi -> transfer(dec_buffer[i]);
    i--;
  }

  hspi -> endTransaction();
  CS_ON_HSPI;
  CS_OFF_HSPI;
}

//******************* Яркость индикаторов *******************
// Значения по умолчанию — подобранные на глаз уровни из прежней жёсткой таблицы
void setBrightDefaults() {
  static const uint16_t lux[] = {0, 15, 50, 100, 300, 700};
  static const byte pct[] = {10, 20, 37, 61, 80, 100};
  mydata.bright_auto = 1;
  mydata.bright_manual = 80;
  mydata.bright_levels = 6;
  mydata.bright_hyst = 10;
  memset(mydata.bright_lux, 0, sizeof(mydata.bright_lux));
  memset(mydata.bright_pct, 0, sizeof(mydata.bright_pct));
  memcpy(mydata.bright_lux, lux, sizeof(lux));
  memcpy(mydata.bright_pct, pct, sizeof(pct));
}

// Сортировка уровней по порогу (вызывается при построении страницы и загрузке).
// В action() не сортируем, чтобы индексы полей на открытой странице не разъезжались.
bool sortBrightLevels() {
  bool changed = false;
  for (byte i = 1; i < mydata.bright_levels; i++) {
    for (byte j = i; j > 0 && mydata.bright_lux[j] < mydata.bright_lux[j - 1]; j--) {
      uint16_t l = mydata.bright_lux[j]; mydata.bright_lux[j] = mydata.bright_lux[j - 1]; mydata.bright_lux[j - 1] = l;
      byte p = mydata.bright_pct[j]; mydata.bright_pct[j] = mydata.bright_pct[j - 1]; mydata.bright_pct[j - 1] = p;
      if (bright_level == j) bright_level = j - 1;
      else if (bright_level == j - 1) bright_level = j;
      changed = true;
    }
  }
  if (mydata.bright_lux[0] != 0) { mydata.bright_lux[0] = 0; changed = true; }
  return changed;
}

// Яркость в % -> скважность ШИМ на G (выход OE у TPIC6B595 активен низким: больше скважность — темнее)
uint8_t pctToDuty(byte pct) {
  if (pct > 100) pct = 100;
  return 255 - (pct * 255 + 50) / 100;
}

// Выбор уровня по освещённости. Не зависит от порядка уровней в массиве.
// Гистерезис: остаёмся на текущем уровне, пока lux в его полосе, расширенной на bright_hyst %.
byte selectBrightLevel(int lux) {
  byte n = mydata.bright_levels;
  if (lux < 0) lux = 0;
  byte best = 0;
  for (byte i = 0; i < n; i++)
    if ((uint32_t)lux >= mydata.bright_lux[i] && mydata.bright_lux[i] >= mydata.bright_lux[best]) best = i;
  byte cur = bright_level;
  if (cur >= n || cur == best) return best;
  uint32_t h = mydata.bright_hyst;
  uint32_t lo = mydata.bright_lux[cur];
  uint32_t hi = UINT32_MAX;
  for (byte i = 0; i < n; i++)
    if (mydata.bright_lux[i] > lo && mydata.bright_lux[i] < hi) hi = mydata.bright_lux[i];
  uint32_t l100 = (uint32_t)lux * 100;
  bool above_lo = l100 >= lo * (100 - h);
  bool below_hi = (hi == UINT32_MAX) || l100 < hi * (100 + h);
  return (above_lo && below_hi) ? cur : best;
}

// Вызывается каждые 100 мс из Task1
void AutoBrightness() {
  if (veml_ok) {
    vemllux = veml.readLux();
    if (vemllux < 0) vemllux = 0;
    bright_level = selectBrightLevel(vemllux);
  }
  if (bright_preview && millis() - bright_preview_start > 3000) bright_preview = false;
  byte pct;
  if (bright_preview) pct = bright_preview_pct;                          // предпросмотр при настройке
  else if (mydata.bright_auto && veml_ok) pct = mydata.bright_pct[bright_level];
  else pct = mydata.bright_manual;
  bright_target_pct = pct;
  // Плавный переход: за шаг 1/4 оставшейся разницы (но не меньше 1)
  int target = pctToDuty(pct);
  if (bright_duty < 0) bright_duty = target;
  else if (bright_duty != target) {
    int d = (target - bright_duty) / 4;
    if (d == 0) d = (target > bright_duty) ? 1 : -1;
    bright_duty += d;
  }
  ledcWrite(PWM_CHANNEL, bright_duty);
}

void startBrightPreview(byte pct) {
  bright_preview = true;
  bright_preview_start = millis();
  bright_preview_pct = pct;
}

void DisplayTime() {
  switch (mydata.seconds_switch) {
  case true:
    //Переобразуем из в числа в char 
    sprintf_P(buffer, (PGM_P) F("%02d%02d%02d"), newhour, newminute, newsecond);
    break;
  case false:
    sprintf_P(buffer, (PGM_P) F(" %02d%02d "), newhour, newminute);
    break;
  }
  set_dec_buffer();
}

void Task0(void * pvParameters);
void Task1(void * pvParameters);

#include "webui.h"//Веб интерфейс
#include "setup.h"//Настройки
#include "task.h"//основная программа