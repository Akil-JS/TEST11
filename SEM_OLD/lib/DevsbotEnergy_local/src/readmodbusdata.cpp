#include<readmodbusdata.h>
#include<sdcard.h>

//register address corresponds to Selec
// uint16_t regAddr[] = {0x1A, 0x00, 0x14, 0x16, 0x18, 0x0E}; //26,0,20,22,24,14
// uint8_t noRegToRead[]={2,2,2,2,2,2};
// const char* vPins[] = {"V0", "V1", "V3", "V4", "V5", "V6"};  // virtual pins you may change here.
// byte noParam[]={1,1,1,1,1,1};


//register address corresponds to Schneider electric
// uint16_t regAddr[] = {3109,3203,3025,3009,3191,3059,2999,3001,3003,3077,3079,3081,3053,3055,3057,3027,3029,3031};// {Fr,wh,VLL,Iavg,pfIEC,totalPower,Ir,Iy,Ib,pfr,pfy,pfb,pr,py,pb,vrn,vyn,vbn}
// uint16_t noRegToRead[]={2,4,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2};
// const char* vPins[] = {"V0", "V1", "V3", "V4", "V5", "V6","V8","V12","V11","V2"};// virtual pins you may change here.
// byte noParam[]={1,1,1,1,1,1,3,3,3,3};

// uint16_t regAddr[]={0x9C,0x84,0x74,0x66,0x68,0x6A,0xF2,0xF4,0xF6,0x8E,0x90,0x92};
// uint16_t noRegToRead[]={2,2,2,2,2,2,2,2,2,2,2,2};
// const char* vPins[] = {"V0", "V4", "V5", "V6","V12","V11","V9","V2"};  // virtual pins you may change here.
// byte noParam[]={1,1,1,3,3,3,3,3};

// uint16_t regAddr[]={0x9C,0x94,0x74,- 0x96,0x98,0x9A,-  0x76,0x78,0x7A,- 0x66,0x68,0x6A,-  0xF2,0xF4,0xF6, - 0x8E,0x90,0x92};
// uint16_t noRegToRead[]={2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2,2};
// const char* vPins[] = {"V0","V4","V5", "V6","V12","V11","V9","V2"};  // virtual pins you may change here.
// byte noParam[]={1,1,1,3,3,3,3,3};


// const byte size=sizeof(regAddr)/sizeof(regAddr[0]);
// const byte sizevPins=sizeof(vPins)/sizeof(vPins[0]);
ModbusMaster node;
byte keyValThree=0;
const char* values[]={"R","Y","B"};
extern meterParams mtrparam[12];
extern sdcard card;

void readMeterData::serialInit()
{
  Serial.printf("serialinit begin\n");
  Serial.print("baudRate : ");Serial.println(baudRate); 
  Serial.print("parity and stop bit : ");Serial.println(parityStopbit);

  if(!dBot.storeDataToSd)
  {
    pinMode(MAX485_RE_NEG, OUTPUT);
    pinMode(MAX485_DE, OUTPUT);
  //Init in receive mode
    digitalWrite(MAX485_RE_NEG, LOW);
    digitalWrite(MAX485_DE, LOW);
    node.preTransmission(preTransmission);
    node.postTransmission(postTransmission);
    Serial2.begin(baudRate,parityStopbit);
  }
  else
    Serial2.begin(baudRate,parityStopbit,32,33);

  // Serial2.begin(baudRate,parityStopbit); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
  //  Serial2.begin(9600,SERIAL_8E1); //serial 2: RX2 and TX2 in Arduino Mega, SERIAL_8E1 8bit data,evenparity,1stopbit
  // Serial2.begin(9600,  SERIAL_8N1, 32, 33);
  delay(200);
  while(!Serial2){}
  // node.begin(1,Serial2);
  Serial.printf("Serial init completed \n");
}

void postTransmission()   //Set up call back function9
{
  digitalWrite(MAX485_RE_NEG, LOW);
  digitalWrite(MAX485_DE, LOW);
}

void preTransmission()  //Set up call back function
{
  digitalWrite(MAX485_RE_NEG, HIGH);
  digitalWrite(MAX485_DE, HIGH);
}



void readMeterData:: conversion(void* ptr,uint8_t dataType,uint8_t program)
{
  float pfVal=0.0;
  if(program == 1)
  {
    Serial.println("multiply by 1000 program 1 ");

    if(dataType==1)
      *(uint16_t*)ptr*=1000;
    else if (dataType == 2) 
      *(float*)ptr *= 1000;
    else if (dataType == 3)
      *(uint32_t*)ptr *= 1000;
    else if (dataType == 4)
      *(uint64_t*)ptr *= 1000;
  }
  else if(program == 2)
  {
    

    if (dataType == 2)
    {
      Serial.print("tempfloat :"); Serial.println(*(float*)ptr);
      
      // if (*(float*)ptr > 1)
      // {
      //   pfVal = 2 - *(float*)ptr;
      // }
      // else if (*(float*)ptr < -1)
      // {
      //   pfVal = -2 - *(float*)ptr;
      // //PF is leading
      // }

      // *(float*)ptr = pfVal;

      powerfactorcalculation(ptr);

    } 

  }
  else if (program == 3)
  {
    Serial.println("div by 10 program 3 ");
    if(dataType==1)
      *(uint16_t*)ptr/=10;
    else if (dataType == 2) 
      *(float*)ptr/= 10;
    else if (dataType == 3)
      *(uint32_t*)ptr/= 10;
    else if (dataType == 4)
      *(uint64_t*)ptr/= 10;

  }

  
}


