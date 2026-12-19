//**********************************Подключаемся к coingecko и получаем значение btc, eth и курс USD/RUB**********************************
void getCrypto(){
   
   byte j=11;
    while (j<=13) {
      SensorsAutoShow[j]="";
      SensorsDisplay[j]="";
      j++;
    }
   String serverPath = "https://api.coingecko.com/api/v3/simple/price?ids=bitcoin,ethereum,tether&vs_currencies=USD,RUB";
   String jsonBuffer = httpGETRequest(serverPath.c_str());
   JSONVar myObject = JSON.parse(jsonBuffer);
   pricebtc = myObject["bitcoin"]["usd"]; 
   priceeth = myObject["ethereum"]["usd"];
   usdRubRate = (int)myObject["tether"]["rub"];

   SensorsAutoShow[11]+=",";
   if (pricebtc < 100000) SensorsAutoShow[11]+="B"; // "B" + 6 цифр не влезает в 6 индикаторов
   SensorsAutoShow[11]+=pricebtc;

   SensorsAutoShow[12]+=",";
   SensorsAutoShow[12]+="E";
   SensorsAutoShow[12]+=priceeth;

   SensorsDisplay[11]+=",";
   SensorsDisplay[11]=pricebtc;
   SensorsDisplay[11]+="B";

   SensorsDisplay[12]+=",";
   SensorsDisplay[12]=priceeth;
   SensorsDisplay[12]+="E";

   SensorsAutoShow[13]+=",";
   SensorsAutoShow[13]+="P";
   SensorsAutoShow[13]+=usdRubRate;

   SensorsDisplay[13]+=",";
   SensorsDisplay[13]="P";
   SensorsDisplay[13]+=usdRubRate;

}
