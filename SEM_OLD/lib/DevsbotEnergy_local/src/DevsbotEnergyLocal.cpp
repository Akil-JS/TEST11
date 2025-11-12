#include "esp32-hal-gpio.h"
#include "DevsbotEnergyLocal.h"



#define DEBUG_devsbot  // Devsbot debug console

#ifdef DEBUG_devsbot
#define debugLogln(x) Serial.println(x)
#define debugLog(x) Serial.print(x)
#else
#define debugLog(...)
#define debugLogln(...)
#endif


TaskHandle_t sdCardTaskHandle = NULL;
TaskHandle_t dataTaskHandle=NULL;
TaskHandle_t TaskHandle_PostData_Start_S1=NULL;  // Task handle
SemaphoreHandle_t xHttpMutex=NULL;


DynamicJsonDocument  doc(1024);
SocketIOclient socketIO;
Preferences preferences;
extern readMeterData energy;
meterParams mtrparam[12];
extern sdcard card;
AsyncWebServer myserver(80);




void Devsbot::WiFiEvent(WiFiEvent_t event) 
{
  Serial.printf("[WiFi-event] event: %d\n", event);

  switch (event) 
    {

        //case SYSTEM_EVENT_STA_CONNECTED:
        case ARDUINO_EVENT_WIFI_STA_CONNECTED:
            Serial.println("WiFi Connected ");
            break;

        //case SYSTEM_EVENT_STA_DISCONNECTED:
        case ARDUINO_EVENT_WIFI_STA_DISCONNECTED:
            Serial.println("WiFi disconnected");
            dBot.wifiStatus = 0;
            break;
        //case SYSTEM_EVENT_STA_LOST_IP:
        case ARDUINO_EVENT_WIFI_STA_LOST_IP:
            Serial.println("Lost IP address");
            dBot.wifiStatus = 0;
            break;
       // case SYSTEM_EVENT_STA_GOT_IP:
        case ARDUINO_EVENT_WIFI_STA_GOT_IP:
            Serial.println("Got IP address");
            Serial.print("device connected : ");Serial.println(WiFi.SSID());
            dBot.wifiStatus = 1;
            break;
        case ARDUINO_EVENT_WIFI_AP_STACONNECTED:
            Serial.println("station got conneted to ESP32");
            break;
        case ARDUINO_EVENT_WIFI_AP_STAIPASSIGNED:
            Serial.println("Station got its ip");
        case ARDUINO_EVENT_WIFI_AP_STADISCONNECTED:
            Serial.println("Station got disconnected");

        default:
            break;
    }
}

void Devsbot:: begin()
{
  WiFi.onEvent(std::bind(&Devsbot::WiFiEvent, this, std::placeholders::_1));
  debugLogln("Hello i am devsbot...!\n");
  debugLogln("passing only a macid\n");
  Serial.print("MAC ID : ");Serial.println(WiFi.macAddress());

  // Initialize the SPIFFS file system
  while(!SPIFFS.begin(true)){}
  debugLogln("SPIFFS was Successfully initialized\n");

  xHttpMutex = xSemaphoreCreateMutex();
    if (xHttpMutex == NULL) 
      Serial.println("xHttpMutexFailed to create mutex");


  if((!devicePreProvisionData()) && (!SPIFFS.exists("/network_data.json")))
  {
    Serial.printf("save the ssid and password from preprovison to network file\n");
    saveNetworkData(preSsid,prePassword,String(deviceconnectivity));
  }

  EEPROMfirmwareVersion();
  
// ADD GSM Logic:
if (deviceconnectivity == 1) // Assuming 1 = GPRS, 0 = WiFi from your JSON
{
    // Initialize the GSM Manager
    if (gsmManager.init(dBot.gsmApn)) 
    {
        // Try to connect
        if (gsmManager.connect()) 
        {
            dBot.wifiStatus = 1; // Use wifiStatus to mean "connected"
            AuthToken(NULL);     // Proceed with Devsbot logic
        }
        else
        {
            dBot.wifiStatus = 0;
            deviceLog("GSM GPRS connection failed.");
        }
    }
    else
    {
        dBot.wifiStatus = 0;
        deviceLog("GSM modem initialization failed.");
    }
}
else if (deviceconnectivity == 0) // Fallback to WiFi (if connectivity == 0)
{
    if(getNetworkDetails())
    {
      AuthToken(NULL);
    }
    // ... existing WiFi/AP mode logic ...
}
  else
  {
    if (!SPIFFS.exists("/network_data.json"))
      notConnetedtoNetwork=1;
    // socketIOConnection();
    if (SPIFFS.exists("/meter_Address.json"))
    {
      meterAddressData();
      meterAddInSpiff=1;
    }
    return;
  }
}



void Devsbot:: RWToEEPROM(const char* authToken) //perform both read and write 
{
  bool checkval;
  preferences.begin("devsbot", false);
  if(!preferences.getBool("check",0)) // writing a authtoke to EEPROM once ,if check is not there in namespcae it will return a 0 ,while opening a eeprom for a first time it will return a 0
  {
    debugLogln("writing a authtoken to a EEPROM...\n"); //put devcie log here
    preferences.putBool("check",1); // check variable make a check key value to 1 again if we open a  namespce devsbot it value set to 1
    preferences.putString("authtoken",authToken);
  }
  checkval=preferences.getBool("check",defaultCheckVal);
  devsbotAuthToken=preferences.getString("authtoken","");
  debugLog("authtoken read from RWEEPROM :  ");debugLogln(devsbotAuthToken);
  debugLog("checkval :  ");debugLogln(checkval);
  preferences.end();
}

void Devsbot:: ReadOnlyEEPROM()
{
  preferences.begin("devsbot", true);
  devsbotAuthToken=preferences.getString("authtoken","");
  debugLog("authtoken read from Read only EEPROM :  ");debugLogln(devsbotAuthToken);
  preferences.end();
}





void Devsbot ::wifiConnectionChecking(String ssid,String passwrd)
{
  WiFi.begin(ssid.c_str(),passwrd.c_str());
  Serial.printf("wifi connection cheking begin..\n");
  uint64_t wifiStartMillis = millis();
  uint64_t wifiEndMillis = wifiStartMillis + wifiWating;
  if(wifiStatus != 1)
  {
    while(wifiStartMillis <= wifiEndMillis)
    {
      wifiStartMillis = millis();
      if (wifiStatus == 1)
      {
        debugLog("Device connected to: ");debugLogln(WiFi.SSID());
        delay(100);
        //vTaskDelay(200/portTICK_PERIOD_MS);
        debugLog("device local IP : ");debugLogln(WiFi.localIP());
        if(devsbotAuthToken!="")
          deviceLog("Device connected to:  " + String(WiFi.SSID()) + "password: " + String(WiFi.psk()));
       // deviceLog("Device connected to:  " + String(WiFi.SSID()));
        break;
      }
    }
  }
  Serial.printf("wifi connection End..\n");
}



void Devsbot::EEPROMfirmwareVersion()
{
  preferences.begin("version", false); //prefernece version .
  if(!preferences.getBool("tempVal",0))
  {
    Serial.printf("put a firmVersion to EEPROM\n");
    preferences.putBool("tempVal",1);
    preferences.putFloat("firmVersion",1.0);
  }
  deviceFirmwareVersion=preferences.getFloat("firmVersion",defaultFirmwareVersion); // it will return a defaultFirmwareVersion version if there is no key of firmwareVersion
  Serial.printf("read a firmware Version from a EEPROM");
  debugLog("device Frimware version : ");debugLogln(deviceFirmwareVersion);
  preferences.end();
}

/*String Devsbot::sendHttpRequest(String endpoint,String payload, char *method) 
{
  HTTPClient httpClient;
  httpMethodTaken=1; //flag to make a http post 
  uint8_t provisionCnt=0;
  String responseString="";
  int statusCode;
 
  
  debugLog("jwtToken : ");debugLogln(jwtToken);
  while(1)
  {
    if (strcmp(method, "POST") == 0) 
    {
      debugLogln("post method");
      httpClient.begin(endpoint);
      httpClient.addHeader("Authorization", "Bearer " + jwtToken);
      httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
      statusCode=httpClient.POST(payload);
    } 
    else 
    {
      debugLogln("GET method");
      httpClient.begin(endpoint);
      httpClient.addHeader("Authorization","Bearer " + jwtToken);
      statusCode=httpClient.GET();
    }
    responseString = httpClient.getString();
    if(statusCode!=200)
    {
      provisionCnt++;
      debugLog("response code : ");debugLogln(statusCode);
      httpClient.end();
      if(wifiStatus==0)
        return responseString;
        //reconnectingToWifi();
      
      if(provisionCnt==apiHitCnt)
      {
        debugLogln("fail to get a provision data ");
        // deviceLog("fail to get a provision data ");
        break;
      }
    }
    else if(statusCode==200)
    {
      break;
    }
    
  }
  httpClient.end();

  if(responseString!="")
  {
    httpMethodTaken=0;
    return responseString;
  }
  else
  {
    httpMethodTaken=0;
    return String(statusCode);
  }
}*/


/*String Devsbot::sendHttpRequest(String endpoint,String payload, char *method) 
{
  HTTPClient httpClient;
  httpMethodTaken=1; //flag to make a http post 
  uint8_t provisionCnt=0;
  String responseString="";
  int statusCode;
 
  
  debugLog("jwtToken : ");debugLogln(jwtToken);
  while(1)
  {
    if (strcmp(method, "POST") == 0) 
    {
      debugLogln("post method");
      httpClient.begin(endpoint);
      httpClient.addHeader("Authorization", "Bearer " + jwtToken);
      httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
      statusCode=httpClient.POST(payload);
    } 
    else 
    {
      debugLogln("GET method");
      httpClient.begin(endpoint);
      httpClient.addHeader("Authorization","Bearer " + jwtToken);
      statusCode=httpClient.GET();
    }
    // responseString = httpClient.getString();
    if(statusCode!=200)
    {
      provisionCnt++;
      debugLog("response code : ");debugLogln(statusCode);
      httpClient.end();
      if(wifiStatus==0)
      {
        httpMethodTaken=0;
        return String(statusCode);
      }
        // break;
        //reconnectingToWifi();
      
      if(provisionCnt==apiHitCnt)
      {
        debugLogln("fail to get a provision data ");
        httpMethodTaken=0;
        return String(statusCode);
        // deviceLog("fail to get a provision data ");
        // break;
      }
    }
    else if(statusCode==200)
    {
      break;
    }
    
  }
  //httpClient.end();
if(strcmp(method, "OTA") == 0)
{
  int contentLength = httpClient.getSize();
  bool canBegin = Update.begin(contentLength);

  if (!canBegin) 
  {
    Serial.println("Not enough space to begin OTA");
    httpClient.end();
    httpMethodTaken=0;
    return "0";
  }

  WiFiClient* stream = httpClient.getStreamPtr();
  size_t written = 0;

  const int chunkSize = 1024;
  uint8_t buff[chunkSize] = {0};
  uint64_t lastDataTime=millis();

  while (httpClient.connected() && written < contentLength) 
  {
    Serial.println("inside a while of httpClient");
    size_t available = stream->available();
    Serial.print("available");Serial.println(available);
    if (available) 
    {
      size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
      Serial.print("len : ");Serial.println(len);
      size_t writtenThisChunk = Update.write(buff, len);
      Serial.print("writtenThisChunk");Serial.println(writtenThisChunk);
      if (writtenThisChunk != len) 
      {
        Serial.println("Failed to write the received chunk to flash");
        httpClient.end();
        Update.end();
        break;
      }
      written += writtenThisChunk;
      Serial.printf("Written: %u/%u bytes\n", written, contentLength);
      Serial.println();

      lastDataTime=millis();
    }
    else
    {
      if (millis() - lastDataTime > (40*1000)) 
      {
        Serial.println("Timeout: No data received from server!");
        httpClient.end();
        break;
      }
    }
    vTaskDelay(10/portTICK_PERIOD_MS); // Small delay to allow other tasks
  }

  if (Update.end(true)) 
  {
    Serial.println("OTA update completed successfully");
    if (Update.isFinished()) 
    {
      // firmwareVersionSend();
      Serial.println("Update successfully finished. need to sendFirwareVersion");
      httpClient.end();
      httpMethodTaken=0;
      return "1";
      // ESP.restart();
    } 
    else 
    {
      Serial.println("Update not finished? Something went wrong!");
      ESP.restart();
    }
  } 
  else 
  {
    Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
    ESP.restart();
  }
}
else
  responseString = httpClient.getString();


  httpClient.end();
  httpMethodTaken=0;

  if(responseString!="")
    return responseString;
  else
    return String(statusCode);
}*/