void readMeterData::powerfactorcalculation(void *vdrptr) //power factor calculation for each phase as per IEEE
{
  Serial.println("pf cal function for schenider meter");

  float tempfloat=0.0;
  Serial.print("tempfloat :"); Serial.println(tempfloat);


  if (*(float*)vdrptr > 1)
  {
    tempfloat = 2 - *(float*)vdrptr;
  }
  else if (*(float*)vdrptr < -1)
  {
    tempfloat = -2 - *(float*)vdrptr;
    //PF is leading
  }

  Serial.print("temp float val: ");Serial.println(tempfloat);

  *(float*)vdrptr = tempfloat;
}


/** if wrong address is encountered move continue to nxt address value got jumped to nxt pin is corected */
void readMeterData ::readModbusJson(SemaphoreHandle_t fileMutex,uint8_t slaveNum=1)
{
  Serial.printf("readModbusJson begin\n");

  // const size_t capacity = JSON_ARRAY_SIZE(slaveNum) + slaveNum * (JSON_OBJECT_SIZE(sizevPins+2) + keyValThree* JSON_OBJECT_SIZE(3));
  // Serial.printf("capacity :%d \n",capacity);
  // DynamicJsonDocument docJson1(capacity + 1024);
  readDataFlag=1;
  DynamicJsonDocument docJson1(2048);
  JsonObject meterData;
  JsonObject phaseQty;
  JsonArray metersArray;

  uint8_t result;
  // uint8_t noOfSuccessCnt=0;
  uint8_t numRegToRead=0;
  bool modpollError=0;
  void *vp;
  float floatValue;
  byte slaveFailCount=0;
  byte count;
  bool timeOutFlag=0;
  bool onceSetFlag;
  uint8_t timeOutCnt=0;
  const uint8_t noOfTimeout=2;
  bool cnt=true;
  uint16_t plcData=0;
  uint32_t value_32;
  uint64_t value_64;
  //uint16_t data[2];
  metersArray = docJson1.to<JsonArray>();
  for (byte slave = 0; slave < slaveNum; slave++)
  {
    onceSetFlag=1;
    count=0;
    timeOutCnt=0;
    Serial.printf("slave : %d\n",dBot.slaveIdArray[slave]);
    //Serial.printf("slave : %d\n",slave);
    node.begin(dBot.slaveIdArray[slave],Serial2);
    //node.begin(1,Serial2);

    if(dBot.wifiStatus)
      dBot.deviceContinue();
    uint8_t i,j;
    for(i=0,j=0;i<mtrparam[slave].size;i++) //sizevPins=6,size=6
    {
      
      Serial.print("reg Address: " );Serial.print(mtrparam[slave].regAddr[i]);
      Serial.print(" vpins : ");Serial.print(mtrparam[slave].vPins[j]);
      Serial.print(" count : ");Serial.print(count);
      Serial.print("reg type : " );Serial.println(mtrparam[slave].regType[i]);
      
      // Serial.print("dataType : " );Serial.println(mtrparam[slave].dataType[i]);
      // Serial.print("noParam : " );Serial.println(mtrparam[slave].noParam[i]);
      // Serial.print("noRegToRead : " );Serial.println(mtrparam[slave].noRegToRead[i]);
      // Serial.println();

      if(mtrparam[slave].dataType[i]==3)
        numRegToRead=2;
      else
        numRegToRead=mtrparam[slave].dataType[i];


      if(mtrparam[slave].regType[i]==1 )
      {
        Serial.printf("coil Reg\n");
        result = node.readCoils(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        // delay(200);
      }
      if(mtrparam[slave].regType[i]==2 )
      {
        Serial.printf("readDiscrete Reg\n");
        result = node.readDiscreteInputs(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        // delay(200);
      }
      else if(mtrparam[slave].regType[i]==3)
      {
        Serial.printf("holding Reg\n");
        // result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
        result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        // delay(200);
      }
      else if(mtrparam[slave].regType[i]==4)
      {
        Serial.printf("Input Reg\n");
        // result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
        result = node.readInputRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        // delay(200);
      }
      
      delay(200);



      uint64_t checkStartTimer = millis();
      uint64_t checkEndTimer = checkStartTimer + modbusTimeOut;
      while (result!=node.ku8MBSuccess)
      {
        checkStartTimer=millis();
        switch (result) 
        {
          case node.ku8MBIllegalFunction:
            Serial.println("Illegal function.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal function" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBIllegalDataAddress:
            Serial.println("Illegal data address.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data address" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBIllegalDataValue:
            Serial.println("Illegal data value.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Illegal data value" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBSlaveDeviceFailure:
            Serial.println("Slave device failure.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Slave device failure" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBInvalidSlaveID:
            Serial.println("Invalid Slave ID.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid Slave ID" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBInvalidFunction:
            Serial.println("Invalid function.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid function" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          case node.ku8MBResponseTimedOut:
            Serial.println("Response timed out.");
            // dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Response timed out " + String(mtrparam[slave].regAddr[i]));
            break;
          case node.ku8MBInvalidCRC:
            Serial.println("Invalid CRC.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Invalid CRC" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
          default:
            Serial.println("Unknown error.");
            dBot.deviceLog("slaveId: " + String(dBot.slaveIdArray[slave]) + "Unknown error" + String(mtrparam[slave].regAddr[i]));
            modpollError=1;
            break;
        }
        // Serial.print("Error reading registers: ");
        // Serial.println(result);
        if(modpollError)
        {
          Serial.printf("error occured move to nxt data\n");
          break;
        }

        if(mtrparam[slave].regType[i]==1)
          result = node.readCoils(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        else if(mtrparam[slave].regType[i]==2)
          result = node.readDiscreteInputs(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
        else if(mtrparam[slave].regType[i]==3)
        {
          // result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
          result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
          // delay(300);
        }
        else if(mtrparam[slave].regType[i]==4)
        {
          //result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
          result = node.readInputRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
          // delay(300);
        }

        delay(200);


        /** check data until a for a certain time  */
        if(checkEndTimer<=checkStartTimer)
        {
          timeOutFlag=1;
          timeOutCnt++;
          Serial.printf("failcount: %d\n",slaveFailCount);

         
          if(slaveNum == 1)
            break;
          else if(slaveFailCount==slaveNum)
          {
            dBot.sentEnergyMeterData(noData);
            docJson1.clear();
            readDataFlag=0;
            return;
          }
          break;
        }
      }


      /** modpoll error occur mainly it will occur bcz of giving a wrong address in application ,
       * if reading a data from a slave fails go for nxt value ,like that go for all n value   */
      if(modpollError)
      {
        Serial.printf("make a modpollerror to 0\n");
        modpollError=0;
        if(i != mtrparam[slave].size - 1)
        {

          if(mtrparam[slave].noParam[j]==3)
          {
            Serial.print("count : "); Serial.println(count);
            count++;

            if(count < sizeof(values)/sizeof(values[0]))
              continue;
            else
            {
              j++;
              count=0;
              if(cnt==false)
                cnt=true;
            }
          }
          else
            j++;

          continue;
        }
        else
        {
          count=0; //if 3ph values are read from a slaves device ,in that instance a time out error occured and program move to nxt slave 
          cnt=true;// in that instance while reading a 3ph qty  cnt=false ,count=1.
          Serial.printf("this is last data form a json\n");
          break;
        }
      }
      

      if(timeOutFlag==1)
      {
        timeOutFlag=0;
        if(timeOutCnt < noOfTimeout)
        {
          Serial.printf("timeout occured \n");
          if(mtrparam[slave].noParam[j]==3)
          {
            Serial.print("count : "); Serial.println(count);
            count++;

            if(count < sizeof(values)/sizeof(values[0]))
            {
              continue;
            }
            else
            {
              j++;
              count=0;
              if(cnt==false)
                cnt=true;
            }
          }
          else
            j++;

          continue; // reading a nxt address of current slave
        }
        else
        {
          count=0; //if 3ph values are read from a slaves device ,in that instance a time out error occured and program move to nxt slave 
          cnt=true;// in that instance while reading a 3ph qty  cnt=false ,count=1.
          slaveFailCount++;
          timeOutCnt=0;
          break; // moving to a nxt slave
        }
      }

      timeOutCnt=0;

      if (onceSetFlag)
      {
        onceSetFlag=0;
        meterData=metersArray.createNestedObject();
        if(dBot.storeDataToSd)
        {
          DateTime now = rtc.now();
          // // Format the date as YYYY-MM-DD HH:MM:SS
          char updatetime[20]={0}; //init
          sprintf(updatetime, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(), now.day(),now.hour(), now.minute(), now.second());
          meterData["updatetime"]=updatetime;
        }

        meterData["slave_id"]=dBot.slaveIdArray[slave];
      }

      /**  parsing a uint16_t value  */
      if(mtrparam[slave].dataType[i]==1) 
      {
        plcData=node.getResponseBuffer(0); //read a 16 bit data (LSB)
        vp=&plcData;
        if(mtrparam[slave].operation[i]!=0)
          conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
        Serial.print(" vp value : ");Serial.println(*(uint16_t*)vp);
        // meterData[mtrparam[slave].vPins[j]]=String(*(uint16_t*)vp);
      }
      
      /**  parsing a float value  */
      else if(mtrparam[slave].dataType[i]==2)//float value
      {
        value_32=0;
        if(mtrparam[slave].endian[i]==1)
          value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
        else if(mtrparam[slave].endian[i]==2)
          value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        
        memcpy(&floatValue, &value_32, sizeof(floatValue));
        
        
        vp=&floatValue;
        // if(mtrparam[slave].operation[i]!=0 && !(mtrparam[slave].operation[i]==2))
        if(mtrparam[slave].operation[i]!=0)
          conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
        Serial.print(" vp value : ");Serial.println(*(float*)vp);
      }

      /**  parsing a uint32_t value  */
      else if(mtrparam[slave].dataType[i]==3)//uint32_t value
      {
        value_32=0;
        if(mtrparam[slave].endian[i]==1)
          value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
          //value_32=(node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
        else if(mtrparam[slave].endian[i]==2)
          value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
         // value_32= (node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        

        // Serial.print("lower buff : ");Serial.println(node.getResponseBuffer(0));
        // Serial.print("higher buff : ");Serial.println(node.getResponseBuffer(1));
        vp=&value_32;
        if(mtrparam[slave].operation[i]!=0)
          conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
        Serial.print(" vp value : ");Serial.println(*(uint32_t*)vp);
      }

      /**  parsing a uint64_t value  */
      else if(mtrparam[slave].dataType[i]==4)//uint64_t
      {
        value_64=0;
        if(mtrparam[slave].endian[i]==1)
        {
          //for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
          for(byte index=0;numRegToRead==4 && index<numRegToRead;index++)
            value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (index*16));
        }
        if(mtrparam[slave].endian[i]==2)
        {
          // for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
          for(byte index=0;numRegToRead==4 && index<numRegToRead;index++)
            value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (48-16*index));
        }
        vp=&value_64;
        if(mtrparam[slave].operation[i]!=0)
          conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
        Serial.print(" vp value : ");Serial.println(*(uint64_t*)vp);

        // meterData[mtrparam[slave].vPins[j]]=(*(uint64_t*)vp);
      }


      /** if virtual pin takes a ryb value eg.v1{r,y,b} */
      if(mtrparam[slave].noParam[j]==3)
      {
        if(cnt==true)
        {
          cnt=false;
          phaseQty=meterData[mtrparam[slave].vPins[j]].to<JsonObject>();
        }
        //Serial.printf("count : %d\n",count);
        if(mtrparam[slave].dataType[i]==1)
          phaseQty[values[count++]]=String(*(uint16_t*)vp);
        else if(mtrparam[slave].dataType[i]==2)
          phaseQty[values[count++]]=String(*(float*)vp,2);
        else if(mtrparam[slave].dataType[i]==3)
          phaseQty[values[count++]]=String(*(uint32_t*)vp);
        else
          phaseQty[values[count++]]=(*(uint64_t*)vp);

    
        
        if(count < sizeof(values)/sizeof(values[0])) //fix the != to <
        {
          // Serial.printf("count : %d\n",count);
          Serial.printf("continue\n");
          continue;
        }
        else
        {
          Serial.printf("count is 0 and cnt is true\n");
          count=0;
          cnt=true;
        }
      }
      else
      {
        // Serial.print("vpins : ");Serial.println(mtrparam[slave].vPins[j]);
        Serial.println();
        if(mtrparam[slave].dataType[i]==1)
          meterData[mtrparam[slave].vPins[j]]=String(*(uint16_t*)vp);
        else if(mtrparam[slave].dataType[i]==2)
          meterData[mtrparam[slave].vPins[j]]=String(*(float*)vp,2);
        else if(mtrparam[slave].dataType[i]==3)
          meterData[mtrparam[slave].vPins[j]]=String(*(uint32_t*)vp);
        else
          meterData[mtrparam[slave].vPins[j]]=(*(uint64_t*)vp);

      }
      j++;

     

    }
  }

  String jsonString="";
  // String jsonstringOneObj="";
  serializeJson(docJson1,jsonString);
  //Serial.print("On the whole memory usage: ");Serial.println(docJson1.memoryUsage());
  Serial.println("json String : " + jsonString);
  Serial.println();
  // JsonObject firstObject = docJson1[0];
  // serializeJson(firstObject,jsonstringOneObj);
  // Serial.print("length of one json string : ");Serial.println(jsonstringOneObj.length());//(lenof one object * numofslaves) + 2
  if(jsonString.length()>0 )
  {
    if(dBot.SendDataToServer)
    {
      if(!dBot.storeDataToSd)
        dBot.sentEnergyMeterData(jsonString);
      else 
      {
        if(SD.cardType()!= CARD_NONE && jsonString != "[]")
        {
          if(card.saveToSd(jsonString,fileMutex))
            card.file1Insd=1;
        }
        else
        {
          Serial.printf("!!No SD card present in SD card slot!!");
        }
      }
    }
    else
      Serial.printf("!!sending data to server is blocked!!");

  }

  jsonString.reserve(0);
  docJson1.clear();
  Serial.printf("readModbusJson End\n");
  Serial.println();
  readDataFlag=0;
}



/** if wrong address is encountered move continue to nxt address */
// void readMeterData ::readModbusJson(SemaphoreHandle_t fileMutex,uint8_t slaveNum=1)
// {
//   Serial.printf("readModbusJson begin\n");

//   // const size_t capacity = JSON_ARRAY_SIZE(slaveNum) + slaveNum * (JSON_OBJECT_SIZE(sizevPins+2) + keyValThree* JSON_OBJECT_SIZE(3));
//   // Serial.printf("capacity :%d \n",capacity);
//   // DynamicJsonDocument docJson1(capacity + 1024);
//   readDataFlag=1;
//   DynamicJsonDocument docJson1(2048);
//   JsonObject meterData;
//   JsonObject phaseQty;
//   JsonArray metersArray;

//   uint8_t result;
//   // uint8_t noOfSuccessCnt=0;
//   uint8_t numRegToRead=0;
//   bool modpollError=0;
//   void *vp;
//   float floatValue;
//   byte slaveFailCount=0;
//   byte count;
//   bool timeOutFlag=0;
//   bool onceSetFlag;
//   uint8_t timeOutCnt=0;
//   const uint8_t noOfTimeout=2;
//   bool cnt=true;
//   uint16_t plcData=0;
//   uint32_t value_32;
//   uint64_t value_64;
//   //uint16_t data[2];
//   metersArray = docJson1.to<JsonArray>();
//   for (byte slave = 0; slave < slaveNum; slave++)
//   {
//     onceSetFlag=1;
//     count=0;
//     Serial.printf("slave : %d\n",dBot.slaveIdArray[slave]);
//     //Serial.printf("slave : %d\n",slave);
//     node.begin(dBot.slaveIdArray[slave],Serial2);
//     //node.begin(1,Serial2);

//     if(dBot.wifiStatus)
//       dBot.deviceContinue();
//     uint8_t i,j;
//     for(i=0,j=0;i<mtrparam[slave].size;i++) //sizevPins=6,size=6
//     {
      
//       Serial.print("reg Address: " );Serial.print(mtrparam[slave].regAddr[i]);
//       Serial.print(" vpins : ");Serial.print(mtrparam[slave].vPins[j]);
//       Serial.print(" count : ");Serial.print(count);
//       Serial.print("reg type : " );Serial.println(mtrparam[slave].regType[i]);
      
//       // Serial.print("dataType : " );Serial.println(mtrparam[slave].dataType[i]);
//       // Serial.print("noParam : " );Serial.println(mtrparam[slave].noParam[i]);
//       // Serial.print("noRegToRead : " );Serial.println(mtrparam[slave].noRegToRead[i]);
//       // Serial.println();

//       if(mtrparam[slave].dataType[i]==3)
//         numRegToRead=2;
//       else
//         numRegToRead=mtrparam[slave].dataType[i];


//       if(mtrparam[slave].regType[i]==1 )
//       {
//         Serial.printf("coil Reg\n");
//         result = node.readCoils(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//       }
//       if(mtrparam[slave].regType[i]==2 )
//       {
//         Serial.printf("readDiscrete Reg\n");
//         result = node.readDiscreteInputs(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//       }
//       else if(mtrparam[slave].regType[i]==3)
//       {
//         Serial.printf("holding Reg\n");
//         // result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
//         result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//       }
//       else if(mtrparam[slave].regType[i]==4)
//       {
//         Serial.printf("Input Reg\n");
//         // result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
//         result = node.readInputRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//       }
      
//       delay(200);



//       uint64_t checkStartTimer = millis();
//       uint64_t checkEndTimer = checkStartTimer + modbusTimeOut;
//       while (result!=node.ku8MBSuccess)
//       {
//         checkStartTimer=millis();
//         switch (result) 
//         {
//           case node.ku8MBIllegalFunction:
//             Serial.println("Illegal function.");
//             dBot.deviceLog("Illegal function" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBIllegalDataAddress:
//             Serial.println("Illegal data address.");
//             dBot.deviceLog("Illegal data address" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBIllegalDataValue:
//             Serial.println("Illegal data value.");
//             dBot.deviceLog("Illegal data value" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBSlaveDeviceFailure:
//             Serial.println("Slave device failure.");
//             dBot.deviceLog("Slave device failure" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBInvalidSlaveID:
//             Serial.println("Invalid Slave ID.");
//             dBot.deviceLog("Invalid Slave ID" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBInvalidFunction:
//             Serial.println("Invalid function.");
//             dBot.deviceLog("Invalid function" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           case node.ku8MBResponseTimedOut:
//             Serial.println("Response timed out.");
//             timeOutCnt++;
//             break;
//           case node.ku8MBInvalidCRC:
//             Serial.println("Invalid CRC.");
//             dBot.deviceLog("Invalid CRC" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//           default:
//             Serial.println("Unknown error.");
//             dBot.deviceLog("Unknown error" + String(mtrparam[slave].regAddr[i]));
//             modpollError=1;
//             break;
//         }
//         // Serial.print("Error reading registers: ");
//         // Serial.println(result);
//         if(modpollError)
//         {
//           Serial.printf("error occured move to nxt data\n");
//           break;
//         }

//         if(mtrparam[slave].regType[i]==1)
//           result = node.readCoils(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//         else if(mtrparam[slave].regType[i]==2)
//           result = node.readDiscreteInputs(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//         else if(mtrparam[slave].regType[i]==3)
//           // result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
//           result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//         else if(mtrparam[slave].regType[i]==4)
//           //result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
//           result = node.readInputRegisters(mtrparam[slave].regAddr[i],numRegToRead); // Read two registers starting at address 0x0000
//         delay(200);

//         /** check data until a for a certain time  */
//         if(checkEndTimer<=checkStartTimer)
//         {
//           timeOutFlag=1;
//           // slaveFailCount++;
//           count=0; //if 3ph values are read from a slaves device ,in that instance a time out error occured and program move to nxt slave 
//           cnt=true;// in that instance while reading a 3ph qty  cnt=false ,count=1.
//           Serial.printf("failcount: %d\n",slaveFailCount);

         
//           if(slaveNum == 1)
//             break;
//           else if(slaveFailCount==slaveNum)
//           {
//             dBot.sentEnergyMeterData(noData);
//             docJson1.clear();
//             readDataFlag=0;
//             return;
//           }
//           break;
//         }
//       }


//       /** modpoll error occur mainly it will occur bcz of giving a wrong address in application ,
//        * if reading a data from a slave fails go for nxt value ,like that go for all n value   */
//       if(modpollError)
//       {
//         Serial.printf("make a modpollerror to 0\n");
//         modpollError=0;
//         if(i != mtrparam[slave].size - 1)
//         {

//           if(mtrparam[slave].noParam[j]==3)
//           {
//             Serial.print("count : "); Serial.println(count);
//             count++;

//             if(count < sizeof(values)/sizeof(values[0]))
//               continue;
//             else
//             {
//               j++;
//               count=0;
//               if(cnt==false)
//                 cnt=true;
//             }
//           }
//           else
//             j++;

//           continue;
//         }
//         else
//         {
//           Serial.printf("this is last data form a json\n");
//           break;
//         }
//       }
      

//       if(timeOutFlag==1)
//       {
//         timeOutFlag=0;
//         // timeOutCnt++;
//         if(timeOutCnt <= noOfTimeout)
//         {
//           Serial.printf("timeout occured \n");
//           if(mtrparam[slave].noParam[j]==3)
//           {
//             Serial.print("count : "); Serial.println(count);
//             count++;

//             if(count < sizeof(values)/sizeof(values[0]))
//               continue;
//             else
//             {
//               j++;
//               count=0;
//               if(cnt==false)
//                 cnt=true;
//             }
//           }
//           else
//             j++;

//           continue; // reading a nxt address of current slave
//         }
//         else
//         {
//           slaveFailCount++;
//           timeOutCnt=0;
//           break; // moving to a nxt slave
//         }
//       }

//       // noOfSuccessCnt++;      

//       if (onceSetFlag)
//       {
//         onceSetFlag=0;
//         meterData=metersArray.createNestedObject();
//         if(dBot.storeDataToSd)
//         {
//           DateTime now = rtc.now();
//           // // Format the date as YYYY-MM-DD HH:MM:SS
//           char updatetime[20]={0}; //init
//           sprintf(updatetime, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(), now.day(),now.hour(), now.minute(), now.second());
//           meterData["updatetime"]=updatetime;
//         }

//         meterData["slave_id"]=dBot.slaveIdArray[slave];
//       }

//       /**  parsing a uint16_t value  */
//       if(mtrparam[slave].dataType[i]==1) 
//       {
//         plcData=node.getResponseBuffer(0); //read a 16 bit data (LSB)
//         vp=&plcData;
//         if(mtrparam[slave].operation[i]!=0)
//           conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
//         Serial.print(" vp value : ");Serial.println(*(uint16_t*)vp);
//         // meterData[mtrparam[slave].vPins[j]]=String(*(uint16_t*)vp);
//       }
      
//       /**  parsing a float value  */
//       else if(mtrparam[slave].dataType[i]==2)//float value
//       {
//         value_32=0;
//         if(mtrparam[slave].endian[i]==1)
//           value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
//         else if(mtrparam[slave].endian[i]==2)
//           value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        
//         memcpy(&floatValue, &value_32, sizeof(floatValue));
        
//         vp=&floatValue;
//         if(mtrparam[slave].operation[i]!=0)
//           conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
//         Serial.print(" vp value : ");Serial.println(*(float*)vp);
//       }

//       /**  parsing a uint32_t value  */
//       else if(mtrparam[slave].dataType[i]==3)//uint32_t value
//       {
//         value_32=0;
//         if(mtrparam[slave].endian[i]==1)
//           value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
//           //value_32=(node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
//         else if(mtrparam[slave].endian[i]==2)
//           value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
//          // value_32= (node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        

//         // Serial.print("lower buff : ");Serial.println(node.getResponseBuffer(0));
//         // Serial.print("higher buff : ");Serial.println(node.getResponseBuffer(1));
//         vp=&value_32;
//         if(mtrparam[slave].operation[i]!=0)
//           conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
//         Serial.print(" vp value : ");Serial.println(*(uint32_t*)vp);
//       }

//       /**  parsing a uint64_t value  */
//       else if(mtrparam[slave].dataType[i]==4)//uint64_t
//       {
//         value_64=0;
//         if(mtrparam[slave].endian[i]==1)
//         {
//           //for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
//           for(byte index=0;numRegToRead==4 && index<numRegToRead;index++)
//             value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (index*16));
//         }
//         if(mtrparam[slave].endian[i]==2)
//         {
//           // for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
//           for(byte index=0;numRegToRead==4 && index<numRegToRead;index++)
//             value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (48-16*index));
//         }
//         vp=&value_64;
//         if(mtrparam[slave].operation[i]!=0)
//           conversion(vp,mtrparam[slave].dataType[i],mtrparam[slave].operation[i]);
//         Serial.print(" vp value : ");Serial.println(*(uint64_t*)vp);

//         // meterData[mtrparam[slave].vPins[j]]=(*(uint64_t*)vp);
//       }


//       /** if virtual pin takes a ryb value eg.v1{r,y,b} */
//       if(mtrparam[slave].noParam[j]==3)
//       {
//         if(cnt==true)
//         {
//           cnt=false;
//           phaseQty=meterData[mtrparam[slave].vPins[j]].to<JsonObject>();
//         }
//         //Serial.printf("count : %d\n",count);
//         if(mtrparam[slave].dataType[i]==1)
//           phaseQty[values[count++]]=String(*(uint16_t*)vp);
//         else if(mtrparam[slave].dataType[i]==2)
//           phaseQty[values[count++]]=String(*(float*)vp,2);
//         else if(mtrparam[slave].dataType[i]==3)
//           phaseQty[values[count++]]=String(*(uint32_t*)vp);
//         else
//           phaseQty[values[count++]]=(*(uint64_t*)vp);

    
        
//         if(count < sizeof(values)/sizeof(values[0])) //fix the != to <
//         {
//           // Serial.printf("count : %d\n",count);
//           Serial.printf("continue\n");
//           continue;
//         }
//         else
//         {
//           Serial.printf("count is 0 and cnt is true\n");
//           count=0;
//           cnt=true;
//         }
//       }
//       else
//       {
//         // Serial.print("vpins : ");Serial.println(mtrparam[slave].vPins[j]);
//         Serial.println();
//         if(mtrparam[slave].dataType[i]==1)
//           meterData[mtrparam[slave].vPins[j]]=String(*(uint16_t*)vp);
//         else if(mtrparam[slave].dataType[i]==2)
//           meterData[mtrparam[slave].vPins[j]]=String(*(float*)vp,2);
//         else if(mtrparam[slave].dataType[i]==3)
//           meterData[mtrparam[slave].vPins[j]]=String(*(uint32_t*)vp);
//         else
//           meterData[mtrparam[slave].vPins[j]]=(*(uint64_t*)vp);

//       }
//       j++;
     

//     }
//   }

//   String jsonString="";
//   // String jsonstringOneObj="";
//   serializeJson(docJson1,jsonString);
//   //Serial.print("On the whole memory usage: ");Serial.println(docJson1.memoryUsage());
//   Serial.println("json String : " + jsonString);
//   Serial.println();
//   // JsonObject firstObject = docJson1[0];
//   // serializeJson(firstObject,jsonstringOneObj);
//   // Serial.print("length of one json string : ");Serial.println(jsonstringOneObj.length());//(lenof one object * numofslaves) + 2
//   if(jsonString.length()>0 )
//   {
//     if(dBot.SendDataToServer)
//     {
//       if(!dBot.storeDataToSd)
//         dBot.sentEnergyMeterData(jsonString);
//       else 
//       {
//         if(SD.cardType()!= CARD_NONE && jsonString != "[]")
//         {
//           if(card.saveToSd(jsonString,fileMutex))
//             card.file1Insd=1;
//         }
//         else
//         {
//           Serial.printf("!!No SD card present in SD card slot!!");
//         }
//       }
//     }
//     else
//       Serial.printf("!!sending data to server is blocked!!");

//   }

//   jsonString.reserve(0);
//   docJson1.clear();
//   Serial.printf("readModbusJson End\n");
//   Serial.println();
//   readDataFlag=0;
// }



/** if wrong address is encountered move to nxt slave completely delete current packet*/
/*void readMeterData ::readModbusJson(SemaphoreHandle_t fileMutex,uint8_t slaveNum=1)
{
  Serial.printf("readModbusJson begin\n");

  // const size_t capacity = JSON_ARRAY_SIZE(slaveNum) + slaveNum * (JSON_OBJECT_SIZE(sizevPins+2) + keyValThree* JSON_OBJECT_SIZE(3));
  // Serial.printf("capacity :%d \n",capacity);
  // DynamicJsonDocument docJson1(capacity + 1024);
  readDataFlag=1;
  DynamicJsonDocument docJson1(2048);
  JsonObject meterData;
  JsonObject phaseQty;
  JsonArray metersArray;

  uint8_t result;
  void *vp;
  float floatValue;
  byte slaveFailCount=0;
  byte count=0;
  bool timeOutFlag=0;
  bool cnt=true;
  uint16_t plcData=0;
  uint32_t value_32;
  uint64_t value_64;
  //uint16_t data[2];
  metersArray = docJson1.to<JsonArray>();
  for (byte slave = 0; slave < slaveNum; slave++)
  {
    
    Serial.printf("slave : %d\n",dBot.slaveIdArray[slave]);
    //Serial.printf("slave : %d\n",slave);
    node.begin(dBot.slaveIdArray[slave],Serial2);
    //node.begin(1,Serial2);

    if(dBot.wifiStatus)
      dBot.deviceContinue();
    for(byte i=0,j=0;i<mtrparam[slave].size;i++) //sizevPins=6,size=6
    {

      Serial.print("reg type : " );Serial.println(mtrparam[slave].regType);
      Serial.print("reg Address : " );Serial.println(mtrparam[slave].regAddr[i]);
      Serial.print("dataType : " );Serial.println(mtrparam[slave].dataType[i]);
      Serial.print("noParam : " );Serial.println(mtrparam[slave].noParam[i]);
      Serial.print("noRegToRead : " );Serial.println(mtrparam[slave].noRegToRead[i]);
      Serial.println();

      if(mtrparam[slave].regType==3)
      {
        Serial.printf("holding Reg\n");
        result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
      }
      else if(mtrparam[slave].regType==4)
      {
        Serial.printf("Input Reg\n");
        result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
      }
      delay(200);

      uint64_t checkStartTimer = millis();
      uint64_t checkEndTimer = checkStartTimer + modbusTimeOut;
      while (result!=node.ku8MBSuccess)
      {
        checkStartTimer=millis();
        switch (result) 
        {
          case node.ku8MBIllegalFunction:
            Serial.println("Illegal function.");
            break;
          case node.ku8MBIllegalDataAddress:
            Serial.println("Illegal data address.");
            break;
          case node.ku8MBIllegalDataValue:
            Serial.println("Illegal data value.");
            break;
          case node.ku8MBSlaveDeviceFailure:
            Serial.println("Slave device failure.");
            break;
          case node.ku8MBInvalidSlaveID:
            Serial.println("Invalid Slave ID.");
            break;
          case node.ku8MBInvalidFunction:
            Serial.println("Invalid function.");
            break;
          case node.ku8MBResponseTimedOut:
            Serial.println("Response timed out.");
            break;
          case node.ku8MBInvalidCRC:
            Serial.println("Invalid CRC.");
            break;
          default:
            Serial.println("Unknown error.");
            break;
        }
        // Serial.print("Error reading registers: ");
        // Serial.println(result);
        if(mtrparam[slave].regType==3)
          result = node.readHoldingRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
        else if(mtrparam[slave].regType==4)
          result = node.readInputRegisters(mtrparam[slave].regAddr[i],mtrparam[slave].noRegToRead[i]); // Read two registers starting at address 0x0000
        delay(200);
        if(checkEndTimer<=checkStartTimer)
        {
          timeOutFlag=1;
          slaveFailCount++;
          count=0; //if 3ph values are read from a slaves device ,in that instance a time out error occured and program move to nxt slave 
          cnt=true;// in that instance while reading a 3ph qty  cnt=false ,count=1.
          Serial.printf("failcount: %d\n",slaveFailCount);
          if(slaveFailCount==slaveNum)
          {
            dBot.sentEnergyMeterData(noData);
            docJson1.clear();
            readDataFlag=0;
            return;
          }
          break;
        }
      }

      if(timeOutFlag==1)
      {
        timeOutFlag=0;
        break;
      }
      if (i == 0)
      {
        meterData=metersArray.createNestedObject();
        if(dBot.storeDataToSd)
        {
          DateTime now = rtc.now();
          // // Format the date as YYYY-MM-DD HH:MM:SS
          char updatetime[20]={0}; //init
          sprintf(updatetime, "%04d-%02d-%02d %02d:%02d:%02d", now.year(), now.month(), now.day(),now.hour(), now.minute(), now.second());
          meterData["updatetime"]=updatetime;
        }
        else
         meterData["slave_id"]=dBot.slaveIdArray[slave];
      }

      //data conversion
      if(mtrparam[slave].dataType[i]==1) //read directly like pLC uint32_t
      {
        plcData=node.getResponseBuffer(0); //read a 16 bit data (LSB)
        vp=&plcData;
        Serial.print(" vp value : ");Serial.println(*(uint16_t*)vp);
      }
      else if(mtrparam[slave].dataType[i]==2)//float value
      {
        value_32=0;
        if(mtrparam[slave].endian==1)
          value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
        else if(mtrparam[slave].endian==2)
          value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        
        memcpy(&floatValue, &value_32, sizeof(floatValue));
        vp=&floatValue;
        Serial.print(" vp value : ");Serial.println(*(float*)vp);
      }
      else if(mtrparam[slave].dataType[i]==3)//uint32_t value
      {
        value_32=0;
        if(mtrparam[slave].endian==1)
          value_32=((uint32_t)node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
          //value_32=(node.getResponseBuffer(1) << 16) + node.getResponseBuffer(0);//selec & Elmeasure
        else if(mtrparam[slave].endian==2)
          value_32= ((uint32_t)node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
         // value_32= (node.getResponseBuffer(0) << 16) + node.getResponseBuffer(1);//Schneider Electric
        

        Serial.print("lower buff : ");Serial.println(node.getResponseBuffer(0));
        Serial.print("higher buff : ");Serial.println(node.getResponseBuffer(1));
        vp=&value_32;
        Serial.print(" vp value : ");Serial.println(*(uint32_t*)vp);
      }
      else if(mtrparam[slave].dataType[i]==4)//uint64_t
      {
        value_64=0;
        if(mtrparam[slave].endian==1)
        {
          for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
            value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (index*16));
        }
        if(mtrparam[slave].endian==2)
        {
          for(byte index=0;mtrparam[slave].noRegToRead[i]==4 && index<mtrparam[slave].noRegToRead[i];index++)
            value_64=value_64 + ((uint64_t)node.getResponseBuffer(index) << (48-16*index));
        }
        vp=&value_64;
        Serial.print(" vp value : ");Serial.println(*(uint64_t*)vp);
      }
      
     

      //no of registers to read 
      if(mtrparam[slave].noRegToRead[i]==4)
      {
        meterData[mtrparam[slave].vPins[j]]=(*(uint64_t*)vp);
      }

      else if(mtrparam[slave].noRegToRead[i]==2)
      {
        Serial.printf("val of i: %d,val of j: %d \n",i,j);
        
        //Serial.print("noParam : ");Serial.println(mtrparam[slave].noParam[j]);
        if(mtrparam[slave].noParam[j]==3)
        {
          if(cnt==true)
          {
            cnt=false;
            phaseQty=meterData[mtrparam[slave].vPins[j]].to<JsonObject>();
          }
          //Serial.printf("count : %d\n",count);
          if(mtrparam[slave].dataType[i]==2)
            phaseQty[values[count++]]=String(*(float*)vp,2);
          else if(mtrparam[slave].dataType[i]==3)
            phaseQty[values[count++]]=String(*(uint32_t*)vp);
          
          if(count < sizeof(values)/sizeof(values[0])) //fix the != to <
          {
            // Serial.printf("count : %d\n",count);
            // Serial.printf("continue\n");
            continue;
          }
          else
          {
            Serial.printf("count is 0 and cnt is true\n");
            count=0;
            cnt=true;
          }
        }
        else
        {
          Serial.print("vpins : ");Serial.println(mtrparam[slave].vPins[j]);
          Serial.println();
          if(mtrparam[slave].dataType[i]==2)
            meterData[mtrparam[slave].vPins[j]]=String(*(float*)vp,2);
          else if(mtrparam[slave].dataType[i]==3)
            meterData[mtrparam[slave].vPins[j]]=String(*(uint32_t*)vp);
        }
      }
      else if(mtrparam[slave].noRegToRead[i]==1)
      {
        meterData[mtrparam[slave].vPins[j]]=String(*(uint16_t*)vp);
      }
      j++;
    }
    // String tempString="";
    // serializeJson(docJson1,tempString);
    // if(tempString.length()>0 && stringlenFlag==0)
    // {
    //   stringlenFlag=1;
    //   strlenOfOneSlave=tempString.length(); // 2 for }] complete one String.
    //   Serial.print("json String length for 1 slave : ");Serial.println(strlenOfOneSlave);
    // }
  }

  String jsonString="";
  // String jsonstringOneObj="";
  serializeJson(docJson1,jsonString);
  //Serial.print("On the whole memory usage: ");Serial.println(docJson1.memoryUsage());
  Serial.println("json String : " + jsonString);
  Serial.println();
  // JsonObject firstObject = docJson1[0];
  // serializeJson(firstObject,jsonstringOneObj);
  // Serial.print("length of one json string : ");Serial.println(jsonstringOneObj.length());//(lenof one object * numofslaves) + 2
  if(jsonString.length()>0 && jsonString != "[]")
  {
    if(!dBot.storeDataToSd)
      dBot.sentEnergyMeterData(jsonString);
    else
    {
      if(SD.cardType()!= CARD_NONE)
      {
        if(card.saveToSd(jsonString,fileMutex))
          card.file1Insd=1;
      }
      else
      {
        Serial.printf("!!No SD card present in SD card slot!!");
      }
    

    }
  }

  jsonString.reserve(0);

  // Serial.print("Total measurejson");Serial.println(measureJson(docJson1));
  // Serial.print("On the whole memory usage: ");Serial.println(docJson1.memoryUsage());
  docJson1.clear();
  Serial.printf("readModbusJson End\n");
  Serial.println();
  readDataFlag=0;
}*/







/*void readMeterData::countParam()
{
    byte i=0;
    while(i<sizevPins)
    {
        if(noParam[i++]==3)
        keyValThree++;
    }
    Serial.print("keyValthree : ");Serial.println(keyValThree);

}*/

void readMeterData::rtcInit()
{
  Serial.printf("rtc init\n");
  if (!rtc.begin()) 
  {
    Serial.println("Couldn't find RTC");
    while (1);
  }

  // rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  rtc.adjust(DateTime(__DATE__, __TIME__));
  // Check if the RTC lost power and if so, set the time
  if (rtc.lostPower()) 
  {
    Serial.println("RTC lost power, let's set the time!");
    rtc.adjust(DateTime(F(__DATE__), F(__TIME__)));
  }
}

readMeterData energy;
