//gateway concept 
//change authtoken----> gateWayId
//remove devsbotClusterID(global variable),clusterID(function parameter)
#ifndef DEVSBOTENERGYLOCAL_H
#define DEVSBOTENERGYLOCAL_H
#include <GSMmanager.h>
// /** config for GSM/GPRS Module  */
// #define TINY_GSM_MODEM_SIM7600  // SIM7600 AT instruction is compatible with A7672
// #define SerialAT Serial1
// #define TINY_GSM_RX_BUFFER   1024  // Set RX buffer to 1Kb
// #define TINY_GSM_USE_GPRS true
// #define RXD1 27    //4G MODULE RXD INTERNALLY CONNECTED, Hardware Serial 1
// #define TXD1 26    //4G MODULE TXD INTERNALLY CONNECTED, Hardware Serial 1
// #define powerPin 4 ////4G MODULE ESP32 PIN D4 CONNECTED TO POWER PIN OF A7670C CHIPSET, INTERNALLY CONNECTED


#include <Arduino.h>
#include<Preferences.h>


#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <ESP8266httpUpdate.h>
#include "FS.h"

#elif defined(ESP32)
#include <WiFi.h>
#include <HTTPClient.h>
#include<Update.h>
#include "SPIFFS.h"
#endif


#include <freertos/FreeRTOS.h>
#include <freertos/timers.h>
#include <freertos/semphr.h>

#include <WiFiClientSecure.h>
#include <WebSocketsClient.h>
#include <SocketIOclient.h>
#include <ArduinoJson.h>
#include<readmodbusdata.h>
#include<meterparams.h>
#include<sdcard.h>
#include <ESPAsyncWebServer.h>



extern TaskHandle_t sdCardTaskHandle;
extern TaskHandle_t dataTaskHandle;
extern TaskHandle_t TaskHandle_PostData_Start_S1;  // Task handle
extern SemaphoreHandle_t xHttpMutex;



class Devsbot
{
  public:
          const float defaultFirmwareVersion=1.0; // not a valid firmware version
          const bool defaultCheckVal=0;
          float deviceFirmwareVersion;
          float devsbotFirmwareVersion;

          String devicePassword= "";
          String deviceSsid= "";

     
          const char* userSsid= NULL;
          const char* userPassword= NULL;

          byte apiHitCnt=3;
          
          void begin();
          void begin(const char* authToken); //connecting to default ssid and password
          void begin(const char* authToken, const char* ssid, const char* password);
          void wifiBegin(const char* ssid, const char* password);
          void Loop();
          void sendVirtualWrite(byte dbVirtualPin, int dbVirtualData);
          void sendVirtualWrite(byte dbVirtualPin, String dbVirtualData);
          void devsbotDelay(uint64_t dbMilliSeconds);
          bool sentEnergyMeterData(String &EnergyString);
          void deviceLog(String dbDeviceLogData);

          bool instantaneousReading; //live_data
          int completeJsonReading=60;//data_interval
          uint8_t numSlave; //number of slave by default is 1
          byte slaveIdArray[32];
          void deviceContinue();
          void wifiAfterProvision();
          void RWToEEPROM(const char* authToken);
          void ReadOnlyEEPROM();
          bool checkServerConnection();
          void reconnectingToWifi();
          void WiFiEvent(WiFiEvent_t event);
          void EEPROMfirmwareVersion();
          bool acknowldgeApi(uint8_t value);
          bool meterAddressInit();
          void meterAddressData();
          String sendHttpRequest(String endpoint,String payload,char *method);//path,content To post ,post or GET
          bool wifiStatus=0;
          bool poorWifi=0;
          bool sioDisconnect=1;//by default socket io is disconnected
          bool sioDisconnectFlag=1;
          uint64_t sioDisconnectStart=0;
          uint8_t mtrMake=0;

          uint64_t calPreTime=0;
          volatile bool httpMethodTaken=0;
          bool meterAddInSpiff=0;
          bool SendDataToServer=1;


           /** functions and variable related to configuration of network form a webpage */
           String cnfSsid="";
           String cnfPass="";
           
          bool ApNetworkFlag=0;
          bool notConnetedtoNetwork=0;
          bool storeDataToSd=0;
          void saveNetworkData(String ssid, String password,String type);
          void chooseNetworkConnectivity();
          bool getNetworkDetails();
          bool readNetworkData();
          bool connectToNetwork();
          void disconnectFromNetwork();
          void wifiConnectionChecking(String ssid,String passwrd);
          static void handleProvision(AsyncWebServerRequest *request);
          bool postDataToServer(uint8_t slaveid,uint8_t virtualpin,bool Status);

