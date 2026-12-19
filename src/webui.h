#include <lang.h>
 // конструктор страницы
void build() {

  GP.BUILD_BEGIN(500);
  GP.THEME(GP_DARK);
  GP.TITLE(DEVICE_NAME[mydata.lng]); //Заголовок
   GP.HR(); //разделительная линия 
  GP.PAGE_TITLE(PAGE_TITLE[mydata.lng]); 
  GP.IMAGE("/iv13.jpg","100%");
  GP.HR(); //разделительная линия 
  //динамическое обновленеие данных на странице из переменных
  GP.UPDATE("temperature,humudity,pressure,altitude,lux,optemp,ophum,oppres,usdrub,btc,eth,lg,blvl,bpct");
  //Кликабельный страницы с обновлением
  GP.NAV_TABS_LINKS("/,/setting,/info,/firmware,/log", TAB_LINKS_NAMES[mydata.lng], GP_BLUE);

  // страница setting
  if (ui.uri("/setting")) {
    GP.FORM_BEGIN("/setting");
    //**************************************Настройка времени********************************************
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(SETTING_TIME_NAME[mydata.lng]););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_NTP_NAME[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("ntp", "Ntp", mydata.NTPserver, "100%");););
    M_BOX(GP_LEFT, GP.LABEL(SETTING_TIMEZONE_NAME[mydata.lng]); M_BOX(GP_RIGHT, GP.SELECT("timeZone", SETTING_TIMEZONE_GMT, mydata.GMT + 12, 0);););
    M_BOX(GP_CENTER, GP.BUTTON_MINI("sntp_btn", SETTING_NTP_SYNC_BTN[mydata.lng], "", GP_BLUE, "", 0, 1););
    //GP.BREAK(); //Делает отступ
    GP.BLOCK_END();

    //*****************************************Подключение к WiFi***********************************************
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(SETTING_NETWORK_CONNECTION[mydata.lng]););
    GP.HR();
    M_BOX(GP_LEFT, GP.BUTTON_MINI("scan_btn", SETTING_NETWORK_SCAN_BTN[mydata.lng], "", GP_BLUE, "", 0, 1); M_BOX(GP_RIGHT, GP.SELECT("WiFi_List_Select", WiFI_List, scan_list_idx, 0, 0, 0); ););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_NETWORK_WIFI_NAME[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("lg", "Login", mydata.ssid, "100%");););
    M_BOX(GP_LEFT, GP.LABEL(SETTING_NETWORK_WIFI_PASSWORD[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("ps", "Password", mydata.pass, "100%");));
    GP.BREAK();
    M_BOX(GP_CENTER, GP.BUTTON_MINI("wifi_btn", SETTING_WIFI_CONNECT_BTN[mydata.lng], "", GP_BLUE, "", 0, 1););
    // GP.SUBMIT("Submit", GP_BLUE);
    // GP.FORM_END();
    GP.BLOCK_END();

    //*****************************************Подключение к Openweather********************************************
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(F("<a href=\"https://openweathermap.org\" target=\"_blank\">OpenWeatherMap.org</a>"), "", GP_DEFAULT, 0, 1););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_OP_APIKEY[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("ap", "ApiKey", mydata.owMapApiKey, "100%");););
    M_BOX(GP_LEFT, GP.LABEL(SETTING_OP_CITY[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("ct", "City", mydata.owCity, "100%");););
    GP.BREAK();
    M_BOX(GP_CENTER, GP.BUTTON_MINI("op_btn", SETTING_OP_SYNC_BTN[mydata.lng], "", GP_BLUE, "", 0, 1););
    GP.BLOCK_END();
    //*********************************************Подключение к Narodmon********************************************
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(SETTING_NAROD_NAME[mydata.lng]););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_NAROD_APIKEY[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("api_narod", "ApiKey", mydata.NarodmoonApi, "100%");););
    M_BOX(GP_LEFT, GP.LABEL(SETTING_NAROD_ID[mydata.lng]); M_BOX(GP_RIGHT, GP.TEXT("id_narod", "ID", mydata.NarodmoonID, "45%", 4);););
    //GP.TEXT("", "", "", "", 0, "", false)
    GP.BREAK();
    M_BOX(GP_CENTER, GP.LABEL(SETTING_NAROD_SENSORS_LABEL[mydata.lng]););
    GP.HR();
    if (!mydata.NarodmoonApi[0] || !mydata.NarodmoonID[0]) {
      M_BOX(GP_CENTER, GP.LABEL(NAROD_NOT_SET[mydata.lng]););
    } else {
      // датчики найдены автоматически (getNarod), тип определён по коду type / единице
      xSemaphoreTake(srcMutex, portMAX_DELAY);
      // M_BOX раскрывается в несколько операторов — нужны фигурные скобки
      if (narod_dev_name[0]) { M_BOX(GP_CENTER, GP.LABEL(narod_dev_name);); }
      if (narod_status[0]) { M_BOX(GP_CENTER, GP.LABEL(narod_status, "", GP_RED);); }
      else if (!narod_count) { M_BOX(GP_CENTER, GP.LABEL(NAROD_NONE[mydata.lng]);); }
      for (byte i = 0; i < narod_count; i++) {
        const NarodSensor& s = narod_sensors[i];
        M_BOX(GP_LEFT,
          GP.LABEL(s.name);
          M_BOX(GP_RIGHT,
            GP.LABEL(NAROD_KIND_NAMES[mydata.lng][narodKind(s.type, s.unit)]);
            GP.LABEL(narodWebValue(s), "", GP_BLUE);
          );
        );
      }
      xSemaphoreGive(srcMutex);
    }
    M_BOX(GP_CENTER, GP.BUTTON_MINI("narod_btn", SETTING_NAROD_SYNC_BTN[mydata.lng], "", GP_BLUE, "", 0, 1););
    GP.BLOCK_END();
    //******************************************Выбор Языка***********************************************************
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_LANGUAGE[mydata.lng]); M_BOX(GP_RIGHT, GP.SELECT("lng", SETTING_LANGUAGE_ARRAY, mydata.lng, 0, 0, 1);); GP.BREAK(););
    GP.BLOCK_END();

    GP.BUTTON_MINI("rst", SETTING_RESTART_BTN[mydata.lng], "", GP_BLUE, "", 0, 1);
    //GP.SUBMIT(SETTING_SAVE_BUTTON[mydata.lng], GP_BLUE);
    GP.FORM_END();

    // страница INFO
  } else if (ui.uri("/info")) {
    GP.SYSTEM_INFO("1.1");

    // страница firmware
  } else if (ui.uri("/firmware")) {
    GP.BLOCK_THIN_BEGIN();
    GP.OTA_FIRMWARE("OTA firmware", GP_BLUE);
    GP.OTA_FILESYSTEM("OTA filesystem", GP_BLUE);
    GP.FILE_UPLOAD("file_upload", "Загр. файл"); 
    GP.BLOCK_END();

    // страница логов
  } else if (ui.uri("/log")) {
    GP.LABEL(F("<script>setInterval(function(){location.reload()},3000)</script>"), "");
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL("System Log"););
    GP.HR();
    byte idx = (log_count < LOG_ENTRIES) ? 0 : log_write_idx;
    byte cnt = log_count;
    for (byte i = 0; i < cnt; i++) {
      byte n = (idx + i) % LOG_ENTRIES;
      char line[LOG_LINE_LEN + 16];
      snprintf(line, sizeof(line), "[%5lu] %c: %s", log_entries[n].time, log_entries[n].level, log_entries[n].msg);
      GP.LABEL(line, "", GP_DEFAULT, 10);
      GP.BREAK();
    }
    GP.BLOCK_END();

    // главная страница, корень, "/"
  } else {
    //*******************Начало вкладки HOME***********************************************************
    //Блок CoinGecko
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL("CoinGecko"););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL("BTC:"); GP.LABEL(" ", "btc"); GP.LABEL("$"); GP.BREAK(););
    M_BOX(GP_LEFT, GP.LABEL("ETH:"); GP.LABEL(" ", "eth"); GP.LABEL("$"); GP.BREAK(););
    M_BOX(GP_LEFT, GP.LABEL("USD/RUB:"); GP.LABEL(" ", "usdrub"); GP.BREAK(););
    GP.BLOCK_END();

    //Блок для вывода BME280
    if (bme_ok) {
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL("BME280"););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL("Температура:"); GP.LABEL(" ", "temperature"); GP.LABEL("°C"); GP.BREAK(););
    M_BOX(GP_LEFT, GP.LABEL("Влажность:"); GP.LABEL(" ", "humudity"); GP.LABEL("%"); GP.BREAK(););
    M_BOX(GP_LEFT, GP.LABEL("Давление:"); GP.LABEL(" ", "pressure"); GP.LABEL("mm Hg"); GP.BREAK(););
    M_BOX(GP_LEFT, GP.LABEL("Высота:"); GP.LABEL(" ", "altitude"); GP.LABEL("M"); GP.BREAK(););
    GP.BLOCK_END();
    }

    //Блок OpenWeatherMap
    if (owm_ok) {
      GP.BLOCK_THIN_BEGIN();
      M_BOX(GP_CENTER, GP.LABEL(String("OpenWeatherMap: ") + mydata.owCity););
      GP.HR();
      M_BOX(GP_LEFT, GP.LABEL("Температура:"); GP.LABEL(" ", "optemp"); GP.LABEL("°C"); GP.BREAK(););
      M_BOX(GP_LEFT, GP.LABEL("Влажность:"); GP.LABEL(" ", "ophum"); GP.LABEL("%"); GP.BREAK(););
      M_BOX(GP_LEFT, GP.LABEL("Давление:"); GP.LABEL(" ", "oppres"); GP.LABEL("hPa"); GP.BREAK(););
      GP.BLOCK_END();
    }

    //Блок яркости индикаторов и датчика освещённости VEML7700
    if (sortBrightLevels()) data.updateNow();  // порядок уровней по порогу перед выводом
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(BRIGHT_TITLE[mydata.lng]););
    GP.HR();
    if (veml_ok) {
      M_BOX(GP_LEFT, GP.LABEL("VEML7700:"); GP.LABEL(" ", "lux"); GP.LABEL(BRIGHT_LUX_UNIT[mydata.lng]););
    } else {
      M_BOX(GP_LEFT, GP.LABEL(BRIGHT_NO_SENSOR[mydata.lng]););
    }
    M_BOX(GP_LEFT, GP.LABEL(BRIGHT_NOW[mydata.lng]); GP.LABEL(" ", "blvl"); GP.LABEL("—"); GP.LABEL(" ", "bpct"); GP.LABEL("%"););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(BRIGHT_AUTO[mydata.lng]); M_BOX(GP_RIGHT, GP.SWITCH("br_auto", mydata.bright_auto, GP_BLUE);););
    M_BOX(GP_LEFT, GP.LABEL(BRIGHT_MANUAL[mydata.lng]); M_BOX(GP_RIGHT, GP.SLIDER("br_man", mydata.bright_manual, 0, 100, 1, 0, GP_BLUE);););
    GP.HR();
    M_BOX(GP_CENTER, GP.LABEL(BRIGHT_LEVELS_LABEL[mydata.lng]););
    for (byte i = 0; i < mydata.bright_levels; i++) {
      char nm[12];
      snprintf(nm, sizeof(nm), "%d:", i + 1);
      M_BOX(GP_LEFT,
        GP.LABEL(nm);
        snprintf(nm, sizeof(nm), "bl%d", i);
        GP.NUMBER(nm, "", mydata.bright_lux[i], "70px", i == 0);  // у первого уровня порог всегда 0
        snprintf(nm, sizeof(nm), "bp%d", i);
        GP.SLIDER(nm, mydata.bright_pct[i], 0, 100, 1, 0, GP_BLUE);
        if (i > 0 && mydata.bright_levels > 2) {
          snprintf(nm, sizeof(nm), "brm%d", i);
          GP.BUTTON_MINI(nm, "✕", "", GP_RED, "20px", 0, 1);
        }
      );
    }
    if (mydata.bright_levels < BRIGHT_MAX_LEVELS) {
      GP.BUTTON_MINI("br_add", BRIGHT_ADD[mydata.lng], "", GP_BLUE, "90px", 0, 1);
      GP.BREAK();
    }
    M_BOX(GP_LEFT, GP.LABEL(BRIGHT_HYST[mydata.lng]); M_BOX(GP_RIGHT, GP.SPINNER("br_hyst", mydata.bright_hyst, 0, 50, 1, 0, GP_BLUE, "50px", 0);););
    GP.BLOCK_END();

    //Блок настроек автопоказа
    GP.BLOCK_THIN_BEGIN();
    M_BOX(GP_CENTER, GP.LABEL(DISPLAY_DATA_LABEL[mydata.lng]););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(DISPLAY_DATA_SHOW_SWITCH[mydata.lng]); M_BOX(GP_RIGHT, GP.SWITCH("auto_show_switch", mydata.autoshow_switch, GP_BLUE); GP.SPINNER("autoshow_sec", mydata.autoshow_min, 5, 255, 1, 0, GP_BLUE, "50px", 0);););
    GP.BREAK();
    for (byte i = 0; i < mydata.autoshow_slots; i++) {
      char buf[20];
      snprintf(buf, sizeof(buf), "%d:", i + 1);
      M_BOX(GP_LEFT,
        GP.LABEL(buf);
        snprintf(buf, sizeof(buf), "sa%d", i);
        GP.SELECT(buf, SensorsAutoShowSelect, mydata.autoshow_select[i], 0, 0, 1);  // подписи; значения — в SensorsAutoShowSelect2 с теми же индексами
        M_BOX(GP_RIGHT,
          snprintf(buf, sizeof(buf), "se%d", i);
          GP.SPINNER(buf, mydata.autoshow_select_sec[i + 1], 0, 30, 1, 0, GP_BLUE, "50px", 0);
          snprintf(buf, sizeof(buf), "rm%d", i);
          GP.BUTTON_MINI(buf, "✕", "", GP_RED, "20px", 0, 1);
        );
      );
      GP.BREAK();
    }
    if (mydata.autoshow_slots < 6) {
      GP.BUTTON_MINI("add_slot", "+ Add", "", GP_BLUE, "80px", 0, 1);
      GP.BREAK();
    }
    GP.BREAK();
    M_BOX(GP_LEFT, GP.LABEL(SETTING_ANIM_NAME[mydata.lng]); M_BOX(GP_RIGHT, GP.SELECT("anim_change", SETTING_ANIM_ARRAY[mydata.lng], mydata.anim_change, 0, 0, 1);););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(DISPLAY_DOTS_NAME[mydata.lng]); M_BOX(GP_RIGHT, GP.SELECT("animations_dots", DISPLAY_DOTS_ANIMATIONS[mydata.lng], mydata.animdots, 0, 0, 1);););
    M_BOX(GP_LEFT, GP.LABEL(DISPLAY_DOTS_RANDOM_SWITCH[mydata.lng]); M_BOX(GP_RIGHT, GP.SWITCH("random_dots_switch", mydata.dots_switch, GP_BLUE);););
    GP.HR();
    M_BOX(GP_LEFT, GP.LABEL(DISPLAY_SECONDS_SWITCH[mydata.lng]); M_BOX(GP_RIGHT, GP.SWITCH("seconds_switch", mydata.seconds_switch, GP_BLUE);););
    GP.HR();
    GP.BLOCK_END();

  }
  GP.BUILD_END();
}

