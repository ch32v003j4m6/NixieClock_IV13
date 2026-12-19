#include "SPI.h"
#include "timer2Minim.h"
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <Arduino_JSON.h>
#include <HTTPClient.h>
#include <WiFi.h>
#include <esp_wifi.h>
#include <Adafruit_VEML7700.h>
#include <GyverBME280.h> 
#include <ESPmDNS.h>
#include <ArduinoOTA.h>
#include <LittleFS.h>
#include <FileData.h>
#include <GyverPortal.h>
#include <MD5.h>
#include <stdarg.h>
// Необходимо форматировать LittleFS только при первом запуске
#define FORMAT_LITTLEFS_IF_FAILED true

GyverPortal ui(&LittleFS); // для вывода файлов

// Логи
#define LOG_ENTRIES 64
#define LOG_LINE_LEN 80
struct LogEntry {
  uint32_t time;
  char level;
  char msg[LOG_LINE_LEN];
};
LogEntry log_entries[LOG_ENTRIES];
byte log_write_idx = 0;
byte log_count = 0;

void log_add(char level, const char* fmt, ...) {
  char buf[LOG_LINE_LEN];
  va_list args;
  va_start(args, fmt);
  vsnprintf(buf, LOG_LINE_LEN, fmt, args);
  va_end(args);
  uint32_t now = millis();
  log_entries[log_write_idx].time = now;
  log_entries[log_write_idx].level = level;
  strncpy(log_entries[log_write_idx].msg, buf, LOG_LINE_LEN - 1);
  log_entries[log_write_idx].msg[LOG_LINE_LEN - 1] = 0;
  log_write_idx = (log_write_idx + 1) % LOG_ENTRIES;
  if (log_count < LOG_ENTRIES) log_count++;
  Serial.printf("[%lu] %c: %s\n", now, level, buf);
}

#define BRIGHT_MAX_LEVELS 8 // максимум уровней яркости в веб-интерфейсе

//*******************Переменные которые будут храниться в памяти
struct Data {
  char ssid[40];
  char pass[64]; // WPA до 63 символов (в v1 было 20, см. migrateV1 в setup.h)
  char owMapApiKey[60];
  char owCity[40];
  char NTPserver[40];
  char NarodmoonApi[20];
  char NarodmoonApiMD5[40];
  char NarodmoonID[10];
  char NameSensor[5][20];
  byte display, mode, animdots, modetime, lng, 
  displaypressure, displayhumidity, displaytemperature;
  int GMT;
  boolean dots_switch, seconds_switch, autoshow_switch, random_autoshow_switch, sw1,sw2,sw3,sw4,sw5;
  bool dispset[7] = {true, true, true, true, true, true, true};
  byte nrd_sens0,nrd_sens1,nrd_sens2;
  byte nrd_sens[5];//номер датчика narodmon
  byte nrd_type_sensor[6];
  byte autoshow_min, autoshow_slots, autoshow_select[6], autoshow_select_sec[7], autoshow_animations_select;
  byte anim_change = 0;
  // --- v3: яркость индикаторов по датчику освещённости ---
  byte bright_auto;                         // 1 — по датчику, 0 — ручная
  byte bright_manual;                       // ручная яркость, %
  byte bright_levels;                       // число уровней (2..BRIGHT_MAX_LEVELS)
  byte bright_hyst;                         // гистерезис переключения уровней, %
  uint16_t bright_lux[BRIGHT_MAX_LEVELS];   // нижняя граница уровня, лк (у первого всегда 0)
  byte bright_pct[BRIGHT_MAX_LEVELS];       // яркость уровня, % (100 — максимум)
   
};
// Размеры Data прошлых версий (для миграции в setup.h)
#define DATA_V1_SIZE 432  // pass[20]
#define DATA_V2_SIZE 476  // pass[64]
#define DATA_V3_SIZE 504  // + настройки яркости
static_assert(sizeof(Data) == DATA_V3_SIZE, "Data layout changed: update migration in setup.h");
Data mydata;
FileData data(&LittleFS, "/setting.dat", 'B', &mydata, sizeof(mydata));

Adafruit_VEML7700 veml = Adafruit_VEML7700();
GyverBME280 bme;

TaskHandle_t Task_0;
TaskHandle_t Task_1;

// Определение NTP-клиента для получения времени
WiFiUDP ntpUDP;
NTPClient timeClient(ntpUDP,mydata.NTPserver, mydata.GMT);//"pool.ntp.org"
bool time_synced = false;          // время получено от NTP (до этого на индикаторах прочерки)
bool ntp_begun = false;
SemaphoreHandle_t ntpMutex = NULL; // NTPClient вызывается из обеих задач