String Devsbot::sendHttpRequest(String endpoint,String payload, char *method) 
{

  if(xSemaphoreTake(xHttpMutex, portMAX_DELAY) == pdTRUE)
  {
    HTTPClient httpClient;
    httpMethodTaken=1; //flag to make a http post 
    uint8_t provisionCnt=0;
    String responseString="";
    int statusCode;
  
    
    debugLog("jwtToken : ");debugLogln(jwtToken);
    while(1)
    {
      if (strcmp(method, "POST") == 0) 
      {
        debugLogln("post method");
        httpClient.begin(endpoint);
        httpClient.addHeader("Authorization", "Bearer " + jwtToken);
        httpClient.addHeader("Content-Type", "application/x-www-form-urlencoded");
        statusCode=httpClient.POST(payload);
      } 
      else 
      {
        debugLogln("GET method");
        httpClient.begin(endpoint);
        httpClient.addHeader("Authorization","Bearer " + jwtToken);
        statusCode=httpClient.GET();
      }
      // responseString = httpClient.getString();
      if(statusCode!=200)
      {
        provisionCnt++;
        debugLog("response code : ");debugLogln(statusCode);
        httpClient.end();
        if(wifiStatus==0)
        {
          httpMethodTaken=0;
          xSemaphoreGive(xHttpMutex);
          return String(statusCode);
        }
          // break;
          //reconnectingToWifi();
        
        if(provisionCnt==apiHitCnt)
        {
          debugLogln("fail to get a provision data ");
          httpMethodTaken=0;
          xSemaphoreGive(xHttpMutex);
          return String(statusCode);
          // deviceLog("fail to get a provision data ");
          // break;
        }
      }
      else if(statusCode==200)
      {
        break;
      }
      
    }
    //httpClient.end();
  if(strcmp(method, "OTA") == 0)
  {
    int contentLength = httpClient.getSize();
    bool canBegin = Update.begin(contentLength);

    if (!canBegin) 
    {
      Serial.println("Not enough space to begin OTA");
      httpClient.end();
      httpMethodTaken=0;
      xSemaphoreGive(xHttpMutex);
      return "0";
    }

    WiFiClient* stream = httpClient.getStreamPtr();
    size_t written = 0;

    const int chunkSize = 1024;
    uint8_t buff[chunkSize] = {0};
    uint64_t lastDataTime=millis();


    while (httpClient.connected() && written < contentLength) 
    {
      Serial.println("inside a while of httpClient");
      size_t available = stream->available();
      Serial.print("available");Serial.println(available);
      if (available) 
      {
        size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
        Serial.print("len : ");Serial.println(len);
        size_t writtenThisChunk = Update.write(buff, len);
        Serial.print("writtenThisChunk");Serial.println(writtenThisChunk);
        if (writtenThisChunk != len) 
        {
          Serial.println("Failed to write the received chunk to flash");
          httpClient.end();
          Update.end();
          break;
        }
        written += writtenThisChunk;
        Serial.printf("Written: %u/%u bytes\n", written, contentLength);
        Serial.println();
        lastDataTime=millis();

      }
      else
      {
        if (millis() - lastDataTime > (40*1000)) 
        {
          Serial.println("Timeout: No data received from server!");
          httpClient.end();
          break;
        }
      }
      
      vTaskDelay(10/portTICK_PERIOD_MS); // Small delay to allow other tasks
    }

    if (Update.end(true)) 
    {
      Serial.println("OTA update completed successfully");
      if (Update.isFinished()) 
      {
        // firmwareVersionSend();
        Serial.println("Update successfully finished. need to sendFirwareVersion");
        httpClient.end();
        httpMethodTaken=0;
        xSemaphoreGive(xHttpMutex);
        return "1";
        // ESP.restart();
      } 
      else 
      {
        Serial.println("Update not finished? Something went wrong!");
        ESP.restart();
      }
    } 
    else 
    {
      Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
      ESP.restart();
    }
  }
  else
    responseString = httpClient.getString();


    httpClient.end();
    httpMethodTaken=0;
    xSemaphoreGive(xHttpMutex);

    if(responseString!="")
      return responseString;
    else
      return String(statusCode);
  }
  else
  {
    Serial.printf("xHttpMutex is taken ");
  }
}


bool Devsbot::postDataToServer(uint8_t slaveid,uint8_t virtualpin,bool Status)
{
  uint8_t postflag=0;
  if( xSemaphoreTake(xHttpMutex, portMAX_DELAY) == pdTRUE)
  {
    if(wifiStatus==1)
    {
      HTTPClient httpMadura;
      Serial.printf("##############post data to Server###############\n");
      Serial.printf("slave id : %d, virtualpin : %d , stautus : %d\n",slaveid,virtualpin,Status);
      //dBot.deviceLog("slave id :" + String(slaveid) + "status" + String(Status));
      String ledStatusResponse;
      int ledStausResponseCode;
      uint8_t apiJsonResponse;
      String ledStatusRequest= "slave_id=" + String(slaveid) + "&gateway_api_id=" + devsbotAuthToken + "&pin=" + String(virtualpin) + "&activity_status=" + Status;

      Serial.print("ledStatusRequest : ");Serial.println(ledStatusRequest);
      Serial.println(ledStartStopApiURL + ledStatusRequest);
      httpMadura.begin(ledStartStopApiURL);
      // httppost=1;
      httpMadura.addHeader("Authorization", "Bearer " + jwtToken);
      httpMadura.addHeader("Content-Type", "application/x-www-form-urlencoded");
      ledStausResponseCode=httpMadura.POST(ledStatusRequest);
      Serial.printf("led status posted to server\n\n");
      if(ledStausResponseCode!=200)
      {

        Serial.print("ledStatus Response code : ");Serial.println(ledStausResponseCode);
      // dBot.deviceLog("ledStatus Response code :  " + String(ledStausResponseCode));
        httpMadura.end();
        postflag=0;
      }
      else if(ledStausResponseCode==200)
      {
        ledStatusResponse=httpMadura.getString();
        Serial.print("ledStatusResponse String : ");Serial.println(ledStatusResponse);
        //dBot.deviceLog("ledStatusResponse String :  " + String(ledStatusResponse));
        DeserializationError error = deserializeJson(doc,ledStatusResponse);
        if(!error)
        {
          apiJsonResponse  =doc["status"].as<int>();
          if(apiJsonResponse==201 || apiJsonResponse==0)
          {
            httpMadura.end();
            postflag=1;
          }
          else
          {
            httpMadura.end();
            postflag=0;
          }
        }
      }
    }
    else
    {
      Serial.println("WifiState disconnected button state can't able to post to Server ");
      postflag=0;
    }

    if(postflag==1)
    {
      Serial.printf("led post data end\n");
      // httppost=0;
      xSemaphoreGive(xHttpMutex);
      return 1;
    }
    else if(postflag==0)
    {
      Serial.printf("led post data end\n");
      // httppost=0;
      xSemaphoreGive(xHttpMutex);
      return 0;
    }
  }
  else
    Serial.printf("postDataToServer xHttpMutex is occupied by some other task\n");
}



void Devsbot:: AuthToken(const char* authToken) // authtoken is sent form a macro hardcoded
{
  // deviceLog("Device connected to:  " + String(WiFi.SSID()) + "password: " + String(WiFi.psk()));

  if(authToken == NULL || SPIFFS.exists("/Devsbot_Document.json"))
  {
    if(SPIFFS.exists("/Devsbot_Document.json"))
    {
      debugLogln("Device file available...!\n");
      if (SPIFFS.exists("/meter_Address.json"))
      {
        meterAddressData();
        meterAddInSpiff=1;
      }
      else
      {
        debugLogln("meter Address json not exist in spiff");
        deviceLog("meter Address json not exist in spiff");
        meterAddressInit();
        meterAddressData();
      }
      widgetPinInitialize();
      socketIOConnection();
      deviceLog("macid: "  + String(WiFi.macAddress()));
      Loop();

      
    }
    else // if authtoken is null device in developer mode .we need to pass the macid .from application we get a authtoken 
    {
      debugLogln("Device in developer mode...!\n");      
      debugLogln("Device provisioning initiates...!\n");
      if(AuthTokenAPI())
      { // get authtoken if cluster id alone given
        deviceProvision();
        deviceProvisionData();
        meterAddressInit();
        widgetBegin();
      }
      ESP.restart();
    }
  }

  else /** authtoken is given in device , device is provisioning for first time */
  {
    debugLogln("Authtoken exist...!");
    deviceProvision(); //make a provison request if no data present in spiff
    deviceProvisionData();
    widgetBegin();
    ESP.restart();
  }
}

/*void Devsbot::reconnectingToWifi()
{
  debugLogln("reconnecting to Wifi...");
  WiFi.disconnect(true);//delete a old wifi config
  delay(100);
  debugLogln("device disconnected form a network");
  if(deviceSsid=="" && devicePassword=="")
  {
    debugLog("trying for userwifi ");debugLogln(deviceSsid);
    if(userSsid!= NULL)
    {
      debugLog("Connecting to user Wi-Fi...\n");
      WiFi.begin(userSsid, userPassword);
      wifiConnectionChecking();
    }
    if(wifiStatus!=1 && deviceSsid != "") //got from preprovision
    {
      debugLog("Connecting to devsbot webzone Wi-Fi...\n");
      WiFi.begin(deviceSsid.c_str(), devicePassword.c_str());
      wifiConnectionChecking();
    }

    if(wifiStatus!=1  && devsbotDefaultSsid != NULL)
    {
      debugLog("Connecting to devsbot default Wi-Fi...\n");
      WiFi.begin(devsbotDefaultSsid, devsbotDefaultPassword);
      wifiConnectionChecking();
    }

  }
  else
  {
    debugLog("trying for webzone wifi ");debugLogln(deviceSsid);
    if(wifiStatus!=1 && deviceSsid != "") //got from preprovision
    {
      debugLog("Connecting to devsbot webzone Wi-Fi...\n");
      WiFi.begin(deviceSsid.c_str(), devicePassword.c_str());
      wifiConnectionChecking();
    }

    if(wifiStatus!=1 && userSsid != NULL)
    {
      debugLog("Connecting to user Wi-Fi...\n");
      WiFi.begin(userSsid,userPassword);
      wifiConnectionChecking();
    }
    if(wifiStatus!=1  && devsbotDefaultSsid != NULL)
    {
      debugLog("Connecting to devsbot default Wi-Fi...\n");
      WiFi.begin(devsbotDefaultSsid, devsbotDefaultPassword);
      wifiConnectionChecking();
    }
  }
  
}*/


void Devsbot::wifiAfterProvision()
{ 
  debugLogln("wifiAfterProvision begin");
  if(deviceSsid!=devsbotSsid || devicePassword!=devsbotPassword)
  {
    debugLogln("devicessid and devsbotssid is not same");
    deviceLog("devicessid and devsbotssid is not same");
    WiFi.disconnect(); //disconnected from previously connected network/
    //while(wifiStatus!=0){}
    //vTaskDelay(500/portTICK_PERIOD_MS);
    delay(100);
    while(wifiStatus==1)
    {
      debugLogln("disconnecting form a previous connected network");
    }
    debugLogln("device disconnected from previously connected network");
    deviceSsid=devsbotSsid; //got a value form provision webzone. 
    devicePassword=devsbotPassword;
    if(userSsid!=NULL && userPassword!=NULL)
    {
      wifiBegin(userSsid,userPassword);
    }
    else
    {
      wifiBegin(NULL,NULL);
    }
  }
  else
  {
    debugLogln("devicessid and devsbotssid is same continue with connected network");
  }
  debugLogln("wifiAfterProvision End");
}