          /**for gprs module */
          // void chooseNetworkConnectivity();
          // bool check4Gmodule();
          // void gsmgetmethod();
          // void gsmPostmethod();

          uint64_t previousmillis1=0;
          uint64_t currentmillis=0;

          bool maduraSteelOn=0;


          

  private:
         
          HTTPClient httpota;
          WiFiClientSecure client;
          static inline byte sIOConnectionStatus;
          
          String devsbotPassword= "";
          String devsbotSsid= "";

          String jwtToken="";
          
          const char* devsbotDefaultSsid= "Niraltek";
          const char* devsbotDefaultPassword= "Niraltek@SEM";

           // Wi-Fi credentials for AP mode
          String apSSID = "NTS_macid_";         // SSID for the Access Point
          const char* apPassword = "ntsiot@12345";     // Password for the Access Point

          String preSsid="";
          String prePassword="";
          

          String devsbotClusterID;
          String devsbotAuthToken;

          bool configArray[4]={0};
          
          //uint16_t apiResponseCode; 
          int apiResponseCode;
          String apiResponse;
          String provisionData;
          String widgetData;

          int heartBeatInterval;
          bool aliveState=true;
          int devsbotheartBeatInterval;
          bool devsbotliveData;
          int devsbotDataInterval;
          bool connected =false;
          bool gotIp=false;
          IPAddress ip;
          IPAddress serverIP;
          int serverIpResult=0;
          bool dnstoip=0;
          bool devsbotauthenticationcheck;


          const int wifiWating=15000;
          uint8_t devsbotconnectivity=0;//network connectivity by default it is wifi
          uint8_t deviceconnectivity=0;//network connectivity by default it is wifi
          String connectivityType ="";
          

          unsigned long dbMessageTimestamp = 0;
          unsigned long devsbotStatus_Time = 0;
         
          

          String digitalInputPin;
          String digitalInputPullupPin;
          String analogInputPin;

  
          // const char *apn ="airtelgprs.com"; //APN automatically detects for 4G SIM, NO NEED TO ENTER, KEEP IT BLANK
          // String server ="49.206.200.197";
          // const int port=3008;
          // String contentType="application/x-www-form-urlencoded";
          // String AuthTokenApiURL="/api/device/first/provision";
          // String deviceProvisionURL ="/api/device/provision/data";
          // String devsbotWidgetURL="/api/cluster/widget/pin";
          // String devsbotDeviceStatusURL = "/api/device/status";
          // String firmwareVersionURL="/api/device/update/version";
          // String devsbotDeviceLogURL="/api/iot/device/post";
          // String energymeterJsonURL="/api/meterjsonData";
          // String meterAddressURL="/api/device/slaveid";
          // String reverseURL="/api/config/reset";
          // String devsbotOTAUpdateURL="/api/OTAfile/download";//

          

          // const char *apn ="airtelgprs.com"; //APN automatically detects for 4G SIM, NO NEED TO ENTER, KEEP IT BLANK
          // String server ="sem-demo.devsbot.com";
          // const int port=443;
          // String contentType="application/x-www-form-urlencoded";
          // String AuthTokenApiURL="/device/first/provision";
          // String deviceProvisionURL ="/device/provision/data";
          // String devsbotDeviceStatusURL = "/device/status";
          // String devsbotWidgetURL="/cluster/widget/pin";
          // String firmwareVersionURL="/device/update/version";
          // String devsbotDeviceLogURL="/iot/device/post";//
          // String energymeterJsonURL="/meterjsonData";
          // String meterAddressURL="/device/slaveid";
          // String reverseURL="/config/reset";
          // String devsbotOTAUpdateURL="/OTAfile/download";//


          // const char* hostname = "192.168.0.149";
          // const uint16_t port=3008;
          // String AuthTokenApiURL= "http://192.168.0.149:3008/device/first/provision";  //post in while loop
          // String deviceProvisionURL= "http://192.168.0.149:3008/device/provision/data"; //get in while loop
          // String devsbotWidgetURL= "http://192.168.0.149:3008/cluster/widget/pin"; //not in while 
          // String devsbotOTAUpdateURL = "http://192.168.0.149:3008/OTAfile/download";
          // String firmwareVersionURL = "http://192.168.0.149:3008/device/update/version";// post in while
          // String devsbotDeviceStatusURL = "http://192.168.0.149:3008/device/status"; //post in while
          // String devsbotDeviceLogURL = "http://192.168.0.149:3008/iot/device/post"; //post in while
          // String energymeterJsonURL="http://192.168.0.149:3008/meterjsonData";//not in while
          // String meterAddressURL="http://192.168.0.149:3008/device/slaveid";
          // String reverseURL="http://192.168.0.149:3008/config/reset";
          // String ledStartStopApiURL="http://192.168.0.149:3008/activity-trigger"; // specially for madhura steel


