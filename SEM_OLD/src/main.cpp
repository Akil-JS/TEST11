#include<readmodbusdata.h>
#include"sdcard.h"
// #include "esp_ota_ops.h"


// #define DBOT_GATEWAY_ID "TnjkHaPYYx"

//connecting to a office Wifi
// #define WIFI_SSID "prakash"
// #define WIFI_PASSWORD "prakash@123"

// #define WIFI_SSID "OTAINDIA"
// #define WIFI_PASSWORD "otaindia@2018"


TimerHandle_t myTimer1=NULL;
TimerHandle_t myTimer2=NULL;
SemaphoreHandle_t fileMutex=NULL;


unsigned long previousmillis=0;
unsigned long previousmillis1=0;
unsigned long currentmillis;
bool previousmillisFlag=0;

int modbusTimeOut=2000;

const uint8_t ledPins[4]={13,23,25,4};//change 
const uint8_t buttonPins[4]={26,27,22,21};

bool ledPinsState[4]={0};
bool buttonPinsStatus[4]={1,1,1,1};// initially all pins are enabed before reading eeprom value;
uint64_t debounceDelay=5000;
uint64_t lastDebounce=0;
uint64_t lastDebounce1=0;
bool firstGoVal=0;

Preferences ledState;

extern readMeterData energy;
extern sdcard card;


void writeLedStatusToEEPROM(uint8_t tempVal)
{
  for(uint8_t i=0;i<(sizeof(ledPins)/sizeof(ledPins[0]));i++)
  {
    if(i==tempVal && tempVal%2 !=0)
    //if(tempVal%2 == 1)
    {
      Serial.println("odd operation");
      ledPinsState[i]=1;
      ledPinsState[i-1]=0;
    }
    else if(i==tempVal && tempVal%2 ==0)
    //if(tempVal%2 == 0)
    {
      Serial.println("even operation");
      ledPinsState[i]=1;
      ledPinsState[i+1]=0;
    }

  }

  ledState.begin("ledState",false);
  for(uint8_t i=0;i<4;i++)
    ledState.putBool(String("LED"+ String(i)).c_str(),ledPinsState[i]);
  ledState.end();
}

void readLedStatusEEPROM()
{
  ledState.begin("ledState", false);
  for (uint8_t i = 0; i < (sizeof(ledPins)/sizeof(ledPins[0])); i++) 
  {
    ledPinsState[i] = ledState.getBool(String("LED" + String(i)).c_str(), 0); // Read as bool
    Serial.print("led pin ");Serial.print(":" + String(i) );Serial.println(ledPinsState[i]);
    digitalWrite(ledPins[i], ledPinsState[i]);  // Set LED to stored state
    if(ledPinsState[i]==1)
      buttonPinsStatus[i]=0;
      //detachInterrupt(buttonPins[i]);
  }

  if(!ledState.getBool("checkState",0))
  {
    ledState.putBool("checkState",1);
    ledState.putBool("firstgo",1);
    firstGoVal=ledState.getBool("firstgo",0);
    ledState.putBool("LED1",1);
    ledState.putBool("LED3",1);
    Serial.print("firstGoVal : ");Serial.println(firstGoVal);
    Serial.print("firstGoVal : ");Serial.println(firstGoVal);
  }
  
  ledState.end();
}