bool Devsbot:: AuthTokenAPI()
{
 
  String authTokenRequest= "mac_id=" + WiFi.macAddress();
  // String authtokenResponse= sendHttpRequest(AuthTokenApiURL,authTokenRequest,postMethod);
  String authtokenResponse= sendHttpRequest(AuthTokenApiURL,authTokenRequest,"POST");
  debugLog("Authtoken response :");debugLogln(authtokenResponse);

  if(authtokenResponse!="")
  {
    DeserializationError error = deserializeJson(doc, authtokenResponse);   
    if(!error)
    {
      String status= doc["status"];
      if(status=="201")
      {
        String authToken = doc["cluster_api_id"]; //here gataway ID
        //devsbotAuthToken= authToken;
        RWToEEPROM(authToken.c_str());
        debugLogln("Authentication token: "+ devsbotAuthToken+"\n");
        return 1;
      }
      else
      {
        debugLogln("Authentication token not received...!\n");
        //deviceLog("Authentication token not received...!\n");
        ESP.restart();
      }
    }
    else
    {
      debugLogln("API response file error\n");
      deviceLog("deserialization error in authtokenapi ");
      return 0;
    }
  }
  else
  {
    debugLogln("Authtokenapi responsecode: " +  authtokenResponse);
    deviceLog("Authtokenapi responsecode: " + authtokenResponse);
    return 0;
  }
  debugLogln("AuthTokenAPI End");
}


bool Devsbot:: deviceProvision()
{
  uint8_t provisionCnt=0;
  int responseStatus;
  debugLogln("Device provision starts...!\n");debugLog("Authtoken => " + devsbotAuthToken + "\n");
  //deviceLog("Device provision starts...!\n");deviceLog("Authtoken : " + devsbotAuthToken + "\n");


  if(devsbotAuthToken.length() == 10)
  {
    String deviceProvisionAPI = deviceProvisionURL + "?gateway_api_Id=" + String(devsbotAuthToken); //may be here it will take it as null
    debugLogln("Device provision request => "+ deviceProvisionAPI + "\n");   

    // String provisionResponse= sendHttpRequest(deviceProvisionAPI,"",getMethod);
    String provisionResponse= sendHttpRequest(deviceProvisionAPI,"","GET");
    debugLog("apiresponse String : ");debugLogln(provisionResponse);

    if(provisionResponse!="" && provisionResponse.startsWith("{"))
    {
      DeserializationError error = deserializeJson(doc, provisionResponse);
      if(!error)
      {
        responseStatus=doc["status"].as<int>();

        if(responseStatus!=200)
        {
          
          debugLogln("device not provisioned response status is not 200 read a old spiff data");
          debugLogln("device provision API response : " + String(apiResponse) + "\n");
          deviceLog("device not provisioned response status is not 200 read a old spiff data");
          deviceLog("device provision API response :  " +  apiResponse + "\n");
          return 0;
        }
        if (SPIFFS.exists("/Devsbot_Document.json"))
          SPIFFS.remove("/Devsbot_Document.json"); 
        File file = SPIFFS.open("/Devsbot_Document.json", "w");
        if (!file) 
        {
          Serial.println("Failed to open a provision file for reading");
          return 0;
        }

        // while (!file){}
        file.print(provisionResponse);
        file.close();
        // while(!SPIFFS.exists("/Devsbot_Document.json")){}
        debugLogln("Device Provisioned...!\n");
        deviceLog("Device Provisioned...!\n");   
        return 1;
      }
      else
      {
        debugLogln("apiResponse data file error\n");
        deviceLog("DeserializationError in deviceProvision" + String(error.f_str()));
        return 0;
      }
    }
    else
    {
      debugLogln("deviceProvision responsecode: " + provisionResponse);
      deviceLog("deviceProvision responsecode: " + provisionResponse);
      return 0;
    }
    
  }
  else
  {
    debugLog("Error in parsing a devsbotAuthToken  length : ");debugLogln(devsbotAuthToken.length());
    deviceLog("Error in parsing a devsbotAuthToken  length : " +  devsbotAuthToken + "\n");
    return 0;
  }
}

void Devsbot:: deviceProvisionData()
{
  debugLogln("deviceProvisionData begin");

  if (SPIFFS.exists("/Devsbot_Document.json"))
  {
    File file = SPIFFS.open("/Devsbot_Document.json", "r");

    while (file.available())
    {
      provisionData= file.readStringUntil('\n');
    }    
    file.close();

    debugLogln("Read device provision data=> "+ provisionData+"\n");
    DeserializationError error = deserializeJson(doc, provisionData);

    if (!error)
    {
      
      jwtToken=doc["jwttoken"].as<String>();
      //jwtToken=doc["authtoken"].as<String>();

      devsbotconnectivity= doc["Id"].as<uint8_t>();

      // String postSsid="";
      // postSsid=doc["SSID"].as<String>();
      devsbotSsid=doc["SSID"].as<String>();
      debugLogln("Devsbot SSID=> "+ String(devsbotSsid)+ "\n");
      
      // String postPassword="";
      // postPassword=doc["password"].as<String>();

      devsbotPassword=doc["password"].as<String>();
      debugLogln("Devsbot password=> "+ String(devsbotPassword)+ "\n");

      // devsbotGprsApn = doc["devsApn"].as<String>();

      String heartBeat=doc["heartbeat"];
      heartBeatInterval=heartBeat.toInt();
      debugLogln("heartBeatInterval=> "+ String(heartBeatInterval)+ "\n");

      instantaneousReading= doc["live_data"];
      debugLogln("instantaneousReading=> "+ String(instantaneousReading)+ "\n");

      String dataInterval=doc["data_interval"];
      completeJsonReading=dataInterval.toInt();
      debugLogln("completeJsonReading=> "+ String(completeJsonReading)+ "\n");

      storeDataToSd=doc["store_type"].as<bool>();

      if(storeDataToSd)
        deviceLog("storeDataToSd is set to 1");




      //mtrMake=doc["device_Model"].as<uint8_t>();

      // JsonArray jsondevicemodel=doc["device_Model"];
      // uint8_t i;
      // for(i=0;i<jsondevicemodel.size();i++)

      // numSlave=doc["slave_id_count"];
      // Serial.print("no of slaves : ");Serial.println(numSlave);

      // JsonArray slaveId;
      // slaveId.clear(); //clear the past value in a array
      // slaveId = doc["slave_id"];
      // Serial.print("no of slave : ");Serial.println(slaveId.size());

      // memset(slaveIdArray, 0, sizeof(slaveIdArray));//clear the past array value 

      // for (uint8_t i = 0; i < slaveId.size(); i++) 
      // {
      //   slaveIdArray[i] = slaveId[i]; // Assuming values are within the byte range (0-255)
      //   Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
      // }

    // if(connectivity==0)
    //   wifiAfterProvision();

      //readNetworkData(); //by calling a read network data device ssid ,pass,connectivity got updated
      // /** store a ssid ,pass ,connectivity to a common file */
      // if((devsbotSsid != "") && ((deviceconnectivity != devsbotconnectivity) || (preSsid != devsbotSsid) || (prePassword != devsbotPassword)))
      //   saveNetworkData(devsbotSsid,devsbotPassword,apnName,String(devsbotconnectivity));
      

    }
    else
    {
      debugLogln("Provision data file error\n");
    }

  }
  debugLogln("deviceProvisionData End");
}

void Devsbot :: saveNetworkData(String ssid, String password,String type)
{
  String saveNetworkData="";
  StaticJsonDocument<200> netDoc;
  if (SPIFFS.exists("/network_data.json"))
      SPIFFS.remove("/network_data.json"); 


  Serial.print("ssid : ");Serial.println(ssid);
  Serial.print("pass : ");Serial.println(password);
  Serial.print("type : ");Serial.println(type);
  Serial.print("apssid : ");Serial.println(apSSID);


  File file = SPIFFS.open("/network_data.json", "w");
  if (!file)
  {
    Serial.println("Failed to open provision_data.txt for writing.");
    return;
  }

  Serial.println("Writing provisioning data to SPIFFS...");
 
  if(type == "" || ssid =="" || password == "" )
  {
    netDoc["ssid"]=cnfSsid;
    netDoc["password"]=cnfPass;
    netDoc["connectivity"]=connectivityType;

  }
  else
  {
    netDoc["ssid"]=ssid;
    netDoc["password"]=password;
    netDoc["connectivity"]=type;
  }
  netDoc["apssid"]=apSSID;

   // Serialize JSON to the file
  // if (serializeJson(doc, file) == 0) 
  if (serializeJson(netDoc, saveNetworkData) == 0) 
    Serial.println("Failed to write to file");
  else 
    Serial.println("JSON saved successfully");
  
  Serial.print("saveNetworkData : ");Serial.println(saveNetworkData);
  file.print(saveNetworkData);
  file.close();

  //delay(500); // Delay before restarting ESP32
  if(SPIFFS.exists("/Devsbot_Document.json") && ApNetworkFlag==0 )
  {
    readNetworkData();
    connectToNetwork();
  }
  else
  {
    debugLogln("Network data saved, restarting ESP32...");
    ESP.restart(); // Restart the ESP32 to apply new configurations for first time
  }
}



bool Devsbot:: devicePreProvisionData()
{
  bool provisionNotExist=1;

  if (SPIFFS.exists("/Devsbot_Document.json"))
  {
    File file = SPIFFS.open("/Devsbot_Document.json", "r");

    while (file.available())
    {
      provisionData= file.readStringUntil('\n');
    }    
    file.close();

    debugLogln("Read device pre provision data=> "+ provisionData+"\n");

    DeserializationError error = deserializeJson(doc, provisionData);
    
    if (!error)
    {
      if(devsbotAuthToken=="") //authtoken alredy readed form EEPROM
      {
        debugLogln("read authtoken from EEPROM");
        ReadOnlyEEPROM();
        // debugLogln("Authtoken not read from EEPROM \n");
        // String authToken = doc["device_auth_token"];
        // devsbotAuthToken = authToken;
        // debugLogln("Device AuthToken=> "+ devsbotAuthToken+"\n");
      }

      jwtToken = doc["jwttoken"].as<String>();

      deviceconnectivity= doc["Id"].as<uint8_t>();

      preSsid=doc["SSID"].as<String>();
      debugLogln("deviceSsid=> "+ String(preSsid)+ "\n");

      prePassword=doc["password"].as<String>();
      debugLogln("devicePassword=> "+ String(prePassword)+ "\n");

     
      heartBeatInterval=doc["heartbeat"].as<int>();
      debugLogln("heartBeatInterval=> "+ String(heartBeatInterval) + "\n");


      instantaneousReading=doc["live_data"].as<bool>();

      completeJsonReading=doc["data_interval"].as<int>();//variable to read a modbusdata interval

      storeDataToSd=doc["store_type"].as<bool>();

      provisionNotExist=0;

      // numSlave=doc["slave_id_count"].as<uint8_t>();
      // Serial.print("no of slaves : ");Serial.println(numSlave);

      // JsonArray slaveId = doc["slave_id"];
      // Serial.print("no of slave : ");Serial.println(slaveId.size());
  
      // for (uint8_t i = 0; i < slaveId.size(); i++) 
      // {
      //   slaveIdArray[i] = slaveId[i]; // Assuming values are within the byte range (0-255)
      //   Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
      // }

    }
    else
    {
      debugLogln("Devsbot provisiondata file error\n");
    }

  }
  else
  {
    debugLogln("preprovision No file in spiff \n");
  }

  Serial.print("provisionNotExist ");Serial.println(provisionNotExist);

  return provisionNotExist;
}