           const char* hostname = "energy.devsbot.com";
           const uint16_t port=443;
           String AuthTokenApiURL= "https://energy.devsbot.com/api/device/first/provision";
           String deviceProvisionURL= "https://energy.devsbot.com/api/device/provision/data";
           String devsbotWidgetURL= "https://energy.devsbot.com/api/cluster/widget/pin";
           String devsbotOTAUpdateURL = "https://energy.devsbot.com/api/OTAfile/download";
           String firmwareVersionURL = "https://energy.devsbot.com/api/device/update/version";
           String devsbotDeviceStatusURL = "https://energy.devsbot.com/api/device/status"; 
           String devsbotDeviceLogURL = "https://energy.devsbot.com/api/iot/device/post";
           String energymeterJsonURL="https://energy.devsbot.com/api/meterjsonData";
           String ledStartStopApiURL="https://energy.devsbot.com/api/activity-trigger"; // specially for madhura steel*/
           String meterAddressURL="https://energy.devsbot.com/api/device/slaveid";
           String reverseURL="https://energy.devsbot.com/api/config/reset";


          //  const char* hostname = "sem-demo.devsbot.com";
          //  const uint16_t port=443;
          //  String AuthTokenApiURL= "https://sem-demo.devsbot.com/api/device/first/provision";
          //  String deviceProvisionURL= "https://sem-demo.devsbot.com/api/device/provision/data";
          //  String devsbotWidgetURL= "https://sem-demo.devsbot.com/api/cluster/widget/pin";
          //  String devsbotOTAUpdateURL = "https://sem-demo.devsbot.com/api/OTAfile/download";
          //  String firmwareVersionURL = "https://sem-demo.devsbot.com/api/device/update/version";
          //  String devsbotDeviceStatusURL = "https://sem-demo.devsbot.com/api/device/status"; 
          //  String devsbotDeviceLogURL = "https://sem-demo.devsbot.com/api/iot/device/post";
          //  String energymeterJsonURL="https://sem-demo.devsbot.com/api/meterjsonData";
          //  String ledStartStopApiURL="https://sem-demo.devsbot.com/api/activity-trigger"; // specially for madhura steel*/
          //  String meterAddressURL="https://sem-demo.devsbot.com/api/device/slaveid";
          //  String reverseURL="https://sem-demo.devsbot.com/api/config/reset";



        //    const char* hostname = "sem-preprod.devsbot.com";
        //    const uint16_t port=443;
        //    String AuthTokenApiURL= "https://sem-preprod.devsbot.com/api/device/first/provision";
        //    String deviceProvisionURL= "https://sem-preprod.devsbot.com/api/device/provision/data";
        //    String devsbotWidgetURL= "https://sem-preprod.devsbot.com/api/cluster/widget/pin";
        //    String devsbotOTAUpdateURL = "https://sem-preprod.devsbot.com/api/OTAfile/download";
        //    String firmwareVersionURL = "https://sem-preprod.devsbot.com/api/device/update/version";
        //    String devsbotDeviceStatusURL = "https://sem-preprod.devsbot.com/api/device/status"; 
        //    String devsbotDeviceLogURL = "https://sem-preprod.devsbot.com/api/iot/device/post";
        //    String energymeterJsonURL="https://sem-preprod.devsbot.com/api/meterjsonData";
        //    String ledStartStopApiURL="https://sem-preprod.devsbot.com/api/activity-trigger"; // specially for madhura steel*/
        //    String meterAddressURL="https://sem-preprod.devsbot.com/api/device/slaveid";
        //    String reverseURL="https://sem-preprod.devsbot.com/api/config/reset";

        
      

          
          void wifiConnectionChecking();
          void AuthToken(const char* authToken);
          bool AuthTokenAPI();
          bool deviceProvision();
          void deviceProvisionData();
          bool devicePreProvisionData();
          void firmwareUpdate();
          void widgetBegin();
          bool widgetAPI();
          void widgetPinInitialize();
          void firmwareVersionSend();
          void deviceFirmwareUpdate();
          void socketIOConnection();
          static void socketIOEvent(socketIOmessageType_t type, uint8_t * payload, size_t length);
          void devsbotAuthentication();
          void devsbotStatus();
          void widgetUpdate();
          void widgetVersionEdit();
          void sensorInput();
          void jsonInputSend(String dbInputMethod, String dbInputPin, String dbDeviceValue);
          void jsonInputSend(String MeterJsonData,String Energyjson);
          void deviceLogOTA(String dbDeviceLogOTAData);

          GSMManager gsmManager; // Add your GSMManager instance
          String gsmApn;         // To store the APN from provisioning
};

extern Devsbot dBot;
#endif