void buttonReadTask(void * parameter) 
{
  while(1)
  {
      // Get the remaining stack size (high water mark)
      UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);

      // Print the remaining stack size
      Serial.print("Remaining stack space: ");
      Serial.println(stackHighWaterMark);Serial.println();

      if(dBot.wifiStatus==1)
      {

        // if(buttonPinsStatus[0] && digitalRead(26)==LOW && (millis()-lastDebounce)>debounceDelay)
        if(buttonPinsStatus[0] && digitalRead(buttonPins[0])==LOW && (millis()-lastDebounce)>debounceDelay)
        {
          // if(dBot.postDataToServer(1,20,1))
          if(dBot.postDataToServer(1,20,1))
          {
            Serial.printf("****** button Start S1 ******\n\n");
            writeLedStatusToEEPROM(0);
            buttonPinsStatus[0]=0;
            buttonPinsStatus[1]=1;
            digitalWrite(ledPins[0],1);
            digitalWrite(ledPins[1],0);
            lastDebounce=millis();
            Serial.printf("****** button Start S1 finished ******\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server Start S1 \n");
            //dBot.deviceLog("fail to post data to server Start S1");
          }
        } 
        // else if (buttonPinsStatus[1] && digitalRead(27)==LOW && (millis()-lastDebounce)>debounceDelay) //for NO push button 
        // else if (buttonPinsStatus[1] && digitalRead(buttonPins[1])==HIGH && (millis()-lastDebounce)>debounceDelay) //for NC push button
        else if (buttonPinsStatus[1] && digitalRead(buttonPins[1])==LOW && (millis()-lastDebounce)>debounceDelay) //for NO push button 
        {
          // if(dBot.postDataToServer(1,20,0))
          if(dBot.postDataToServer(1,20,0))
          {
            Serial.printf("****** button Stop S1 ******\n\n");
            writeLedStatusToEEPROM(1);
            buttonPinsStatus[1]=0;
            buttonPinsStatus[0]=1;
            digitalWrite(ledPins[0],0);
            digitalWrite(ledPins[1],1);
            lastDebounce=millis();
            Serial.printf("****** button Stop S1 finished******\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server stop S1 \n");
            //dBot.deviceLog("fail to post data to server stop S1");
          }
        }
        // else if (buttonPinsStatus[2]  && digitalRead(22)==LOW && (millis()-lastDebounce1)>debounceDelay)
        else if (buttonPinsStatus[2]  && digitalRead(buttonPins[2])==LOW && (millis()-lastDebounce1)>debounceDelay)
        {
          if(dBot.postDataToServer(2,21,1))
          // if(dBot.postDataToServer(2,21,1))
          {
            Serial.printf("###### button Start S2 #####\n\n");
            writeLedStatusToEEPROM(2);
            buttonPinsStatus[2]=0;
            buttonPinsStatus[3]=1;
            digitalWrite(ledPins[2],1);
            digitalWrite(ledPins[3],0);
            lastDebounce1=millis();
            Serial.printf("###### button Start S2 finished #####\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server start S2 \n");
            //dBot.deviceLog("fail to post data to server start S2");
          }
        }
        // else if (buttonPinsStatus[3] && digitalRead(21)==LOW && (millis()-lastDebounce1)>debounceDelay) //for NO push button 
        // else if (buttonPinsStatus[3] && digitalRead(buttonPins[3])==HIGH && (millis()-lastDebounce1)>debounceDelay) //for NC push button
        else if (buttonPinsStatus[3] && digitalRead(buttonPins[3])==LOW && (millis()-lastDebounce1)>debounceDelay) //for NO push button 
        {
          // if(dBot.postDataToServer(2,21,0))
          if(dBot.postDataToServer(2,21,0))
          {
            Serial.printf("###### button Stop S2 #####\n\n");
            writeLedStatusToEEPROM(3);
            buttonPinsStatus[3]=0;
            buttonPinsStatus[2]=1;
            digitalWrite(ledPins[2],0);
            digitalWrite(ledPins[3],1);
            lastDebounce1=millis();
            Serial.printf("###### button Stop S2 finished #####\n\n");
          }
          else
          {
            Serial.printf("fail to post data to server stop S2 \n");
          //dBot.deviceLog("fail to post data to server stop S2");
          }
        }
      }
      else
      {
        Serial.printf("No wifi connection or some other task is posting \n\n");
      }

      vTaskDelay(300/portTICK_PERIOD_MS);
    }

}


/*********************************Running a Task energydataRead and sdCardRaed as a seperate Threads ************************************/
// Task to handle SD card operations
void sdCardTask(void *pvParameters)
{
  while (1)
  {
    // Wait for notification
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.print("Remaining stack space in sdCardTask: ");Serial.println(stackHighWaterMark);
    // Perform SD card operation
    Serial.println("SD card task running...");
    card.readFromSd(fileMutex);
    Serial.println("SD card task completed.");
    sdCardTaskHandle=NULL;
    Serial.println("sdCardTask task handle is NULL.");
    vTaskDelete(NULL);
  }
}