//Serial monitor
void action(GyverPortal & p) {
  
    if (p.form("/setting")) {      // кнопка нажата
      /*
        p.copyStr("lg", mydata.ssid);  // копируем себе
        p.copyStr("ps", mydata.pass);
        p.copyStr("ap", mydata.owMapApiKey);  // копируем себе
        p.copyStr("ct", mydata.owCity);
        p.copyStr("ntp",mydata.NTPserver);
        
        data.update();
       // data.updateNow();
      }
      if (p.form("/restart")) { 
        WiFi.softAPdisconnect(); // отключаем AP
        ESP.restart();
      }
        */
    }
  if (ui.click()) {
    if (ui.click("rst")) ESP.restart(); //Перезагрузка по кнопке.
    if (ui.click("sntp_btn")) NTPClientUpdate(true); //Синхронизация с NTP сервером (принудительно)
    //Синхранизация OP сервера
    if (ui.click("op_btn")) {
      //если есть ключь API и гоород
      if (strlen(mydata.owMapApiKey) > 0 && strlen(mydata.owCity) > 0) getTemp2(0);
      else Serial.println("Нет настроек OP");

    }
    if (ui.click("scan_btn"))
    {
      ScanWiFi();
    }
    //Синхранизация narodmon.ru
    if (ui.click("narod_btn")) {
      //если есть ключь API и ID то запрашиваем данные
      if (strlen(mydata.NarodmoonApi) > 0 && strlen(mydata.NarodmoonID) > 0) getTemp2(1);
      else Serial.println("Нет настроек Narodmon");
    }
    if (ui.click("wifi_btn")) { //Подключение к WiFi
      WiFi.softAPdisconnect(); // отключаем AP
      WiFiConnect_APcreate(); // Подключаемся или создаем точку доступа
      ConnectionToServices(); //Синхронизируем время, погоду, крипту

    }
    // Длина обязательна: без неё GyverPortal делает strcpy без проверки и затирает соседние поля
    if (ui.clickStr("ntp", mydata.NTPserver, sizeof(mydata.NTPserver)));
    if (ui.clickStr("lg", mydata.ssid, sizeof(mydata.ssid)));
    if (ui.clickStr("ps", mydata.pass, sizeof(mydata.pass)));
    if (ui.clickStr("ap", mydata.owMapApiKey, sizeof(mydata.owMapApiKey)));
    if (ui.clickStr("ct", mydata.owCity, sizeof(mydata.owCity)));
    if (ui.clickStr("api_narod", mydata.NarodmoonApi, sizeof(mydata.NarodmoonApi))) {
      md5(mydata.NarodmoonApi);
      getTemp2(1); // сразу ищем датчики с новым ключом
      //Serial.println(md5str);    
    }
    //if (ui.clickStr("md5_narod", mydata.NarodmoonApiMD5));
    if (ui.clickStr("id_narod", mydata.NarodmoonID, sizeof(mydata.NarodmoonID))) getTemp2(1); // сразу ищем датчики

    if (ui.clickInt("autoshow_sec", mydata.autoshow_min));
    for (byte i = 0; i < mydata.autoshow_slots; i++) {
      char buf[16];
      snprintf(buf, sizeof(buf), "se%d", i);
      if (ui.click(buf)) mydata.autoshow_select_sec[i + 1] = ui.getInt(buf);
    }

    if (ui.clickInt("rad", mydata.mode)) {
      off_effects = 0; on_effects = 0;
      seg_anim_active = false; seg_inited = false;
      for (byte i = 0; i <= 2; i++) {
        if (mydata.mode == i) {
          mydata.display = i;
        }
      }
      //если автосмена режима то 

      /*
        if (valRad==0) {mydata.mode=0; mydata.modedots=0;}//Запускаем таймер для вывода Битка и эфира;
        if (valRad==1) {mydata.mode=1; }
        if (valRad==2) {mydata.mode=2; mydata.modedots=1;}
        if (valRad==3) mydata.mode=3;
        if (valRad==4) mydata.mode=4;
        */
    }
    if (ui.click("WiFi_List_Select")) {
      ui.copyInt("WiFi_List_Select", scan_list_idx);
     // int num = GPinList(const String& s, const String& list);
        strlcpy(mydata.ssid, GPlistIdx(WiFI_List, scan_list_idx).c_str(), sizeof(mydata.ssid));
  }

    for (byte i = 0; i < mydata.autoshow_slots; i++) {
      char buf[16];
      snprintf(buf, sizeof(buf), "sa%d", i);
      if (ui.click(buf)) mydata.autoshow_select[i] = ui.getInt(buf);
      snprintf(buf, sizeof(buf), "se%d", i);
      if (ui.click(buf)) mydata.autoshow_select_sec[i + 1] = ui.getInt(buf);
      snprintf(buf, sizeof(buf), "rm%d", i);
      if (ui.click(buf)) {
        for (byte j = i; j < mydata.autoshow_slots - 1; j++) {
          mydata.autoshow_select[j] = mydata.autoshow_select[j + 1];
          mydata.autoshow_select_sec[j + 1] = mydata.autoshow_select_sec[j + 2];
        }
        mydata.autoshow_slots--;
      }
    }
    if (ui.click("add_slot") && mydata.autoshow_slots < 6) {
      mydata.autoshow_slots++;
      mydata.autoshow_select[mydata.autoshow_slots - 1] = 0;
      mydata.autoshow_select_sec[mydata.autoshow_slots] = 10;
    }

    //******** Яркость индикаторов ********
    if (ui.clickInt("br_auto", mydata.bright_auto));
    if (ui.click("br_man")) {
      mydata.bright_manual = constrain(ui.getInt("br_man"), 0, 100);
      if (mydata.bright_auto && veml_ok) startBrightPreview(mydata.bright_manual);
    }
    if (ui.click("br_hyst")) mydata.bright_hyst = constrain(ui.getInt("br_hyst"), 0, 50);
    for (byte i = 0; i < mydata.bright_levels; i++) {
      char nm[12];
      snprintf(nm, sizeof(nm), "bl%d", i);
      if (i > 0 && ui.click(nm)) mydata.bright_lux[i] = constrain(ui.getInt(nm), 0, 65535);
      snprintf(nm, sizeof(nm), "bp%d", i);
      if (ui.click(nm)) {
        mydata.bright_pct[i] = constrain(ui.getInt(nm), 0, 100);
        startBrightPreview(mydata.bright_pct[i]);  // 3 с показать выбранную яркость
      }
      snprintf(nm, sizeof(nm), "brm%d", i);
      if (i > 0 && mydata.bright_levels > 2 && ui.click(nm)) {
        for (byte j = i; j < mydata.bright_levels - 1; j++) {
          mydata.bright_lux[j] = mydata.bright_lux[j + 1];
          mydata.bright_pct[j] = mydata.bright_pct[j + 1];
        }
        mydata.bright_levels--;
        if (bright_level >= mydata.bright_levels) bright_level = mydata.bright_levels - 1;
        break;
      }
    }
    if (ui.click("br_add") && mydata.bright_levels < BRIGHT_MAX_LEVELS) {
      byte n = mydata.bright_levels;
      uint32_t last = mydata.bright_lux[n - 1];
      mydata.bright_lux[n] = (uint16_t)min<uint32_t>(last ? last * 2 : 10, 65535);
      mydata.bright_pct[n] = mydata.bright_pct[n - 1];
      mydata.bright_levels++;
    }

    if (ui.click("timeZone")) {
      mydata.GMT = ui.getInt("timeZone") - 12;
      Serial.println(mydata.GMT);
      NTPClientUpdate();

    }
    if (ui.click("lng")) {
      mydata.lng = ui.getInt("lng");
      Serial.println(mydata.lng);
    }

    if (ui.clickInt("animations_dots", mydata.animdots)) {}
    if (ui.clickInt("random_dots_switch", mydata.dots_switch)) {}

    if (ui.clickInt("random_autoshow_switch", mydata.random_autoshow_switch)) {}
    if (ui.clickInt("autoshow_animations_select", mydata.autoshow_animations_select)) {}

    if (ui.clickInt("seconds_switch", mydata.seconds_switch)) {
      // if (mydata.modetime==0); //{mydata.modetime=0;}//Запускаем таймер для вывода Битка и эфира;
      //if (mydata.modetime==1); //{mydata.modetime=1;}
    };
    if (ui.clickInt("auto_show_switch", mydata.autoshow_switch));
    if (ui.clickInt("anim_change", mydata.anim_change));

    // if (ui.clickInt("rad1", valRad)) disp=0;
    // data.update();
    data.updateNow();
  }
  // было обновление
  if (ui.update()) {
    // 1. ищем, какой компонент запрашивает обновление
    // и вручную отправляем рандомное значение 

    if (ui.update("lg")) ui.answer(mydata.ssid);
    if (ui.update("temperature")) ui.answer(bmetemperature);
    if (ui.update("humudity")) ui.answer(bmehumudity);
    if (ui.update("pressure")) ui.answer(bmepressure);
    if (ui.update("altitude")) ui.answer(altitude);
    if (ui.update("lux")) ui.answer(vemllux);
    if (ui.update("blvl")) {
      if (mydata.bright_auto && veml_ok) ui.answer(bright_level + 1);
      else ui.answer(String("-"));
    }
    if (ui.update("bpct")) ui.answer(bright_target_pct);
    if (ui.update("optemp")) ui.answer(optemperature);
    if (ui.update("ophum")) ui.answer(ophumidity);
    if (ui.update("oppres")) ui.answer(oppressure);

    if (ui.update("timesystem")) {
      char a[16];
      sprintf_P(a, (PGM_P)F("%02d:%02d:%02d"), hour, minute, second);
      ui.answer(a);
    }
    if (ui.update("btc")) ui.answer(pricebtc);
    if (ui.update("eth")) ui.answer(priceeth);
    if (ui.update("usdrub")) ui.answer(usdRubRate);
    /*temperature,humudity,pressure,lux
    if (ui.update("t1")) ui.answer(random(100));
    //if (ui.update("t1")) ui.answer(bmetemperature);
    if (ui.update("lb")) ui.answer(random(1000));
    if (ui.update("lbb")) ui.answer(random(1000));
    if (ui.update("ch")) ui.answer(random(2));
    if (ui.update("led")) ui.answer(random(2));
    if (ui.update("sw")) ui.answer(random(2));
    if (ui.update("txt")) ui.answer(random(1000));

    // 2. автоматическое обновление из переменной
    ui.updateInt("num", bmetemperature);
    ui.updateString("pass", valPass);
    ui.updateInt("spn", valSpin);
    ui.updateInt("sld", valSlider);
    ui.updateDate("date", valDate);
    ui.updateTime("time", valTime);
    ui.updateColor("col", valCol);
    ui.updateInt("sel", valSelect);
    ui.updateInt("rad", valRad);
    */
  }
  if (ui.click("btn")) {
    // отправляем обратно в "монитор" содержимое поля, оно пришло по клику кнопки
    ui.log.println(ui.getString("btn"));
  }
}