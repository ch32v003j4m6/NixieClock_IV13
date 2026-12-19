//***************Источники данных: OpenWeatherMap и narodmon.ru**********************************

// Убираем символы, ломающие список GP.SELECT (запятая) и HTML-разметку страницы
void cleanName(char* s) {
  for (; *s; s++) if (*s == ',' || *s == '<' || *s == '>' || *s == '"' || *s == '\'') *s = ' ';
}

// Вид датчика narodmon: по коду type из API (1 — t, 2 — RH, 3 — давление),
// при неизвестном коде — по единице измерения
byte narodKind(byte type, const char* unit) {
  if (type == 1) return NK_TEMP;
  if (type == 2) return NK_HUM;
  if (type == 3) return NK_PRESS;
  if (!strcmp(unit, "°") || !strcmp(unit, "°C")) return NK_TEMP;
  if (strstr(unit, "mmHg") || strstr(unit, "hPa") || strstr(unit, "мм") || strstr(unit, "гПа")) return NK_PRESS;
  if (!strcmp(unit, "dBm")) return NK_SIGNAL;
  return NK_OTHER;
}

static bool isPressHpa(const char* unit) { return strstr(unit, "hPa") || strstr(unit, "гПа"); }

// Строка для индикаторов (не длиннее 6 символов)
String narodDisplayValue(const NarodSensor& s) {
  float v = s.value;
  switch (narodKind(s.type, s.unit)) {
    case NK_TEMP:  return String(lroundf(v)) + "*";   // '*' рисуется как знак градуса
    case NK_HUM:   return String(lroundf(v)) + "%";
    case NK_PRESS: if (isPressHpa(s.unit)) v *= 0.750062f; return String(lroundf(v)) + "mHg";
    default: {
      String out = String(lroundf(v));
      bool ascii = true;
      for (const char* p = s.unit; *p; p++) if ((uint8_t)*p < 32 || (uint8_t)*p > 126) ascii = false;
      if (ascii && out.length() + strlen(s.unit) <= 6) out += s.unit;
      return out;
    }
  }
}

// Строка для веб-интерфейса
String narodWebValue(const NarodSensor& s) {
  String out = String(s.value, 1);
  if (strcmp(s.unit, "°") && strcmp(s.unit, "%")) out += ' ';
  out += s.unit;
  return out;
}

void getOWM() {
  String serverPath = "https://api.openweathermap.org/data/2.5/weather?q=" + (String)mydata.owCity + "&APPID=" + (String)mydata.owMapApiKey + "&units=metric";
  String jsonBuffer = httpGETRequest(serverPath.c_str());
  JSONVar o = JSON.parse(jsonBuffer);
  if (JSON.typeof(o) != "object" || JSON.typeof(o["main"]) != "object") {
    log_add('W', "OWM request failed");   // оставляем прежние значения
    return;
  }
  optemperature = lround((double)o["main"]["temp"]);
  oppressure = lround((double)o["main"]["pressure"]);   // гПа
  ophumidity = lround((double)o["main"]["humidity"]);

  xSemaphoreTake(srcMutex, portMAX_DELAY);
  SensorsAutoShow[SRC_OWM_T] = String(optemperature) + "*";
  SensorsAutoShow[SRC_OWM_P] = String((int)lround(oppressure * 0.750062)) + "mHg";  // на дисплей — мм рт. ст.
  SensorsAutoShow[SRC_OWM_H] = String(ophumidity) + "%";
  xSemaphoreGive(srcMutex);
  owm_ok = true;
}

// Автоматический поиск всех датчиков прибора narodmon.ru (метод sensorsOnDevice)
void getNarod() {
  if (!mydata.NarodmoonApi[0] || !mydata.NarodmoonID[0]) return;
  if (!mydata.NarodmoonApiMD5[0]) md5(mydata.NarodmoonApi);  // uuid приложения
  String serverPath = "https://narodmon.ru/api/sensorsOnDevice?id=" + (String)mydata.NarodmoonID + "&uuid=" + (String)mydata.NarodmoonApiMD5 + "&api_key=" + (String)mydata.NarodmoonApi + "&lang=ru";
  String jsonBuffer = httpGETRequest(serverPath.c_str());
  char status[sizeof(narod_status)] = "";
  if (jsonBuffer.length() == 0) {
    strlcpy(status, "HTTP error", sizeof(status));
  } else {
    JSONVar o = JSON.parse(jsonBuffer);
    if (JSON.typeof(o) != "object") {
      strlcpy(status, "Bad response", sizeof(status));
    } else if (JSON.typeof(o["error"]) == "string") {
      strlcpy(status, (const char*)o["error"], sizeof(status));   // ошибка от сервиса (неверный ключ, ID и т.п.)
    } else if (JSON.typeof(o["sensors"]) != "array") {
      strlcpy(status, "No sensors", sizeof(status));
    } else {
      JSONVar arr = o["sensors"];
      NarodSensor tmp[NAROD_MAX];
      byte n = 0;
      int total = arr.length();
      for (int i = 0; i < total && n < NAROD_MAX; i++) {
        JSONVar s = arr[i];
        if (JSON.typeof(s["value"]) != "number") continue;
        NarodSensor& t = tmp[n];
        t.id = (uint32_t)(double)s["id"];
        t.type = (byte)(int)(double)s["type"];
        t.value = (double)s["value"];
        strlcpy(t.name, JSON.typeof(s["name"]) == "string" ? (const char*)s["name"] : "?", sizeof(t.name));
        strlcpy(t.unit, JSON.typeof(s["unit"]) == "string" ? (const char*)s["unit"] : "", sizeof(t.unit));
        cleanName(t.name);
        cleanName(t.unit);
        n++;
      }
      // по id датчика — порядок не меняется от запроса к запросу
      for (byte i = 1; i < n; i++)
        for (byte j = i; j > 0 && tmp[j].id < tmp[j - 1].id; j--) { NarodSensor x = tmp[j]; tmp[j] = tmp[j - 1]; tmp[j - 1] = x; }

      xSemaphoreTake(srcMutex, portMAX_DELAY);
      memcpy(narod_sensors, tmp, sizeof(NarodSensor) * n);
      narod_count = n;
      for (byte i = 0; i < NAROD_MAX; i++) SensorsAutoShow[SRC_NAROD + i] = i < n ? narodDisplayValue(tmp[i]) : String();
      if (JSON.typeof(o["name"]) == "string") { strlcpy(narod_dev_name, (const char*)o["name"], sizeof(narod_dev_name)); cleanName(narod_dev_name); }
      xSemaphoreGive(srcMutex);
      if (total > NAROD_MAX) snprintf(status, sizeof(status), "%d/%d", NAROD_MAX, total);
      log_add('I', "Narodmon: %d sensors", n);
    }
  }
  xSemaphoreTake(srcMutex, portMAX_DELAY);
  strlcpy(narod_status, status, sizeof(narod_status));
  xSemaphoreGive(srcMutex);
  if (status[0]) log_add('W', "Narodmon: %s", status);
}

// 0 — OpenWeatherMap, 1 — narodmon.ru
void getTemp2(byte i) {
  if (i == 0) getOWM();
  else if (i == 1) getNarod();
}