// Task to handle another operation
void readEnergyData(void *pvParameters)
{
  while (1)
  {
    // Wait for notification
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
    UBaseType_t stackHighWaterMark = uxTaskGetStackHighWaterMark(NULL);
    Serial.print("Remaining stack space in readEnergyDataTask: ");Serial.println(stackHighWaterMark);
    // Perform another operation
    Serial.println("Energy operation task running...");
    energy.readModbusJson(fileMutex,dBot.numSlave);
    Serial.println("Energy operation task completed.");
    dataTaskHandle=NULL;
    vTaskDelete(NULL);
  }
}

// Timer callback for SD card operation
void timerCallback2(TimerHandle_t xTimer)
{
  if(SD.cardType() != CARD_NONE)
  {
    if (dBot.wifiStatus && card.tmrFlag==0)
    {
      if(sdCardTaskHandle==NULL)
      {
        Serial.printf("timer2 is called \n");
        BaseType_t result2= xTaskCreatePinnedToCore(sdCardTask, "SDCardTask",1024*6, NULL, 1, &sdCardTaskHandle, 1);
        if(result2==pdPASS)
        {
          if((card.file1Insd||card.file2Insd) && card.tmrFlag==0)
          {
            Serial.println("Notifying SD card task.");
            xTaskNotifyGive(sdCardTaskHandle);
          }
          else
          {
            Serial.printf("data read and send not completed tmrFlag=0 \n");
          }
        }
        else
        {
          Serial.printf("sdcard task creation failed \n");
        }
      }
      else
      {
        Serial.printf("sdcard task is still running, skipping task creation\n");
      }
    }
    else
      Serial.printf("There is no internet connectivity \n");
  }
  else
    Serial.printf("!!No SD card present in SD card slot!!");
}

// Timer callback for another operation
void timerCallback1(TimerHandle_t xTimer)
{
  // Create the task for energy operation
  if(dataTaskHandle==NULL)
  {
    Serial.printf("timer1 is called \n");
    BaseType_t result1=xTaskCreatePinnedToCore(readEnergyData, "OtherFuncTask",1024*4, NULL, 1, &dataTaskHandle, 0);
    if(result1==pdPASS)
    {
      Serial.printf("readEnergyData task creation successful \n");
      if(energy.readDataFlag==0 && dBot.meterAddInSpiff)
      {
        Serial.println("Notifying energy operation task.");
        xTaskNotifyGive(dataTaskHandle);
      }
    }
    else
      Serial.printf("data read Task creation Failed\n");
  }
  else
  {
    Serial.printf("data read task is still running, skipping task creation\n");
  }

}




void setup()
{
  Serial.begin(115200);
  delay(200);
  // esp_ota_mark_app_valid_cancel_rollback();
  dBot.begin();
  energy.serialInit();


  if(dBot.maduraSteelOn)
{
  for(uint8_t i=0;i<sizeof(ledPins)/sizeof(ledPins[0]);i++)
  {
    pinMode(ledPins[i],OUTPUT);
    pinMode(buttonPins[i],INPUT);
    digitalWrite(ledPins[i],0);
  }

  readLedStatusEEPROM();

  if(firstGoVal==1)
  {
    Serial.println("disable a interrupt"); 
    digitalWrite(ledPins[1],1);
    digitalWrite(ledPins[3],1);
    buttonPinsStatus[1]=0;
    buttonPinsStatus[3]=0;
  }

  xTaskCreatePinnedToCore(
    buttonReadTask,    // Task function
    "button press",  // Name of the task
    1024*5,           // Stack size (in bytes)
    NULL,         // Task input parameter
    1,               // Task priority
    &TaskHandle_PostData_Start_S1,  // Task handle
    0                // Core where the task should run
  );
}
  
  /** below is section of code for storing a data to a sd card */
  if(dBot.storeDataToSd) //This condition will decide whether to store a data to sdcard
  {
    while(dBot.notConnetedtoNetwork); //wait until a network credentials are configured correctly
    Serial.printf("Data need to Stored in SD\n");
    card.sdInit();
    
    energy.rtcInit();
    if(SD.exists(card.sdFile1) || SD.exists(card.sdFile2)) //if this cond is false then device boots for first time 
    {
      card.file1Insd=1;
      card.readFilePosition();
    }


    if(SD.exists(card.sdFile1) && SD.exists(card.sdFile2) )
    {
      card.file1Insd=1;
      card.file2Insd=1;
      if(card.fileRead == card.sdFile1)
        card.fileSave=card.sdFile2;
      else if(card.fileRead == card.sdFile2)
        card.fileSave=card.sdFile1;
    }
    else
    {
      if(card.fileRead == card.sdFile1)
        card.fileSave=card.sdFile1;
      else if(card.fileRead == card.sdFile2)
        card.fileSave=card.sdFile2;
    }

      Serial.print("save to file : ");Serial.println(card.fileSave);
      Serial.print("Read from a file : ");Serial.println(card.fileRead);

    myTimer1 = xTimerCreate("MyTimer1", pdMS_TO_TICKS(1000*60), pdTRUE, NULL, timerCallback1);
    if (myTimer1 == NULL) 
      Serial.println("Failed to create timer!");

    //  Start the timer
    if (xTimerStart(myTimer1, 0) != pdPASS) 
      Serial.println("Failed to start timer1!");

    myTimer2 = xTimerCreate("MyTimer2", pdMS_TO_TICKS(1000*90), pdTRUE, NULL, timerCallback2);

    if (myTimer2 == NULL) 
      Serial.println("Failed to create timer2!");
    
    // Start the timer
    if (xTimerStart(myTimer2, 0) != pdPASS) 
      Serial.println("Failed to start timer2!");

    fileMutex = xSemaphoreCreateMutex();
    if (fileMutex == NULL) 
      Serial.println("Failed to create mutex");

    Serial.print("free heap in setup : ");Serial.println(ESP.getFreeHeap());
    
    Serial.println("Timer started!");
    
  }
  else
      Serial.printf("No need to Stored in SD\n");
}