/*void Devsbot ::wifiConnectionChecking(String ssid,String passwrd)
{
  WiFi.begin(ssid.c_str(),passwrd.c_str());
  Serial.printf("wifi connection cheking begin..\n");
  uint64_t wifiStartMillis = millis();
  uint64_t wifiEndMillis = wifiStartMillis + wifiWating;
  if(wifiStatus != 1)
  {
    while(wifiStartMillis <= wifiEndMillis)
    {
      wifiStartMillis = millis();
      if (wifiStatus == 1)
      {
        debugLog("Device connected to: ");debugLogln(WiFi.SSID());
        delay(100);
        //vTaskDelay(200/portTICK_PERIOD_MS);
        debugLog("device local IP : ");debugLogln(WiFi.localIP());
       // deviceLog("Device connected to:  " + String(WiFi.SSID()));
        break;
      }
    }
  }
  Serial.printf("wifi connection End..\n");
}*/


bool Devsbot::getNetworkDetails()
{
    /** initially start the device in AP and STA mode */
  debugLogln("starting a device AP_STA mode");
  if (SPIFFS.exists("/network_data.json"))
    readNetworkData(); //get a AP ssid form here

  WiFi.mode(WIFI_AP_STA);
  // apSSID = apSSID + "-" + String(WiFi.macAddress());
  Serial.println("AP ssid: " + apSSID + WiFi.macAddress());
  WiFi.softAP((apSSID + WiFi.macAddress()).c_str(), apPassword);
    // Serve the configuration page in esp32

  /** Serve the configuration page runs in ESP32 */
        //  { String html = R"rawliteral(<!DOCTYPE html><html lang="en"><head><meta charset="UTF-8"><meta name="viewport" content="width=device-width, initial-scale=1.0"><title>NTS IoT Gateway</title><style>body { font-family: Arial, sans-serif; padding: 20px; background-color: #f4f4f4; } h2, h3 { color: #0056b3; } form { margin-bottom: 20px; } label { display: block; margin: 10px 0 5px; font-weight: bold; } input, select { margin: 5px 0; padding: 10px; width: 100%; border: 1px solid #ccc; border-radius: 5px; } .btn { margin-top: 10px; padding: 10px 20px; color: white; background-color: #0073e6; border: none; border-radius: 5px; cursor: pointer; } .btn:hover { background-color: #0056b3; } .container { max-width: 600px; margin: auto; background: white; padding: 20px; border-radius: 10px; box-shadow: 0 0 10px rgba(0, 0, 0, 0.1); } #serialMonitor { background-color: #1e1e1e; color: #00ff00; padding: 10px; border-radius: 5px; height: 200px; overflow-y: auto; font-family: monospace; margin-top: 20px; } .monitor-controls { margin-top: 10px; display: flex; gap: 10px; } .timestamp { color: #888; margin-right: 8px; }</style></head><body><div class="container"><h2>NTS IoT Gateway</h2><p>Hardware version-V1.0/Firmware version-V1.0</p><form action="/provision" method="post"><h3>Provision</h3><label for="connectivity">Connectivity Type:</label><select id="connectivity" name="connectivity" required><option value="wifi">Wi-Fi</option><option value="gprs">GPRS</option><option value="ethernet">Ethernet</option></select><h3>Wi-Fi Configuration</h3><label for="ssid">SSID:</label><input type="text" id="ssid" name="ssid" placeholder="Enter SSID"><label for="password">Password:</label><input type="text" id="password" name="password" placeholder="Enter Password"><h3>GPRS Configuration</h3><label for="apn">APN:</label><select id="apn" name="apn"><option value="">None</option><option value="airtelgprs.com">Airtel</option><option value="JioNet">Jio</option><option value="www">VI</option><option value="custom">Custom</option></select><input type="text" id="customApn" name="customApn" placeholder="Enter Custom APN" style="display: none;"><script>const apnDropdown = document.getElementById('apn');const customApnInput = document.getElementById('customApn');apnDropdown.addEventListener('change', function () {if (apnDropdown.value === 'custom') {customApnInput.style.display = 'block';customApnInput.required = true;} else {customApnInput.style.display = 'none';customApnInput.value = '';customApnInput.required = false;}});</script><h3>Ethernet Configuration</h3><label for="ip">IP Address:</label><input type="text" id="ip" name="ip" placeholder="Enter IP Address"><label for="gateway">Gateway:</label><input type="text" id="gateway" name="gateway" placeholder="Enter Gateway"><label for="subnet">Subnet:</label><input type="text" id="subnet" name="subnet" placeholder="Enter Subnet"><button type="submit" class="btn">Provision</button></form><form action="/remove" method="post"><button type="submit" class="btn">Remove Provision Data</button></form><h3>Debug Console</h3><div id="serialMonitor"></div><div class="monitor-controls"><button onclick="clearMonitor()" class="btn">Clear</button><button onclick="toggleAutoscroll()" id="autoscrollBtn" class="btn">Disable Autoscroll</button></div></div><script>const serialMonitor = document.getElementById('serialMonitor');let autoscroll = true;const wsProtocol = window.location.protocol === 'https:' ? 'wss:' : 'ws:';const ws = new WebSocket(wsProtocol + '//' + window.location.host + '/ws');function getTimestamp() {const now = new Date();return now.toLocaleTimeString();}function appendMessage(message, color = '#00ff00') {const newLine = document.createElement('div');const timestamp = document.createElement('span');timestamp.className = 'timestamp';timestamp.textContent = `[${getTimestamp()}]`;const messageSpan = document.createElement('span');messageSpan.textContent = message;messageSpan.style.color = color;newLine.appendChild(timestamp);newLine.appendChild(messageSpan);serialMonitor.appendChild(newLine);if (autoscroll) {serialMonitor.scrollTop = serialMonitor.scrollHeight;}while (serialMonitor.childNodes.length > 100) {serialMonitor.removeChild(serialMonitor.firstChild);}}function clearMonitor() {serialMonitor.innerHTML = '';appendMessage('Monitor cleared', '#ffff00');}function toggleAutoscroll() {autoscroll = !autoscroll;const btn = document.getElementById('autoscrollBtn');btn.textContent = autoscroll ? 'Disable Autoscroll' : 'Enable Autoscroll';appendMessage(`Autoscroll ${autoscroll ? 'enabled' : 'disabled'}`, '#ffff00');}ws.onmessage = function(event) {appendMessage(event.data);};ws.onclose = function() {appendMessage('WebSocket Connection Closed', '#ff0000');};ws.onerror = function() {appendMessage('WebSocket Error Occurred', '#ff0000');};document.querySelector('form[action="/provision"]').addEventListener('submit', function(e) {appendMessage('Submitting provision data...', '#00ffff');});document.querySelector('form[action="/remove"]').addEventListener('submit', function(e) {appendMessage('Removing provision data...', '#ff9900');});</script></body></html>)rawliteral";
  myserver.on("/", HTTP_GET, [](AsyncWebServerRequest *request)
             { String html = R"rawliteral(<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>ESP32 Configuration</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            padding: 20px;
            background-color: #f4f4f4;
        }
        .container {
            max-width: 600px;
            margin: auto;
            background: white;
            padding: 20px;
            border-radius: 10px;
            box-shadow: 0 0 10px rgba(0, 0, 0, 0.1);
        }
        h2, h3 { color: #0056b3; }
        .btn {
            margin-top: 10px;
            padding: 10px 20px;
            color: white;
            background-color: #0073e6;
            border: none;
            border-radius: 5px;
            cursor: pointer;
        }
        .btn:hover { background-color: #0056b3; }
        input, select {
            margin: 5px 0;
            padding: 10px;
            width: 100%;
            border: 1px solid #ccc;
            border-radius: 5px;
        }
        label {
            display: block;
            margin: 10px 0 5px;
            font-weight: bold;
        }
        
          .heading-text h1{
          display: flex;
          align-items: center;
          justify-content: center;
          color: #3b52a6;
          font-weight: 700;
          text-transform: uppercase;
        }

    </style>
</head>
<body>
    <div class="heading-text">
        <h1>Niraltek Solutions Private Limited</h1>
    </div>
  
    <div class="container">
        <h2>NTS IoT Gateway</h2>
        <p>HW: V1.0 | FW: V1.0</p>
        <div id="wifiStatusSection">
            <h3>Wi-Fi Status</h3>
            <p id="wifiStatus">Checking...</p>
        </div>

        <form action="/provision" method="post">
            <h3>AP Configuration</h3>
            <label for="ap_ssid">AP SSID:</label>
            <input type="text" id="ap_ssid" name="ap_ssid">


            <h3>Network Configuration</h3>
            <label for="connectivity">Connectivity Type:</label>
            <select id="connectivity" name="connectivity" required>
                <option value="0">Wi-Fi</option>
                <option value="1">GPRS</option>
                <option value="2">Ethernet</option>
            </select>

            <div id="wifi-config">
                <h3>Wi-Fi Settings</h3>
                <label for="ssid">SSID:</label>
                <input type="text" id="ssid" name="ssid">
                <label for="password">Password:</label>
                <input type="text" id="password" name="password">
            </div>

            <div id="gprs-config">
                <h3>GPRS Settings</h3>
      <label for="apn">APN:</label>
      <select id="apn" name="apn">
        <option value="">None</option>
        <option value="airtelgprs.com">Airtel</option>
        <option value="JioNet">Jio</option>
        <option value="www">VI</option>
        <option value="custom">Custom</option>
      </select><input type="text" id="customApn" name="customApn" placeholder="Enter Custom APN" style="display: none;">
            </div>

            <div id="ethernet-config">
                <h3>Ethernet Settings</h3>
                <label for="ip">IP Address:</label>
                <input type="text" id="ip" name="ip">
                <label for="gateway">Gateway:</label>
                <input type="text" id="gateway" name="gateway">
                <label for="subnet">Subnet:</label>
                <input type="text" id="subnet" name="subnet">
            </div>

            <button type="submit" class="btn">Save Configuration</button>
        </form>

        <form action="/remove" method="post">
            <button type="submit" class="btn">ESP Restart</button>
        </form>
    </div>

    <script>
        function updateWifiStatus() {
            fetch('/wifi/status')
                .then(response => response.json())
                .then(data => {
                    const statusElement = document.getElementById('wifiStatus');
                    if (data.status === "Online") {
                        statusElement.innerHTML = `
                            <strong>Status:</strong> ${data.status}<br>
                            <strong>Network:</strong> ${data.network}<br>
                            <strong>Signal:</strong> ${data.rssi} dBm<br>
                            <strong>IP:</strong> ${data.ip}
                        `;
                    } else {
                        statusElement.innerHTML = `<strong>Status:</strong> ${data.status}`;
                    }
                })
                .catch(error => {
                    console.error('Error:', error);
                    document.getElementById('wifiStatus').textContent = 'Error fetching status';
                });
        }

        // Update status every 5 seconds
        setInterval(updateWifiStatus, 5000);
        updateWifiStatus();
        
        const apnDropdown = document.getElementById('apn');
        const customApnInput = document.getElementById('customApn');
        apnDropdown.addEventListener('change',
          function () {
            if (apnDropdown.value === 'custom') {
              customApnInput.style.display = 'block';
              customApnInput.required = true;
            } else {
              customApnInput.style.display = 'none';
              customApnInput.value = ''; customApnInput.required = false;
            }
          })
        
        
    </script>
</body>
</html>)rawliteral";
             request->send(200, "text/html", html); });
  // Handle form submission
  myserver.on("/wifi/status", HTTP_GET, [](AsyncWebServerRequest *request) {
        StaticJsonDocument<128> doc;
        if (WiFi.status() == WL_CONNECTED) 
        {
          doc["status"] = "Online";
          doc["network"] = WiFi.SSID();
          doc["rssi"] = WiFi.RSSI();
          doc["ip"] = WiFi.localIP().toString();
        } 
        else 
        {
          doc["status"] = "Offline";
          doc["network"] = "";
          doc["rssi"] = "";
          doc["ip"] = "";
        }
        String response;
        serializeJson(doc, response);
        request->send(200, "application/json", response);
    });
  myserver.on("/provision", HTTP_POST, handleProvision);
  myserver.on("/remove", HTTP_POST, [](AsyncWebServerRequest *request) {
    ESP.restart();
    request->send(200, "text/plain", "Provision data removed.");
  });

  myserver.begin();

  /** initialize a esp32 to act in AP mode  */
  if (SPIFFS.exists("/network_data.json"))
  {
    /** this function won't return until it got connected to a network **/
    // readNetworkData(); 
    return connectToNetwork();
  }
  else
    return 0;
}

