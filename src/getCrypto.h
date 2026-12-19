//**********************************Подключаемся к coingecko и получаем значение btc, eth и курс USD/RUB**********************************
void getCrypto(){
  String jsonBuffer = httpGETRequest("https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ethereum,tether&vs_currencies=USD,RUB");
  JSONVar o = JSON.parse(jsonBuffer);
  if (JSON.typeof(o) != "object" || JSON.typeof(o["bitcoin"]) != "object") {
    log_add('W', "CoinGecko request failed");   // оставляем прежние значения (часто 429 — лимит запросов)
    return;
  }
  pricebtc = (int)(double)o["bitcoin"]["usd"];
  priceeth = (int)(double)o["ethereum"]["usd"];
  usdRubRate = (int)lround((double)o["tether"]["rub"]);

  xSemaphoreTake(srcMutex, portMAX_DELAY);
  // "B" + 6 цифр не влезает в 6 индикаторов
  SensorsAutoShow[SRC_BTC] = (pricebtc < 100000 ? String("B") : String()) + pricebtc;
  SensorsAutoShow[SRC_ETH] = String("E") + priceeth;
  SensorsAutoShow[SRC_USDRUB] = String("P") + usdRubRate;
  xSemaphoreGive(srcMutex);
}