const char* SYMBOLBTC = "BTC";
const char* SYMBOLETH = "ETH";
const char* CONVERT_TO = "usd";
int pricebtc, priceeth;
int TempValue;
int num, num1, num2, num3, num4, num5,num6;

SPIClass * hspi = NULL;
#define CS_ON_HSPI (GPIO.out_w1ts = ((uint32_t)1 << 15))  
#define CS_OFF_HSPI (GPIO.out_w1tc = ((uint32_t)1 << 15))
#define HSPI_MISO   12
#define HSPI_MOSI   13
#define HSPI_SCLK   14
#define HSPI_SS     15
#define G 16

const int PWM_CHANNEL = 0;    // ESP32 имеет 16 каналов, которые могут генерировать 16 независимых сигналов.
const int PWM_FREQ = 15000;     // Официальный пример ESP32 использует частоту 5000 Гц.
const int PWM_RESOLUTION = 8; // Мы будем использовать то же разрешение, что и Uno (8 бит, 0-255), но ESP32 может достигать 16 бит.

// Максимальное значение рабочего цикла, основанное на разрешении ШИМ (будет 255, если разрешение составляет 8 бит)
const int MAX_DUTY_CYCLE = (int)(pow(2, PWM_RESOLUTION) - 1);
const int LED_OUTPUT_PIN = 16;

byte second, minute, hour,newsecond, newminute, newhour, dayOfWeek, day, dayOfMonth, month, year, minsCount, hourCount, cryptoCount;
boolean updateCrypto = true;  

//Массив с десятичным представлением символов из библиотеки AlexGiver
static const uint8_t _segCharMap[] PROGMEM = {
  0,     //   0x20 32
  0x04,  // ! 0x21 33
  0x44,  // " 0x22 34
  0xC6,  // # 0x23 35
  0x69,  // $ 0x24 36
  0x3A,  // % 0x25 37
  0xED,  // & 0x26 38
  0x40,  // ' 0x27 39
  0xC9,  // ( 0x28 40
  0x0F,  // ) 0x29 41
  0x9C,  // * 0x2a 42
  0xE0,  // + 0x2b 43
  0x03,  // , 0x2c 44
  0x80,  // - 0x2d 45
  0,     // . 0x2e 46 !
  0x24,  // / 0x2f 47

  0x7E,  // 0 0x30 48
  0x06,  // 1 0x31 49
  0xEC,  // 2 0x32 50
  0xAE,  // 3 0x33 51
  0x96,  // 4 0x34 52
  0xBA,  // 5 0x35 53
  0xFA,  // 6 0x36 54
  0x0E,  // 7 0x37 55
  0xFE,  // 8 0x38 56
  0xBE,  // 9 0x39 57

  0x09,  // : 0x3a 58
  0x0B,  // ; 0x3b 59
  0xA1,  // < 0x3c 60
  0x21,  // = 0x3d 61
  0x23,  // > 0x3e 62
  0xAC,  // ? 0x3f 63
  0xAF,  // @ 0x40 64

  0xDE,  // A 0x41 65
  0xF2,  // B 0x42 66
  0x78,  // C 0x43 67
  0xE6,  // D 0x44 68
  0xF8,  // E 0x45 69
  0xD8,  // F 0x46 70
  0x7A,  // G 0x47 71
  0xD2,  // H 0x48 72
  0x50,  // I 0x49 73
  0x66,  // J 0x4a 74
  0xDA,  // K 0x4b 75
  0x70,  // L 0x4c 76
  0x4A,  // M 0x4d 77
  0x5E,  // N 0x4e 78
  0x7E,  // O 0x4f 79
  0xDC,  // P 0x50 80
  0x9E,  // Q 0x51 81
  0x5C,  // R 0x52 82
  0xBA,  // S 0x53 83
  0xF0,  // T 0x54 84
  0x76,  // U 0x55 85
  0x36,  // V 0x56 86
  0x34,  // W 0x57 87
  0xD6,  // X 0x58 88
  0xB6,  // Y 0x59 89
  0xAC,  // Z 0x5a 90

  0xC9,  // [ 0x5b 91
  0x60,  // \ 0x5c 92
  0x0F,  // ] 0x5d 93
  0x4C,  // ^ 0x5e 94
  0x01,  // _ 0x5f 95
  0x04,  // ` 0x60 96

  // 97..122 lowercase

  0xC9,  // { 0x7b 123
  0x06,  // | 0x7c 124
  0x0F,  // } 0x7d 125
  0x20,  // ~ 0x7e 126
//127....175
  0x9C,  // ° 176 знак градуса 69 место
};