void Devsbot :: disconnectFromNetwork() 
{
  Serial.println("Disconnecting from Network...");
  if(wifiStatus==1)
  {
    WiFi.disconnect();
    delay(200);
  }

}

bool Devsbot :: readNetworkData()
{

  bool networkReadSuccess=0;
  StaticJsonDocument<200> netDoc;
  // String cnfSsid="";
  // String cnfPass="";
  // String cnfApn="";
  String networkString="";
  Serial.println("reading network Data...");
  File file = SPIFFS.open("/network_data.json", "r");
  if (!file)
  {
    Serial.println("fail to open a networkData file ");
    file.close();
    return networkReadSuccess;
  }

  while (file.available())
  {
    networkString= file.readStringUntil('\n');
  } 

  Serial.print("networkString : ");Serial.print(networkString );


  // DeserializationError error = deserializeJson(doc,file);
  DeserializationError error = deserializeJson(netDoc,networkString);
  file.close();

  
  if(!error)
  {
   cnfSsid =netDoc["ssid"].as<String>();
   cnfPass =netDoc["password"].as<String>();
  //  cnfApn = netDoc["apn"].as<String>();
   connectivityType=netDoc["connectivity"].as<String>();
   apSSID=netDoc["apssid"].as<String>();
  

    Serial.println("connectivityType : " +  connectivityType);
    Serial.println("ssid : " + cnfSsid);
    Serial.println("pass : " + cnfPass);
    Serial.println("apssid: " + apSSID );
    // Serial.println("apn : " + cnfApn);
    networkReadSuccess=1;
  }
  else
    Serial.printf("deserialization error in storing a network credentials\n");

  return networkReadSuccess;
  

    /** connect to Network Block */
  //   disconnectFromNetwork();

  //   if (connectivityType == "0")
  //   { 
    
  //     Serial.println("Connecting via WiFi...");
  //     Serial.println("SSID: " + cnfSsid);
  //     while(wifiStatus!=1)
  //     {
  //       wifiConnectionChecking(cnfSsid,cnfPass);
  //       if(storeDataToSd)
  //         break;
  //     }
      
  //   }
  //   else 
  //   {
  //     /** Again start a AP mode */
  //     Serial.println("conectivity is empty ");
  //     WiFi.mode(WIFI_AP_STA);
  //     WiFi.softAP(apSSID.c_str(), apPassword);
  //   }
  // }
  // else
  // {
  //   file.close();
  //   Serial.printf("deserialization error in storing a network credentials\n");
  // }
}

bool Devsbot :: connectToNetwork()
{
  bool connectionSucess=0;
  disconnectFromNetwork();
  if (connectivityType == "0")
  { 
    Serial.println("Connecting via WiFi...");
    Serial.println("SSID: " + cnfSsid);
    if(cnfSsid!="" && cnfPass!="" )
    {
      while(wifiStatus!=1)
      {
        wifiConnectionChecking(cnfSsid,cnfPass);
        connectionSucess=(wifiStatus==1)?1:0;
        if(storeDataToSd)
          break;
      }
    }

  }
  else 
  {
    /** Again start a AP mode */
    Serial.println("conectivity is empty ");
    WiFi.mode(WIFI_AP_STA);
    WiFi.softAP(apSSID.c_str(), apPassword);
  }
  return connectionSucess;
}



void Devsbot :: handleProvision(AsyncWebServerRequest *request)
{
  // if (request->hasParam("connectivity", true))
  // {
    String connectivity = request->getParam("connectivity", true)->value();
    String ssid = request->hasParam("ssid", true) ? request->getParam("ssid", true)->value() : "";
    String password = request->hasParam("password", true) ? request->getParam("password", true)->value() : "";
    String ap_ssid = request->hasParam("ap_ssid", true) ? request->getParam("ap_ssid", true)->value() : "";
    // String ap_password = request->hasParam("ap_password", true) ? request->getParam("ap_password", true)->value() : "";

    // String apn = request->hasParam("apn", true) ? request->getParam("apn", true)->value() : "";
   // String ip = request->hasParam("ip", true) ? request->getParam("ip", true)->value() : "";
    // String gateway = request->hasParam("gateway", true) ? request->getParam("gateway", true)->value() : "";
    // String subnet = request->hasParam("subnet", true) ? request->getParam("subnet", true)->value() : "";

    Serial.println("Received provisioning data:");
    Serial.println("Connectivity Type: " + connectivity);
    Serial.println("SSID: " + ssid);
    Serial.println("Password: " + password);
    Serial.println("apssid: " + ap_ssid);
    // Serial.println("APN: " + apn);
    // Serial.println("IP Address: " + ip);
    // Serial.println("Gateway: " + gateway);
    // Serial.println("Subnet: " + subnet);

    dBot.ApNetworkFlag=1;
    if(ap_ssid!="")
    {
      dBot.apSSID="";
      dBot.apSSID=ap_ssid;
    }
    dBot.saveNetworkData(ssid,password,connectivity);

    // Respond with a success message
    // request->send(200, "text/plain", "Provisioning successful.");
    request->send(200, "text/html", "<h3>Saving configuration and restarting...</h3>");
    ESP.restart();
  // }
  // else
  // {
  //   request->send(400, "text/plain", "Missing connectivity type.");
  // }
}




void Devsbot::deviceFirmwareUpdate()
{
  if (devsbotFirmwareVersion > deviceFirmwareVersion)
  {
    debugLogln("The device is going to update the firmware\n");
    deviceLog("The device is going to update the firmware");
    firmwareUpdate();
  }

  // else if (devsbotFirmwareVersion == deviceFirmwareVersion)
  // {
  //   debugLogln("The firmware version is the same and the device is going to initialize a devspot connection\n");
  //   deviceLog("The firmware version is the same and the device is going to initialize a devspot connection");
  // }

  else if (devsbotFirmwareVersion < deviceFirmwareVersion)
  {
    debugLogln("The device is going to rollback the firmware\n");
    deviceLog("The device is going to rollback the firmware");
    firmwareUpdate();
  }
}

void Devsbot:: widgetBegin()
{
  debugLogln("Widget begin=> Devsbot widget version are checking...!\n");
  widgetAPI();
  widgetPinInitialize();
}

bool Devsbot:: widgetAPI()
{
  debugLogln("widgetAPI begin");
  String devsbotWidgetAPI = devsbotWidgetURL + "?cluster_id=" + devsbotAuthToken;
  debugLogln(devsbotWidgetAPI+"\n");

  debugLogln("Widget Api GET requested to Server\n");
  //String widgetResponse= sendHttpRequest(devsbotWidgetAPI,"",getMethod);
  String widgetResponse= sendHttpRequest(devsbotWidgetAPI,"","GET");
  if(widgetResponse!="" && widgetResponse.startsWith("["))
  {
    debugLogln("Widget API response=> "+ widgetResponse+"\n");
    if(SPIFFS.exists("/Devsbot_Widget.json"))
      SPIFFS.remove("/Devsbot_Widget.json"); 
    File file = SPIFFS.open("/Devsbot_Widget.json", "w");
    while (!file){}
    file.print(widgetResponse);
    file.close();

    while(!SPIFFS.exists("/Devsbot_Widget.json")){}
    debugLogln("Device widget data updated...!\n");
    deviceLog("Device widget data updated\n");
    debugLogln("widgetAPI End");
    return 1;
  }
  else
  {
    debugLogln("widget responsecode: " + widgetResponse);
    deviceLog("widget responsecode: " + widgetResponse);
    return 0;

  }
}

void Devsbot:: widgetPinInitialize()
{
  debugLogln("widgetPinInitialize begin");
  digitalInputPin= "";
  digitalInputPullupPin= "";
  analogInputPin= "";

  if(SPIFFS.exists("/Devsbot_Widget.json"))
  {
    File file = SPIFFS.open("/Devsbot_Widget.json", "r");

    while (file.available())
    {
      widgetData= file.readStringUntil('\n');
    }    
    file.close();
    debugLogln("Read devsbot widget data=> "+ widgetData+"\n");

    DeserializationError error = deserializeJson(doc, widgetData);

    if (!error)
    {
      for (JsonVariant elem : doc.as<JsonArray>()) 
      {    
        String devsbotDatastreamName = elem["datastream_name"];
        String devsbotWidgetPinMode = elem["pinmode"];

        if (devsbotDatastreamName == "Digital" && devsbotWidgetPinMode == "INPUT")
        {

          JsonArray dI=elem["pin"];
          // for(int i=0;i<dI.size();i++)
          // {
          //   // buttonPins[i] = dI[i];
          //   // Serial.print("button : ");  Serial.println(buttonPins[i]);

          // }
          maduraSteelOn=1;
          deviceLog("maduraSteel flag is set to on");

          /*String dI = elem["pin"];
          digitalInputPin= dI;

          char setPin[digitalInputPin.length() + 1];
          digitalInputPin.toCharArray(setPin, digitalInputPin.length() + 1);
          const char* setDigitalInput = strtok(setPin, ",");
          while (setDigitalInput != NULL)
          {
            String digitalPin= String(setDigitalInput);
            pinMode(digitalPin.toInt(), INPUT);
            debugLogln("Digital Input=> "+ digitalPin+"\n");
            setDigitalInput = strtok(NULL, ",");
          }*/
        }

        if (devsbotDatastreamName == "Digital" && devsbotWidgetPinMode  == "INPUT_PULLUP")
        {

          // JsonArray dIP=elem["pin"];
          // for(int i=0;i<dIP.size();i++)
          // {
          //   // pinMode(dIP[i].as<int>(),INPUT_PULLUP);
          //   // pinMode(dIP[i].as<uint8_t>(),INPUT_PULLUP);
          // }



          /*String dIP = elem["pin"];
          digitalInputPullupPin= dIP;

          char setPin[digitalInputPullupPin.length() + 1];
          digitalInputPullupPin.toCharArray(setPin, digitalInputPullupPin.length() + 1);
          const char* setDigitalInputPullup = strtok(setPin, ",");
          while (setDigitalInputPullup != NULL)
          {
            String digitalPullupPin= String(setDigitalInputPullup);
            pinMode(digitalPullupPin.toInt(), INPUT_PULLUP);
            debugLogln("Digital Input Pullup=> "+ digitalPullupPin+"\n");
            setDigitalInputPullup = strtok(NULL, ",");
          }*/
        }

        if (devsbotDatastreamName == "Analog" && devsbotWidgetPinMode  == "INPUT")
        {

          // JsonArray aI=elem["pin"];
          // for(int i=0;i<aI.size();i++)
            // pinMode(aI[i].as<uint8_t>(),INPUT);
        


          /*String aI = elem["pin"];
          analogInputPin= aI;

          char setPin[analogInputPin.length() + 1];
          analogInputPin.toCharArray(setPin, analogInputPin.length() + 1);
          const char* setAnalogInput = strtok(setPin, ",");
          while (setAnalogInput != NULL)
          {
            String analogPin= String(setAnalogInput);
            pinMode(analogPin.toInt(), INPUT);
            debugLogln("Analog Input=> "+ analogPin+"\n");
            setAnalogInput = strtok(NULL, ",");
          }*/
        }

      }
    }
    else
    {
      debugLogln("Widget data file error\n");
      deviceLog("deserilization error in widgetpininitialization");
    }
    debugLogln("widgetPinInitialize End");
  }
}