void loop()
{
  if(dBot.storeDataToSd)
  {
    vTaskDelay(pdMS_TO_TICKS(200));
    xSemaphoreTake(fileMutex, portMAX_DELAY);
    dBot.Loop();
    //  if(dataTaskHandle==NULL)
    //   Serial.println("In loop readEnergyData task handle is NULL.");
    // else
    //   Serial.println("In loop readEnergyData task handle is **Not  NULL.");

    Serial.print("free heap in LOOP : ");Serial.println(ESP.getFreeHeap());
    xSemaphoreGive(fileMutex);
    
  }
  else
  {
    if(!dBot.notConnetedtoNetwork)
    {
      dBot.Loop();
      currentmillis=millis();
      if(previousmillisFlag==0)
      {
        previousmillisFlag=1;
        previousmillis=millis();
      }
      // Serial.print("currentmillis-previousmillis : ");Serial.println((currentmillis-previousmillis)/1000);
      if(currentmillis-previousmillis>=(1000*dBot.completeJsonReading))
      // if(currentmillis-previousmillis>=(1000*10))
      {
        uint64_t premillis=millis();
        energy.readModbusJson(NULL,dBot.numSlave);
        previousmillis=currentmillis+(millis()-premillis);
        //uint64_t postmillis=millis();
        //Serial.print("time for data acquire from multiple slaves : ");Serial.println((postmillis-premillis)/1000);
        //Serial.print("difference of millis-currentmillis : ");Serial.println(previousmillis/1000);
      }
    }
  }
}






/*void loop()
{
  byte i=0;
  Serial.printf("main loop\n\n");
  dBot.Loop();
  if(millis()>=5000)
  {
    currentmillis=millis();
    if(previousmillisFlag==0)
    {
      previousmillisFlag=1;
      previousmillis=millis();
    }
    Serial.print("currentmillis-previousmillis : ");Serial.println((currentmillis-previousmillis)/1000);
    //if(currentmillis-previousmillis>=(1000*dBot.completeJsonReading))
    if(currentmillis-previousmillis>=(1000*10))
    {
      uint64_t premillis=millis();
      energy.readModbusJson(dBot.numSlave);
      //readModbusJson(13);
     // uint64_t postmillis=millis();
      //Serial.print("time for data acquire from multiple slaves : ");Serial.println((postmillis-premillis)/1000);
      previousmillis=currentmillis+(millis()-premillis);
      //Serial.print("difference of millis-currentmillis : ");Serial.println(previousmillis/1000);
    }
  }
  else
  {
    Serial.printf("config a stable connection\n");
  }
}*/