char textbuffer[7]="";//6 символов и нулевой байт
//char SensorsAutoShowSelect[100];
char buffer[7]="";//6 символов и нулевой байт
String lost= "WIFI lost please connect to 192-168-4-1      ";
//String SensorsNarodMon[20];
// Источники данных для автопоказа — фиксированные позиции в SensorsAutoShow[]
#define SRC_BTC     0
#define SRC_ETH     1
#define SRC_USDRUB  2
#define SRC_BME_T   3
#define SRC_BME_P   4
#define SRC_BME_H   5
#define SRC_BME_ALT 6
#define SRC_OWM_T   7
#define SRC_OWM_P   8
#define SRC_OWM_H   9
#define SRC_NAROD   10   // далее до NAROD_MAX датчиков narodmon.ru
#define NAROD_MAX   8
const char* SRC_NAMES[SRC_NAROD] = {"BTC","ETH","USD/RUB","BME280 t","BME280 P","BME280 H","BME280 alt","OWM t","OWM P","OWM H"};
String SensorsAutoShow[SRC_NAROD + NAROD_MAX]; // строки для индикаторов (до 6 символов)
String SensorsAutoShowSelect;   // подписи для списка в веб-интерфейсе
String SensorsAutoShowSelect2;  // значения для индикаторов (индексы совпадают с подписями)

// Датчики narodmon.ru, найденные автоматически
enum { NK_OTHER = 0, NK_TEMP, NK_HUM, NK_PRESS, NK_SIGNAL };
struct NarodSensor {
  uint32_t id;
  byte type;
  float value;
  char name[32];
  char unit[12];
};
NarodSensor narod_sensors[NAROD_MAX];
byte narod_count = 0;
char narod_status[64] = "";    // ошибка последнего запроса (пусто — ОК)
char narod_dev_name[40] = "";
SemaphoreHandle_t srcMutex = NULL;  // защита данных источников: пишет Task0, читает Task1

String WiFI_List;
char WiFI_ssid;

// Бит десятичной точки в _segCharMap (раскладка: bit0=DP, 1=C, 2=B, 3=A, 4=F, 5=D, 6=E, 7=G)
#define SEG_DP 0x01
#define SEG_MASK ((byte)~SEG_DP)

byte dec_buffer[6];

unsigned long previousMillis;

timerMinim TimeTimer(1000); //Таймер для рассчета времени
timerMinim timerTIME(40);
timerMinim ligtSensorTimer(100); // таймер мигания цифры в настройках
timerMinim RandomTimer(150);
timerMinim SensorTimerI2C(3000); // Время обновления датчиков и яркости индикаторов
timerMinim DotTimer(1000);//Таймер для переключение точек
timerMinim DotRandomTimer(60000);//Таймер для переключение точек
timerMinim mooveNixie(100);//движение массива

int vemlvalue, vemllux;
bool veml_ok = false;              // датчик VEML7700 найден
byte bright_level = 0;             // текущий уровень яркости (индекс)
byte bright_target_pct = 100;      // целевая яркость, %
int bright_duty = -1;              // текущая скважность ШИМ (-1 — ещё не задана)
bool bright_preview = false;       // предпросмотр яркости при настройке уровня
uint32_t bright_preview_start = 0;
byte bright_preview_pct = 0;

int bmevalue, bmehumudity, bmepressure, bmetemperature, altitude;
int  oppressure, ophumidity, optemperature, narodpressure, narodhumidity, narodtemperature;
bool bme_ok = false;
bool owm_ok = false;
int usdRubRate;
int bvs[4];//Buffer Value sensors

int brightnessIV13;
byte brightnesscount;

//Переменные для анимации
int Counter = 6;
byte off_effects = 0;
byte on_effects = 0;
boolean flip;
boolean timerstart = false;
boolean timeon = true;//Вспомогательное булевое значение для включение анимации точек
byte dmoove = 0;
boolean dmooveright = true;
boolean dmooveleft = false;
int auto_show_counter;
byte scan_list_idx;
bool wifi_dc_state = false;

//AP mode scrolling
bool ap_show_scroll = false;
int ap_scroll_pos = 0;
timerMinim apScrollTimer(700);
timerMinim wifiRetryTimer(30000); // интервал повторного подключения к WiFi
const char ap_scroll_text[] = "  CONNECT 13-AP  CON";

//Segment animation state
bool seg_anim_active = false;
byte seg_current[6];
byte seg_target[6];
bool seg_inited = false;
uint8_t getCharCode(char symb);
/////////////////////////