void Devsbot::firmwareUpdate()
{
  String devsbotOTA= devsbotOTAUpdateURL+ "?cluster_api_Id=" + devsbotAuthToken + "&version="+ String(devsbotFirmwareVersion, 1);
  debugLogln("\nOTA Request=> "+ devsbotOTA+ "\n");
  String firmwareResponse  =sendHttpRequest(devsbotOTA,"","OTA");

  Serial.print("firmwareResponse: ");Serial.println(firmwareResponse);

  if(firmwareResponse == "1")
    firmwareVersionSend();
  else
    Serial.printf("firmwareupdate not success\n");

  



  /*httpota.begin(devsbotOTA);
  int httpCode = httpota.GET();
  if (httpCode != HTTP_CODE_OK) 
  {
    Serial.printf("Failed to fetch firmware: %s\n", httpota.errorToString(httpCode).c_str());
    deviceLog("fail to fetch a firmware response code : " + String(httpCode));
    httpota.end();
    return;
  }
 
  
  int contentLength = httpota.getSize();
  bool canBegin = Update.begin(contentLength);

  if (!canBegin) 
  {
    Serial.println("Not enough space to begin OTA");
    httpota.end();
    return;
  }

  WiFiClient* stream = httpota.getStreamPtr();
  size_t written = 0;

  const int chunkSize = 1024;
  uint8_t buff[chunkSize] = {0};

  while (httpota.connected() && written < contentLength) 
  {
    Serial.println("inside a while of httpota");
    size_t available = stream->available();
    Serial.print("available");Serial.println(available);
    if (available) 
    {
      size_t len = stream->readBytes(buff, ((available > sizeof(buff)) ? sizeof(buff) : available));
      Serial.print("len : ");Serial.println(len);
      size_t writtenThisChunk = Update.write(buff, len);
      Serial.print("writtenThisChunk");Serial.println(writtenThisChunk);
      if (writtenThisChunk != len) 
      {
        Serial.println("Failed to write the received chunk to flash");
        httpota.end();
        Update.end();
        break;
      }
      written += writtenThisChunk;
      Serial.printf("Written: %u/%u bytes\n", written, contentLength);
      Serial.println();
    }
    vTaskDelay(10/portTICK_PERIOD_MS); // Small delay to allow other tasks
  }

  if (Update.end(true)) 
  {
    Serial.println("OTA update completed successfully");
    if (Update.isFinished()) 
    {
      firmwareVersionSend();
      Serial.println("Update successfully finished. Rebooting...");
      ESP.restart();
    } 
    else 
    {
      Serial.println("Update not finished? Something went wrong!");
      ESP.restart();
    }
  } 
  else 
  {
    Serial.printf("Error Occurred. Error #: %u\n", Update.getError());
    ESP.restart();
  }

  httpota.end();*/
}




void Devsbot:: firmwareVersionSend()
{
  String firmwareVersion = "device_auth_token=" + String(devsbotAuthToken) + "&version=" + String(devsbotFirmwareVersion, 1);
  byte firmversionCnt=0;
  debugLogln("firmwareVersionSend Api post requested to Server\n");
  // String firmverSendResponse= sendHttpRequest(firmwareVersionURL,firmwareVersion,postMethod);
  String firmverSendResponse= sendHttpRequest(firmwareVersionURL,firmwareVersion,"POST");
  
  debugLog("firmwareVersionSend : ");debugLogln(firmverSendResponse);
  
  if(firmverSendResponse!="")
  {
    DeserializationError error = deserializeJson(doc, firmverSendResponse);
    if (error)
    {
      debugLog(F("deserializeJson() failed: firmverSendResponse"));
      debugLogln(error.f_str());
      return;
    }

    int statusJson=doc["status"].as<int>();
    Serial.print("status key value in json response : ");Serial.println(statusJson);
    if(statusJson==201)
    {
      //Store a devsbotFrimware version to a EEPROM.when a device restarts it will get a deviceFrimwareVersion form EEPROM .
      preferences.begin("version", false);
      preferences.putFloat("firmVersion",devsbotFirmwareVersion);
      preferences.end();
      ESP.restart();
    }
  }
}

void Devsbot::socketIOConnection()
{
  //debugLogln("socketIOConnection begin");
  debugLogln("Devsbot connection initializing\n");
  socketIO.beginSSL(hostname,port,"/socket.io/?EIO=4");
  // socketIO.begin(hostname,port,"/socket.io/?EIO=4");
  //socketIO.begin("68.183.85.221",80,"/niraltek/socket.io/?EIO=4");
  //socketIO.beginSSL("energy.devsbot.com",443,"/socket.io/?EIO=4");
  //socketIO.beginSSL("sem-demo.devsbot.com",443,"/niraltek/socket.io/?EIO=4");
  //socketIO.beginSSL("sem-demo.devsbot.com",443,"/socket.io/?EIO=4");
  socketIO.onEvent(socketIOEvent);
  //debugLogln("socketIOConnection End");
}


void Devsbot::socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length)
{
  debugLogln("socketIOEvent begin");
  debugLogln("Devsbot connection status=> "+ String(type)+"\n");
  static String dbOutputPin;

  switch (type)
  {
    case sIOtype_DISCONNECT:  //49
      sIOConnectionStatus = type;
      debugLogln("Device disconnected with Devsbot API\n");
      dBot.deviceLog("Device disconnected with Devsbot API\n");
      dBot.sioDisconnect=1;
      break;

    case sIOtype_CONNECT:   // 48
      sIOConnectionStatus = type;
      debugLogln("Device connected with Devsbot API\n");
      dBot.deviceLog("Device connected with Devsbot API\n");
      socketIO.send(sIOtype_CONNECT, "/");
      dBot.sioDisconnectFlag=1;
      dBot.sioDisconnect=0;
      
      break;

    case sIOtype_EVENT:  //50
      {
        String dbPayloadContent = String((const char*)payload);
        dbPayloadContent.remove(0, 2);
        dbPayloadContent.remove((dbPayloadContent.length() - 2), 2);
        dbPayloadContent.replace("\\", "");

        DeserializationError error = deserializeJson(doc, dbPayloadContent);

        if (error)
        {
          debugLog(F("deserializeJson() failed: socketio"));
          debugLogln(error.f_str());
          return;
        }

        String dbMethod = doc["Method"];
        String dbPin = doc["Pin"];
        String dbPinmode = doc["Pinmode"];
        String dbPayload = doc["Payload"];

        if(doc.containsKey("Version"))
        {
          debugLogln("contains key of version");
          dBot.devsbotFirmwareVersion=doc["Version"];
        }

        debugLogln("Method=> "+ dbMethod+ "\n");
        debugLogln("Pin=> "+ dbPin+ "\n");
        debugLog("Payload=> ");debugLogln(dbPayload+"\n");
        

        if (dbMethod == "Digital")
        {
          if(dbPin != dbOutputPin)
          {
            pinMode(dbPin.toInt(), OUTPUT);
            dbOutputPin= dbPin;
          }
          digitalWrite(dbPin.toInt(), dbPayload.toInt());
          debugLogln("Digital OUTPUT\n");
        }

        else if (dbMethod == "Analog")
        {
          analogWrite(dbPin.toInt(), dbPayload.toInt());
          debugLogln("Analog OUTPUT\n");
        }

        else if(dbMethod == "OTAUpdate")
        {
          debugLogln("firmware update");
          dBot.deviceFirmwareUpdate();
        }

        else if (dbMethod == "Restart")
        {
          debugLogln("Device restart\n");
          dBot.deviceLog("Device restart\n");
          ESP.restart();
        }

      }
  }
  debugLogln("socketIOEvent End");
}


/*bool Devsbot:: checkServerConnection(uint16_t port) 
{
  WiFiClient clientServer;
  uint64_t checkServerStart=millis();
  while (!clientServer.connect(hostname,port)) 
  {
    if (millis() - checkServerStart > 10000) 
    { // 10 seconds timeout
      clientServer.stop();
      return 0;
    }
    delay(100); // Small delay to prevent overwhelming the server with connection attempts
  }
  clientServer.stop(); // Close the connection if it was successful
  return 1;
}*/


bool Devsbot::checkServerConnection() 
{
  uint64_t checkServerStart = millis();

  // Create the WiFiClient object dynamically to ensure control over memory usage.
  WiFiClient* clientServer = new WiFiClient();
  if (!clientServer) 
  {
    // Handle memory allocation failure
    return 0;
  }

  while (!clientServer->connect(hostname, port)) 
  {
    if (millis() - checkServerStart > 10000) 
    { 
        // 10 seconds timeout
        clientServer->stop();
        delete clientServer; // Free heap memory
        return 0;
    }
    delay(100); // Small delay to prevent overwhelming the server with connection attempts
  }

  clientServer->stop(); // Close the connection if it was successful
  delete clientServer; // Free heap memory
  return 1;
}



void Devsbot:: Loop()
{
  //debugLogln("devsbotLoop begin");
  currentmillis=millis();
  // if(wifiStatus && card.tmrFlag==0)
  //   devsbotStatus();


  if(wifiStatus)
  {
    if(card.tmrFlag==0)
    {
      devsbotStatus();
      socketIO.loop();
      while(sIOConnectionStatus!=48) // do a safty block of timeout if channel not connected perform timeout block
      {
        socketIO.loop();
        delay(100);
        if (millis() - currentmillis >= (20*1000)) 
          break;
    
        if(sIOConnectionStatus==48)
          Serial.printf("socketio is connected");
      }
      devsbotAuthentication(); //join channel
    }
  }
  else
  if(wifiStatus==0 && SPIFFS.exists("/network_data.json") && millis()-previousmillis1>=(1000*60))
  {
    Serial.printf("***trying to connect with WIFI***\n");
    uint64_t premillis1=millis();
    // wifiBegin(WIFI_SSID,WIFI_PASSWORD);
    // reconnectingToWifi();
    while(wifiStatus!=1)
    {
      wifiConnectionChecking(cnfSsid,cnfPass);
      if(storeDataToSd)
        break;
    }
    vTaskDelay(pdMS_TO_TICKS(1000));
    previousmillis1=currentmillis+(millis()-premillis1);
  }



  // socketIO.loop();
  // if ((sIOConnectionStatus == 48)) // ascii value of '0' is 48 means sIOtype_CONNECT
  // {
  //   //Serial.print("socketio is connected : ");Serial.println(socketIO.isConnected());
  //   devsbotAuthentication(); //join channel
  //   // sensorInput();
  // }
  // else
  // {
  //   debugLogln("sIOConnection is not 48");
  //   //Serial.print("socketio is connected : ");Serial.println(socketIO.isConnected());
  // }

  /*if(sioDisconnect==1  && sioDisconnectFlag==1)
  {
    sioDisconnectFlag=0;
    sioDisconnectStart=millis();
    Serial.print("sioDisconnectStart in sec : ");Serial.println(sioDisconnectStart/1000);
  }

  if(sioDisconnect==1)
  {
    uint64_t currentLoopTime=millis();
    //Serial.print("currentLoopTime in sec : ");Serial.println(currentLoopTime/1000);
    Serial.print("time difference : ");Serial.println((currentLoopTime-sioDisconnectStart)/1000);
    if((currentLoopTime-sioDisconnectStart>=30000))
    {
      debugLogln("....sIOConnection callback failed device restart...\n");
      ESP.restart();
    }
  }

  if(wifiStatus==0)
  {
    debugLogln("device disconnected or lost its IP");
    reconnectingToWifi();
  }*/

  //debugLogln("devsbotLoop End\n");
}

/*!
 *    @brief Device verification to establish connection and initiate communication between device and devsbot app
*/
void Devsbot:: devsbotAuthentication()
{
  //debugLogln("devsbotAuthentication begin");
  uint64_t dbNow = millis();

  if (dbNow - dbMessageTimestamp > 2000)
  { 
    dbMessageTimestamp = dbNow;


    debugLogln("Device firmware version=> "+ String(deviceFirmwareVersion,1)+ "\n");
  
    
    JsonArray array = doc.to<JsonArray>();

    array.add("joinchannel");

    JsonObject param1 = array.createNestedObject();
    //param1["devicelink"] = devsbotAuthToken;
    param1["clusterid"] = devsbotAuthToken;
    String dbInitalAuthentication;
    serializeJson(doc, dbInitalAuthentication);

    debugLogln("Device authentication data=> "+ dbInitalAuthentication+ "\n");
    bool tempConnectivity=checkServerConnection();
    debugLog("checkInternetConnectivity : ");debugLogln(tempConnectivity);
    if(tempConnectivity==1)
    {
      if(socketIO.sendEVENT(dbInitalAuthentication))
      {
        debugLogln("dbInitalAuthentication was success");
      }
      else
      {
        debugLogln("dbInitalAuthentication was failed");
      }
    }
    else
    {
      debugLogln("devsbotAuthentication response code is -1\n");
      // if(wifiStatus==0)//internet connection is lost
        // reconnectingToWifi();
    }
 }
  //debugLogln("devsbotAuthentication End\n");

}

