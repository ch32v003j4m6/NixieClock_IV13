
// v1 -> v2: pass[20] расширен до pass[64], все поля после него сдвинулись на 44 байта
void migrateV1() {
  uint8_t* b = (uint8_t*)&mydata;
  size_t oldTail = offsetof(Data, pass) + 20;
  size_t newTail = offsetof(Data, owMapApiKey);
  memmove(b + newTail, b + oldTail, DATA_V1_SIZE - oldTail);
  memset(b + oldTail, 0, newTail - oldTail);
  log_add('I', "Settings migrated v1 -> v2");
}

// Читает /setting.dat в mydata. Возвращает число байт данных в файле или -1.
// При несовпадении размера читает сколько есть (поля в начале структуры сохраняются).
int loadSettings() {
  File f = LittleFS.open("/setting.dat", "r");
  if (!f) return -1;
  int size = f.size();
  int key = f.read();
  int res = -1;
  if (key == 'B' && size > 1) {
    size_t n = min((size_t)(size - 1), sizeof(mydata));
    if (f.read((uint8_t*)&mydata, n) == n) res = size - 1;
    if (res == DATA_V1_SIZE) migrateV1();
    if (res == DATA_V1_SIZE || res == DATA_V2_SIZE) setBrightDefaults(); // в старом файле уровней яркости не было
  }
  f.close();
  return res;
}

// Защита от мусора после миграции/порчи файла
void sanitizeSettings() {
  mydata.ssid[sizeof(mydata.ssid) - 1] = 0;
  mydata.pass[sizeof(mydata.pass) - 1] = 0;
  mydata.owMapApiKey[sizeof(mydata.owMapApiKey) - 1] = 0;
  mydata.owCity[sizeof(mydata.owCity) - 1] = 0;
  mydata.NTPserver[sizeof(mydata.NTPserver) - 1] = 0;
  mydata.NarodmoonApi[sizeof(mydata.NarodmoonApi) - 1] = 0;
  mydata.NarodmoonApiMD5[sizeof(mydata.NarodmoonApiMD5) - 1] = 0;
  mydata.NarodmoonID[sizeof(mydata.NarodmoonID) - 1] = 0;
  if (mydata.NTPserver[0] == 0) strcpy(mydata.NTPserver, "pool.ntp.org");
  if (mydata.GMT < -12 || mydata.GMT > 12) mydata.GMT = 3;
  if (mydata.lng > 1) mydata.lng = 1;
  if (mydata.animdots > 2) mydata.animdots = 1;
  if (mydata.anim_change > 4) mydata.anim_change = 0;
  if (mydata.autoshow_slots > 6) mydata.autoshow_slots = 0;
  if (mydata.bright_levels < 2 || mydata.bright_levels > BRIGHT_MAX_LEVELS) setBrightDefaults();
  if (mydata.bright_hyst > 50) mydata.bright_hyst = 10;
  if (mydata.bright_manual > 100) mydata.bright_manual = 80;
  for (byte i = 0; i < BRIGHT_MAX_LEVELS; i++) if (mydata.bright_pct[i] > 100) mydata.bright_pct[i] = 100;
  sortBrightLevels();
}

void setup() { 
  
  Serial.begin(115200);
  delay(2000);
  srcMutex = xSemaphoreCreateMutex(); // до первых запросов к сервисам
  ntpMutex = xSemaphoreCreateMutex();
  memset(log_entries, 0, sizeof(log_entries));
  log_write_idx = 0;
  log_count = 0;
  log_add('I', "System boot");
//Подключение файловой системы и чтение настроек
    if(!LittleFS.begin(FORMAT_LITTLEFS_IF_FAILED)){
        log_add('E', "LittleFS Mount Failed");
        Serial.println("LittleFS Mount Failed");
        return;
    }
 
  // Настройки читаем сами, а не через data.read(): FileData при несовпадении
  // размера файла молча перезаписывает его текущим (нулевым) содержимым RAM.
  bool need_defaults = false;
  int loaded = loadSettings();
  if (loaded < 0) {
    log_add('W', "No valid settings file, applying defaults");
    need_defaults = true;
  } else if (loaded != (int)sizeof(mydata)) {
    log_add('W', "Settings size %d != %d, migrated", loaded, (int)sizeof(mydata));
    sanitizeSettings();
    data.write();  // перезаписываем файл уже с новым размером, сохранив данные
  } else {
    log_add('I', "Settings loaded OK");
    sanitizeSettings();
  }
  if (need_defaults) {
    memset(&mydata, 0, sizeof(mydata));
    strcpy(mydata.NTPserver, "pool.ntp.org");
    mydata.GMT = 3;
    mydata.lng = 1;
    mydata.display = 0;
    mydata.mode = 0;
    mydata.modetime = 0;
    mydata.animdots = 1;
    mydata.dots_switch = true;
    mydata.seconds_switch = false;
    for(int i=0; i<7; i++) mydata.dispset[i] = true;
    setBrightDefaults();
    data.write();  // сохраняем значения по умолчанию (data.read() затирал их содержимым файла)
  }
/*
  Serial.println("Data read:");
  Serial.println(mydata.ssid);
  Serial.println(mydata.pass);
  Serial.println(mydata.owCity);
  Serial.println(mydata.owMapApiKey);
  Serial.println(mydata.NarodmoonApi);
  Serial.println(mydata.NarodmoonID);
  Serial.println(mydata.NarodmoonApiMD5);
  TempValue=mydata.displaytemperature;
  */
  WiFiConnect_APcreate();

  //Вкл обновление по "воздуху"
  OtaUpdate();

  // подключаем веб интерфейс GiverPortal
  ui.attachBuild(build);
  ui.attach(action);
  ui.uploadAuto(true);
  ui.enableOTA();   // без пароля
  //ui.enableOTA("admin", "pass");  // с паролем
  ui.downloadAuto(true);
  ui.start();
  
 

// подключаем конструктор и запускаем

//Инициализация SPI шины для управления tpic6b595
  pinMode(HSPI_SS, OUTPUT);
  digitalWrite(HSPI_SS, HIGH);
  hspi = new SPIClass(HSPI);
  hspi->begin(HSPI_SCLK, HSPI_MISO, HSPI_MOSI, HSPI_SS);

//PWM контакт для регулировки яркости нуметронов
  pinMode(G, OUTPUT);
  digitalWrite(G, HIGH); 
  ledcSetup(PWM_CHANNEL, PWM_FREQ, PWM_RESOLUTION);
  ledcAttachPin(LED_OUTPUT_PIN, PWM_CHANNEL);
  ledcWrite(PWM_CHANNEL, 0);
  
  //Подключение i2c датчиков с выводом значений
  bme_ok = bme.begin(0x76);
  if (bme_ok) {
    Serial.print("BME280 Temperature = ");
    Serial.print(bme.readTemperature());
    Serial.println(" *C");
  } else {
    Serial.println("BME280 not found");
  }
  veml_ok = veml.begin();
  if (veml_ok) log_add('I', "VEML7700 OK, lux %d", (int)veml.readLux());
  else log_add('W', "VEML7700 not found, manual brightness");

  timerTIME.stop();
  mydata.display=0;
  timeon=true;
//подключаем 2 ядра esp32
  xTaskCreatePinnedToCore(Task0, "Task_0", 10000, NULL, 2, NULL, 0); 
  xTaskCreatePinnedToCore(Task1, "Task_1", 10000, NULL, 3, NULL, 1);       
}
  void loop() {}