/*for testing purpose */
/*bool Devsbot::slaveIdAPI()
{

  Serial.printf("testing a return 0 value from a slave\n");

  return 0 ;

}*/

/*bool Devsbot::slaveIdAPI()
{
  uint8_t slaveprovisionCnt=0;
  String slaveProvisionAPI = slaveidURL + "?gateway_api_Id=" + String(devsbotAuthToken); //may be here it will take it as null
  int slaveApiResponseCode;
   while(1)
    {
      http.begin(slaveProvisionAPI);
      http.addHeader("Authorization", "Bearer " + jwtToken); // Add JWT token
      slaveApiResponseCode=http.GET();
      delay(100);
      if(slaveApiResponseCode!=200)
      {
        slaveprovisionCnt++;
        debugLog("slaveidApi response code : ");debugLogln(slaveApiResponseCode);
        http.end();
        delay(2000);

        if(wifiStatus==0)
          reconnectingToWifi();
        
        if(slaveprovisionCnt==apiHitCnt)
        {
          debugLogln("fail to get a slaveid data ");
          deviceLog("fail to get a slaveid data ");
          http.end();
          return 0;
        }
      }
      else if(slaveApiResponseCode==200)
      {
        break;
      }
      delay(100);
    }

    String slaveIdResponse =http.getString();
    Serial.print("slaveId api response : ");Serial.println(slaveIdResponse);
    http.end();

    DeserializationError error = deserializeJson(doc, slaveIdResponse);
    
    numSlave =doc["slave_count"].as<int>();

    Serial.print("number of slave : "); Serial.println(numSlave);

    JsonArray jsonslaveid = doc["slave_id"];

    for (uint8_t i = 0; i < jsonslaveid.size(); i++) 
    {
      slaveIdArray[i] = jsonslaveid[i]; // Assuming values are within the byte range (0-255)
      Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
    }

    return 1;

}*/

/*!
 *    @brief The device will send the live status to the devsbot app and get the widget version from the devsbot app server
*/
void Devsbot::devsbotStatus()
{
  byte statusCnt=0;
  //debugLogln("devsbotStatus begin");

  uint64_t devsbotStatus_now = millis();

  if ((devsbotStatus_now - devsbotStatus_Time > (heartBeatInterval*1000)) || (aliveState==true))
  {
    aliveState=false;
    int8_t wifiSignal=WiFi.RSSI();
    String devsbotAliveData = "device_auth_token=" + devsbotAuthToken + "&status_Id=1" + "&wifi=" + String(wifiSignal);
    debugLogln(devsbotAliveData);
    devsbotStatus_Time = devsbotStatus_now;
    debugLogln("AliveStatus Api post requested to Server\n");
    // String statusResponse= sendHttpRequest(devsbotDeviceStatusURL,devsbotAliveData,postMethod);
    if(httpMethodTaken==0 && card.tmrFlag==0)
    {
      
      String statusResponse= sendHttpRequest(devsbotDeviceStatusURL,devsbotAliveData,"POST");
     
      debugLogln("Device alive status API data=> "+ statusResponse+ "\n");

      if(statusResponse!="")
      {
        DeserializationError error = deserializeJson(doc, statusResponse);
        if (error)
        {
          debugLog(F("deserializeJson() failed: devsbotstatus"));
          debugLogln(error.f_str());
          return;
        }

        int statusJson=doc["status"].as<int>();
        Serial.print("status key value in json response : ");Serial.println(statusJson);
        if(statusJson==201)
        {
          devsbotFirmwareVersion=doc["device_version"].as<float>();
          debugLogln("devsbotFirmwareVersion=> " + String(devsbotFirmwareVersion)+"\n");

          SendDataToServer= doc["active"];
          debugLogln("SendData to server=> " + String(SendDataToServer)+"\n");

          JsonArray jsonConfigArray = doc["config"];
          for (int i = 0; i < jsonConfigArray.size(); i++) 
          {
            configArray[i] = jsonConfigArray[i]; // Assuming values are within the byte range (0-255)
            //Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
          }

          widgetUpdate();

        }
        else
        {
          debugLogln("device authtoken : "+ String(devsbotAuthToken)  +" device status API response : " + String(statusResponse) + "\n");
          deviceLog("device status API response : " +  statusResponse + "\n");
          debugLogln("status key value in json response is not equal to 201\n");
          deviceLog("status key value in json response is not equal to 201 and response status :  " + String(statusJson));
          deviceLog("device authtoken : "+ devsbotAuthToken + "\n");
          //vTaskDelay(100/portTICK_PERIOD_MS);
          delay(100);
        }
      }
      else
      {
        debugLogln("aliveStatus api responsecode: " + statusResponse);
        deviceLog("aliveStatus api responsecode: " + statusResponse);
      }
    }
    else
    {
      Serial.printf("http fuction is already busy\n");
    }
  }

}

void Devsbot:: widgetUpdate()
{
 // debugLogln("widgetUpdate begin");
  if(devsbotFirmwareVersion!=deviceFirmwareVersion)
  {
    // vTaskSuspend(TaskHandle_PostData_Start_S1);
    deviceLog("devicefirmware: " + String(deviceFirmwareVersion) + "devsbotfirmware: " + String(devsbotFirmwareVersion) + "version is not same" );
    debugLogln("devicefirmware and devsbotfirmware version is not same");
    deviceFirmwareUpdate();
    // vTaskResume(TaskHandle_PostData_Start_S1);

  }

  for(uint8_t i=0 ;i<(sizeof(configArray)/sizeof(configArray[0]));i++)
  {
    if(configArray[i]==1)
    {
      switch(i)
      {
        case 0 : 
          deviceLog("widget flag got changed from 0->1");
          if(widgetAPI())
          {
            widgetPinInitialize();
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
          }
          else
            configArray[i]=1;

          break;

        case 1:
          deviceLog("meterAddressInit flag got changed from 0->1");
          if(meterAddressInit())
          {
            meterAddressData();
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
            // acknowldgeApi(i);//make a ack to change the bit in the server 
            // configArray[i]=0;
          }
          else
            configArray[i]=1;
          break;


        case 2:
          deviceLog("deviceProvision flag got changed from 0->1");
          devicePreProvisionData();
          if(deviceProvision())//make a device provision request on set of a 3rd bit 
          {
            deviceProvisionData();//update a global variable
            (acknowldgeApi(i))?configArray[i]=0:configArray[i]=1;//make a ack to change the bit in the server 
            //acknowldgeApi(i);//make a ack to change the bit in the server 
            // configArray[i]=0;
              /** check for reconnecting to network needed */
             /** store a ssid ,pass ,connectivity to a common file */
              if((devsbotSsid != "") && ((deviceconnectivity != devsbotconnectivity) || (preSsid != devsbotSsid) || (prePassword != devsbotPassword)))
              {
                deviceLog("wifi ssid password got chnaged form a webzone");
                saveNetworkData(devsbotSsid,devsbotPassword,String(devsbotconnectivity));
              }
          }
          else
            configArray[i]=1;
          break;
      }
    }
  }
 // debugLogln("widgetUpdate End\n");
}

bool Devsbot:: acknowldgeApi(uint8_t value)
{
  String ackAPI = "gateway_api_Id=" + devsbotAuthToken + "&config_type=" + String(value);
  
  debugLogln("acknowldgeApi post requested to Server\n");

  //String ackResponse= sendHttpRequest(reverseURL,ackAPI,"POST");
  String ackResponse= sendHttpRequest(reverseURL,ackAPI,"POST");
  debugLog("ackResponse : ");debugLogln(ackResponse);
  if(ackResponse!="" && ackResponse.startsWith("{"))
    return 1;
  else
    return 0;

}

bool Devsbot::meterAddressInit()
{
  Serial.printf("meter Address Init api\n");
  byte addressCnt=0;
  
  //String meterInitAPI = meterAddressURL + "?gateway_api_Id=" + String(devsbotAuthToken); //may be here it will take it as null
  String meterInitAPI = meterAddressURL + "?gateway_api_Id=" + String(devsbotAuthToken) ; //may be here it will take it as null

  debugLogln("meterInit Api  request to server => "+ meterInitAPI + "\n");   

  String meterAddResponse= sendHttpRequest(meterInitAPI,"","GET");
  if(meterAddResponse!="" && meterAddResponse.startsWith("{"))
  {
    File file = SPIFFS.open("/meter_Address.json", "w");
    if (!file) 
    {
      Serial.println("Failed to open meter_Address file for writing");
      return 0;
    }
    file.print(meterAddResponse);
    file.close();
    return 1;
  }
  else
  {
    debugLogln("meteraddr api responsecode: " + meterAddResponse);
    deviceLog("meteraddr api responsecode: " + meterAddResponse);
    return 0;
  }
}

void Devsbot::meterAddressData()
{
    Serial.printf("meter Address data\n");
    String addressData="";
    File file = SPIFFS.open("/meter_Address.json", "r");

    if (!file) 
    {
      Serial.println("Failed to open meter_Address file for reading");
      if(!notConnetedtoNetwork)
        deviceLog("Failed to open meter_Address file for reading");
      return;
    }

    while (file.available())
    {
      addressData= file.readStringUntil('\n');
    }    
    file.close();

    Serial.print("address data : ");Serial.println(addressData);
    DeserializationError error = deserializeJson(doc,addressData);

    if (error)
    {
      debugLog(F("deserializeJson() failed: meterAddressData"));debugLogln(error.f_str());
      if(!notConnetedtoNetwork)
        deviceLog("deserializeJson() failed: meterAddressData" + String(error.f_str()));
      return;
    }

    

    int statusMtrAdd = doc["status"].as<int>();
    
    if(statusMtrAdd == 200)
    {
      JsonArray jsonslaveid = doc["slave_id"];

      for (uint8_t i = 0; i < jsonslaveid.size(); i++) 
      {
        slaveIdArray[i] = jsonslaveid[i]; // Assuming values are within the byte range (0-255)
        Serial.println(slaveIdArray[i]); // Printing the values to the serial monitor
      }

      numSlave=jsonslaveid.size();
      Serial.print("no of slaves : ");Serial.println(numSlave);


      JsonArray conf = doc["conf"];
      int i;
      byte objIndex=0;
      for (JsonObject item : conf) 
      {
        Serial.print("objindex : ");Serial.println(objIndex);
        JsonArray mtrAdd = item["address"];
        JsonArray regLen= item["offset"];
        JsonArray pins=item["pin"];
        JsonArray type=item["datatype"];
        JsonArray rybVal=item["params"];
        JsonArray typeOfReg=item["holding_register"];
        JsonArray endianess=item["endianness"];
        JsonArray arrProgram=item["program"];


        energy.baudRate=item["baudrate"].as<unsigned long>();
        const char *tempch=item["parity"];
        if(tempch!=NULL)
        {
          energy.parityStopbit=strtoul(tempch,NULL,16);
          Serial.print("parity and stop bit : " );Serial.println(energy.parityStopbit);
          if(objIndex==0) //need to call only once
            energy.serialInit();
        }

        // mtrparam[objIndex].regType=item["holding_register"];
        // mtrparam[objIndex].endian=item["endianness"];
        mtrparam[objIndex].size=mtrAdd.size();
        mtrparam[objIndex].sizevPins=pins.size();

        Serial.print("size of vpins : ");Serial.println(pins.size());
        Serial.print("size of rybVal : ");Serial.println(rybVal.size());
        Serial.print("no of address : ");Serial.println(mtrAdd.size());
        Serial.print("no of data type : ");Serial.println(type.size());

        for(i=0;i<type.size();i++)
        {
          mtrparam[objIndex].dataType[i]=type[i];
          Serial.print("data type : ");Serial.println(mtrparam[objIndex].dataType[i]);
        }

        for (i = 0; i < mtrAdd.size(); i++) 
        {
          mtrparam[objIndex].noRegToRead[i]=regLen[i];
          mtrparam[objIndex].regAddr[i] = mtrAdd[i]; // Assuming values are within the byte range (0-255)
          mtrparam[objIndex].regType[i] = typeOfReg[i];
          mtrparam[objIndex].endian[i] = endianess[i];
          mtrparam[objIndex].operation[i]=arrProgram[i];
          //Serial.println(energy.regAddr[i]); // Printing the values to the serial monitor
          Serial.print("regAdd : ");Serial.println( mtrparam[objIndex].regAddr[i]);
          Serial.print("noRegToRead : ");Serial.println( mtrparam[objIndex].noRegToRead[i]);
          Serial.print("RegType : ");Serial.println( mtrparam[objIndex].regType[i]);
          Serial.print("endianess : ");Serial.println( mtrparam[objIndex].endian[i]);
          Serial.print("operation : ");Serial.println( mtrparam[objIndex].operation[i]);

        }

        for (i = 0; i <pins.size(); i++) 
        {
          const char* ptrpin = pins[i];
          mtrparam[objIndex].vPins[i]= strdup(ptrpin);
          mtrparam[objIndex].noParam[i]  =rybVal[i];
          Serial.print("vpins : ");Serial.println(mtrparam[objIndex].vPins[i]);
          Serial.print("noofparams : ");Serial.println(mtrparam[objIndex].noParam[i]);
        }
        objIndex++;
        Serial.print("obj index at last :");Serial.println(objIndex);
        Serial.println();
      }
    }
    else
    {
      if(!notConnetedtoNetwork)
        deviceLog("meterAddrdata status key is not 200");
    }

    if(!notConnetedtoNetwork)
      deviceLog("meterAddrdata config successfully status key: " + String(statusMtrAdd));

    Serial.printf("meter Address data end\n");
}





/*void Devsbot::sensorInput()
{
  //debugLogln("sensorInput begin");

  // if (deviceWidgetVersion == devsbotWidgetVersion)
  // {
    if(digitalInputPin != NULL)
    {
      debugLogln("Digital Sensor Pins=> "+ digitalInputPin+"\n");

      char dataPin[digitalInputPin.length() + 1];
      digitalInputPin.toCharArray(dataPin, digitalInputPin.length() + 1);
      const char* digitalSensorInput = strtok(dataPin, ",");

      while (digitalSensorInput != NULL)
      {
        String digitalPin= String(digitalSensorInput);
        jsonInputSend("digitalinput", digitalPin, String(digitalRead(digitalPin.toInt())));
        //debugLogln("Digital Input data=> "+ String(digitalRead(digitalPin.toInt())));
        digitalSensorInput = strtok(NULL, ",");
      }
    }

    if(digitalInputPullupPin != NULL)
    {
      debugLogln("Digital Pullup Sensor Pins=> "+ digitalInputPullupPin+"\n");

      char dataPin[digitalInputPullupPin.length() + 1];
      digitalInputPullupPin.toCharArray(dataPin, digitalInputPullupPin.length() + 1);
      const char* digitalSensorInputPullup = strtok(dataPin, ",");

      while (digitalSensorInputPullup != NULL)
      {
        String digitalPullupPin= String(digitalSensorInputPullup);
        jsonInputSend("digitalinput", digitalPullupPin, String(digitalRead(digitalPullupPin.toInt())));
        //debugLogln("Digital Input Pullup data=> "+ String(digitalRead(digitalPullupPin.toInt())));
        digitalSensorInputPullup = strtok(NULL, ",");
      }   
    }

    if(analogInputPin != NULL)
    {
      debugLogln("Analog Sensor Pins=> "+ analogInputPin+"\n");

      char dataPin[analogInputPin.length() + 1];
      analogInputPin.toCharArray(dataPin, analogInputPin.length() + 1);
      const char* analogSensorInput = strtok(dataPin, ",");

      while (analogSensorInput != NULL)
      {
        String analogPin= String(analogSensorInput);
        jsonInputSend("analoginput", analogPin, String(analogRead(analogPin.toInt())));
        //debugLogln("Analog Input data=> "+ String(analogRead(analogPin.toInt())));
        analogSensorInput = strtok(NULL, ",");
      }  
    }
  //}
  delay(100);
 // debugLogln("sensorInput End\n");
}*/


/*!
 * @brief Send custom sensor data and other required data to devsbot server for monitoring purpose
 * @param dbVirtualPin, A widget's virtual pin is required to send data to the devsbot server
 * @param dbVirtualData, Device tracking integer data is sent to the devsbot app and displayed in a widget on the dashboard
*/
/*void Devsbot::sendVirtualWrite(byte dbVirtualPin, int dbVirtualData) // only send numerical value in virtualpin and send data in virtualData.
{
  jsonInputSend("virtualinput", ("V" + String(dbVirtualPin)), String(dbVirtualData));
}*/

/*!
 * @brief Send custom sensor data and other required data to devsbot server for monitoring purpose
 * @param dbVirtualPin, A widget's virtual pin is required to send data to the devsbot server
 * @param dbVirtualData, Device tracking string data is sent to the devsbot app and displayed in a widget on the dashboard
*/
/*void Devsbot::sendVirtualWrite(byte dbVirtualPin, String dbVirtualData) // only send numerical value in virtualpin and send data in virtualData.
{
  jsonInputSend("virtualinput", ("V" + String(dbVirtualPin)), dbVirtualData);
}*/

// void Devsbot::sentEnergyMeterData(String EnergyString)
// {
//   jsonInputSend("MeterJsonData",EnergyString);  //meterjsondata is event handler 
// }

bool Devsbot::sentEnergyMeterData(String &EnergyString)
{
  httpMethodTaken=1;
  byte meterdataCount=0;
  uint32_t retVal=0;
  debugLogln("sentEnergyMeterData begin");
  String meterString = "device_auth_token=" + devsbotAuthToken + "&device_value=" + EnergyString;
  debugLogln("energymeterdata Api post requested to Server\n");

 // String meterResponse= sendHttpRequest(energymeterJsonURL,meterString,"POST");
  String meterResponse= sendHttpRequest(energymeterJsonURL,meterString,"POST");

  debugLog("meterResponse : ");debugLogln(meterResponse);

  DeserializationError error = deserializeJson(doc, meterResponse);
  if (error)
  {
      Serial.print("Input JSON deserialization failed: ");
      Serial.println(error.c_str());
  }
  else
  {
    retVal=doc["status"].as<int>();
  }

  if(retVal==201)
    return 1;
  else
    return 0;




  
 /*while(1)
  {
    http.begin(energymeterJsonURL);
    http.addHeader("Authorization", "Bearer " + jwtToken); // Add JWT token
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");
    apiResponseCode=http.POST(meterString);
    delay(100);
    if(apiResponseCode!=200)
    {
      meterdataCount++;
      debugLog("sentEnergyMeterData response code ");debugLogln(apiResponseCode);
      debugLogln("post the meter data again\n");
      http.end();
      delay(2000);

      if(wifiStatus==0)
        reconnectingToWifi();

      if(meterdataCount==apiHitCnt)//0,1,2,3,4,5
      {
        debugLogln("fail to post a meterdata");
        return;
      }
    }
    else if(apiResponseCode==200)
    {
      break;
    }
  }
  //vTaskDelay(100/portTICK_PERIOD_MS);
  delay(100);

  apiResponse = http.getString();
  debugLog("sentEnergyMeterData : ");debugLogln(apiResponse);
  http.end();*/

  debugLogln("sentEnergyMeterData End");
}

/*!
 *    @brief Here device will send information about input method, input pin number and tracking data to the devsbot server
 *    @param dbInputMethod, The input type is useful for identifying which data came from the device to the devsbot server
 *    @param dbInputPin, The input pin description is useful to match the widget pin description on the dashboard in the devsbot app
 *    @param dbDeviceValue, The tracking data will be sent to the devsbot server and will view the data on the dashboard
*/
void Devsbot::jsonInputSend(String dbInputMethod, String dbInputPin, String dbDeviceValue)
{
  String devsbotInput;
  JsonArray array1 = doc.to<JsonArray>();

  array1.add(dbInputMethod);
  JsonObject param2 = array1.createNestedObject();

  param2["devicelink"] = devsbotAuthToken;
  param2["input_pin"] = dbInputPin;
  param2["device_value"] = dbDeviceValue;

  serializeJson(doc, devsbotInput);
  debugLogln(devsbotInput+"\n");

  socketIO.sendEVENT(devsbotInput);
}

void Devsbot::jsonInputSend(String MeterJsonData,String Energyjson )
{
  String jsonString;
  JsonArray array1 = doc.to<JsonArray>();

  array1.add(MeterJsonData);
  JsonObject param2 = array1.createNestedObject();

  param2["devicelink"] = devsbotAuthToken;
  param2["device_value"] = Energyjson;

  serializeJson(doc, jsonString);
  debugLogln(jsonString+"\n");

  socketIO.sendEVENT(jsonString);
  debugLogln(" Energymeter data sent successfully ");
}




/*!
 *    @brief The device logs data to the server to know what is happening with the device while it is running
 *    @param dbDeviceLogData, It contains information about the operational information of the device while the device is running
*/

void Devsbot:: deviceLog(String dbDeviceLogData)
{
  String deviceLogapiResponse;
  String devsbotData = "gateway_api_Id=" + devsbotAuthToken + "&device_log=" + dbDeviceLogData;
  debugLogln("DeviceLog Api post requested to Server\n");
  // deviceLogapiResponse= sendHttpRequest(devsbotDeviceLogURL,devsbotData,postMethod);
  if(httpMethodTaken == 0)
  {
    deviceLogapiResponse= sendHttpRequest(devsbotDeviceLogURL,devsbotData,"POST");

    debugLog("deviceLogapiResponse : ");debugLogln(deviceLogapiResponse);
  }
  else
  {
    Serial.printf("http function is already busy \n");
  }

 /* byte logCnt=0;
  String recv_token=jwtToken;
  recv_token="Bearer " + recv_token;
  while(1)
  {
    http.begin(devsbotDeviceLogURL);
    http.addHeader("Authorization", recv_token); // Add JWT token
    http.addHeader("Content-Type", "application/x-www-form-urlencoded");  
    int deviceLogapiResponseCode=http.POST(devsbotData);
    if(deviceLogapiResponseCode!=200)
    {
      logCnt++;
      debugLogln("deviceLog response code " + String (deviceLogapiResponseCode));
      http.end();
      delay(2000);

      if(wifiStatus==0)
        reconnectingToWifi();

      if(logCnt==1)
      {
        debugLogln("fail to post a deviceLog ");
        return;
      }
    }
    else if(deviceLogapiResponseCode==200)
    {
      break;
    }
  }
  String deviceLogapiResponse = http.getString();
  debugLogln("deviceLogapiResponse  : " + deviceLogapiResponse);
  http.end();*/
}






void Devsbot::deviceContinue()
{
  if(card.tmrFlag==0)
  {
    socketIO.loop();
    devsbotStatus();
  }
}



/*!
 *    @brief Custom devsbot delay function to maintain stable connection between devsbot server and device
*/
void Devsbot::devsbotDelay(uint64_t dbMilliSeconds)
{
  uint64_t dbPauseNow = millis();
  uint64_t dbPauseDelay = dbPauseNow + dbMilliSeconds;
  while (dbPauseNow <= dbPauseDelay)
  {
    dbPauseNow = millis();
    socketIO.loop();
    devsbotStatus();
  }
}

Devsbot dBot;