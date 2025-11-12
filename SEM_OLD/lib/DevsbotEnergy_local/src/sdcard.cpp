#include"sdcard.h"

#define SD_CS_PIN 15  // SD Card uses HSPI pins and Ethernet uses default VSPI
#define SD_CLK_PIN 14
#define SD_MOSI_PIN 13
#define SD_MISO_PIN 2

SPIClass spi2(HSPI);  //SD Card

sdcard card;
Preferences preferenceSD;

DynamicJsonDocument docEnergy(BUFFER_SIZE);
int tempCount=0;
portMUX_TYPE myMutex = portMUX_INITIALIZER_UNLOCKED;
// File dataFile;


void  sdcard :: sdInit()
{
    docEnergy.to<JsonArray>();
    spi2.begin(SD_CLK_PIN, SD_MISO_PIN, SD_MOSI_PIN, SD_CS_PIN);
    delay(200);
    if (!SD.begin(SD_CS_PIN, spi2, 80000000))
    {
        Serial.println("Card Mount Failed");
        dBot.deviceLog("!!card mount failed!!");
        cardMountFail=1;
    }
    else
    {
        Serial.println("SD card initialized.");
        uint8_t cardType = SD.cardType();
        if (cardType == CARD_NONE)
        {
            Serial.println("No SD card attached");
            dBot.deviceLog("!!No SD card present in  SD slot!!");
            cardMountFail=1;
        }
        else
        {
            Serial.print("SD Card Type: ");
            if (cardType == CARD_MMC)
            {
                Serial.println("MMC");
            }
            else if (cardType == CARD_SD)
            {
                Serial.println("SDSC");
            }
            else if (cardType == CARD_SDHC)
            {
                Serial.println("SDHC");
            }
            else
            {
                Serial.println("UNKNOWN");
            }
        }
    }
}


bool sdcard :: saveToSd(String &saveTosd,SemaphoreHandle_t fileMutex)
{
    if (xSemaphoreTake(fileMutex, portMAX_DELAY)) 
    {
        Serial.print("saving a meter Data to : "); Serial.println(fileSave);
        File filesv = SD.open(fileSave,FILE_APPEND);
        if (!filesv)
        {
            Serial.println("Failed to open file for writing");
            return false;
        }
        filesv.print(saveTosd);
        filesv.print(delimiter); // Add delimiter after JSON string
        // Serial.print("filesv size: ");
        // Serial.print(filesv.size());
        filesv.close();
        // delay(200);
        Serial.print("data saved : ");Serial.println(fileSave);
         // Release the mutex
        xSemaphoreGive(fileMutex);
        return true;
    }
    else
    {
        Serial.println("Failed to take mutex in saveTosd");
        return false;
    }
}


/****************************** fixing a issue of reading a no of lines form a file (taking a lot of time for a file read) ************************************************/

// void sdcard :: readFromSd()
// {
//     /** read the file last position form a EEPROM */
//     // static int lastPosition = 0;
//     tmrFlag=1;
//     int lineCount = 0;
//     uint8_t skipToLoop=0;
//     // int totalLines=0;
//     // lenOfOneJson=765;
//     findlenOfOneJson();
//     Serial.print("lenOfOneJson : ");Serial.println(lenOfOneJson);
//     char buffer[lenOfOneJson+1];  
//     memset(buffer, 0, sizeof(buffer));

//     // if(SD.exists(card.sdFile1))
//     //     fileRead=sdFile1;
//     // else if(SD.exists(card.sdFile2))
//     //     fileRead=sdFile2;

//     readFilePosition(); //lastPosition and fileRead value got updated
//     // totalLines=readNumofline(lastPosition+1);
//     // Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     // noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     noOfLinesToSend=((uint32_t)BUFFER_SIZE/lenOfOneJson);
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

//     // if(totalLines>noOfLinesToSend)
//     // {
//         // Serial.printf("total lines greater than no of lines to send \n");
//         if(fileRead == sdFile1)
//             fileSave=sdFile2;
//         else if(fileRead == sdFile2)
//             fileSave=sdFile1;
        
//     // }
//     Serial.print("save to file : ");Serial.println(fileSave);
//     Serial.print("Read from a file : ");Serial.println(fileRead);


//     File file = SD.open(fileRead, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         return;
//     }

//     // Seek to the last position
//     file.seek(lastPosition);
//     // file.seek(0);
//     Serial.print("file last position : " );Serial.println (lastPosition);


//     // while (file.available() && lineCount < 10) 
//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         Serial.print("last position : ");Serial.println(lastPosition);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer
//         Serial.println("data read form : " + String(fileRead) +" saved to : " + String(fileSave));

//         // // if( !(lineCount < noOfLinesToSend) )
//         // {
//         //     // lineCount++;
//         // }


//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//            // if(lineCount == noOfLinesToSend-1 || lineCount==totalLines-1) //cond to check if all data are packed as a json
//             if((lineCount == noOfLinesToSend-1) || (!file.available())) //cond to check if all data are packed as a json as per a buffer size of 4096
//             {
//                 if(dBot.wifiStatus && sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     // if(noOfLinesToSend < totalLines) //after sending a lines to sever (cond is redundant)
//                     // {
//                         Serial.printf("making a linecount 0 and continue\n");
//                         // totalLines=totalLines-(lineCount+1);
//                         // noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                         lineCount=0;
//                         saveFilePosition(file.position(),fileRead);
//                         lastPosition = file.position();
//                         file.seek(lastPosition);
//                         Serial.print("continue lastPosition: ");Serial.println(lastPosition);
//                     // }

//                     if(file.available())
//                     {
//                         Serial.printf("data Still exists in file continue reading \n");
//                         continue;
//                     }
//                     else
//                     // if(lineCount == totalLines-1) // instead of this condition check file.available() to check a file EOF
//                     {
//                         Serial.printf("All lines are read form a file \n");
//                         lastPosition=0;
//                         file.close();
//                         delay(200);//small delay for a file to get closed completely
//                         if(deleteFromSd() && checkOtherFileisEmpty()) //file1 has to be deleted and file 2 is not empty
//                         {
//                             vTaskSuspend(dataTaskHandle); // Suspend Task 1
//                             skipToLoop++;
//                             Serial.print("skipToloop : ");Serial.println(skipToLoop);
//                             Serial.print("data is present in : ");Serial.println(fileSave);
//                             // fileRead=sdFile2;
//                             // fileSave=sdFile1;
//                             if(fileRead ==sdFile1)
//                             {
//                                 fileRead=sdFile2;
//                                 fileSave=sdFile1;
//                             }
//                             else if(fileRead==sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile2;
//                             }
//                             /***********************************/
//                             // totalLines=readNumofline(lastPosition);
//                             // Serial.print("totalLines in file "+ String(fileRead));Serial.println(totalLines);
//                             // noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                             vTaskResume(dataTaskHandle); // Resume Task 1
//                             lineCount=0;
//                             saveFilePosition(0,fileRead);
//                             if(skipToLoop == 2)
//                             {

//                                 Serial.print("skipToLoop, save to file : ");Serial.println(fileSave);
//                                 Serial.print("skipToLoop, Read from a file : ");Serial.println(fileRead);
//                                 break;
//                             }
//                             file= SD.open(fileRead, FILE_READ);
//                             lastPosition = 0;
//                             file.seek(lastPosition);
//                             Serial.print("At file continue, save to file : ");Serial.println(fileSave);
//                             Serial.print("At file continue, Read from a file : ");Serial.println(fileRead);
//                             continue;
//                         }
//                         else
//                         {
//                             Serial.println(" other file " + String(fileSave) + "is empty ");
                            
//                             if(fileRead ==sdFile1)
//                                 fileSave = sdFile1;
//                             else if(fileRead == sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile1;
//                                 // fileSave=sdFile2;
//                             }
//                         }

//                         Serial.print("At fileclose, save to file : ");Serial.println(fileSave);
//                         Serial.print("At close Read from a file : ");Serial.println(fileRead);
//                         saveFilePosition(0,fileRead);
//                         break;
//                     }

//                     Serial.printf("think a part of code is redundand\n");
//                     lastPosition = file.position();
//                     file.seek(lastPosition);
//                     /** update the file pointer lastposition to a EEprom as well */
//                 }
//                 else
//                 {
//                     file.close();
//                     Serial.printf("can't able to post data \n");
//                     return;
//                 }
             
//             }
//         }
//         lineCount++;
//     }
    
//     // Save the current file position
//     // lastPosition = file.position();
//     Serial.print("file last after file read : " );Serial.println (lastPosition);
//     // Close the file
//     file.close();
//     tmrFlag=0;
// }

/*********************************************** after read and close file1 and read a file2 in next send interval ********************************/

// void sdcard :: readFromSd()
// {
//     /** read the file last position form a EEPROM */
//     // static int lastPosition = 0;
//     tmrFlag=1;
//     int lineCount = 0;
//     // uint8_t skipToLoop=0;
//     // int totalLines=0;
//     // lenOfOneJson=765;
//     findlenOfOneJson();
//     Serial.print("lenOfOneJson : ");Serial.println(lenOfOneJson);
//     char buffer[lenOfOneJson+100];  
//     memset(buffer, 0, sizeof(buffer));

//     // if(SD.exists(card.sdFile1))
//     //     fileRead=sdFile1;
//     // else if(SD.exists(card.sdFile2))
//     //     fileRead=sdFile2;

//     // readFilePosition(); //lastPosition and fileRead value got updated
//     // totalLines=readNumofline(lastPosition+1);
//     // Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     // noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     noOfLinesToSend=((uint32_t)BUFFER_SIZE/lenOfOneJson);
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

//     // if(totalLines>noOfLinesToSend)
//     // {
//         // Serial.printf("total lines greater than no of lines to send \n");
//         if(fileRead == sdFile1)
//             fileSave=sdFile2;
//         else if(fileRead == sdFile2)
//             fileSave=sdFile1;
        
//     // }
//     Serial.print("save to file : ");Serial.println(fileSave);
//     Serial.print("Read from a file : ");Serial.println(fileRead);


//     File file = SD.open(fileRead, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         tmrFlag=0;
//         return;
//     }

//     // Seek to the last position
//     Serial.print("file last position : " );Serial.println (lastPosition);
//     file.seek(lastPosition);
//     // file.seek(0);


//     while (file.available())
//     {
//         // memset(buffer, 0, sizeof(buffer));
//         int bytesRead = file.readBytesUntil('\n', buffer, lenOfOneJson+1);//sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         Serial.print("last position : ");Serial.println(lastPosition);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer
//         Serial.println("data read form : " + String(fileRead) +" saved to : " + String(fileSave));


//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//             if((lineCount == noOfLinesToSend-1) || (!file.available())) //cond to check if all data are packed as a json as per a buffer size of 4096
//             {
//                 if(dBot.wifiStatus && sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     // if(noOfLinesToSend < totalLines) //after sending a lines to sever (cond is redundant)
//                     // {
//                         Serial.printf("making a linecount 0 and continue\n");
//                         // totalLines=totalLines-(lineCount+1);
//                         // noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                         lineCount=0;
//                         lastPosition = file.position();
//                         if(lastPosition!=4294967295)
//                             saveFilePosition(lastPosition,fileRead);
//                         // file.seek(lastPosition);
//                         Serial.print("continue lastPosition: ");Serial.println(lastPosition);
//                         // Serial.print("continue filepos: ");Serial.println(file.position());
//                     // }

//                     if(file.available())
//                     {
//                         Serial.printf("data Still exists in file continue reading \n");
//                         // Serial.print("continue filepos: ");Serial.println(file.position());
//                         continue;
//                     }
//                     else
//                     // if(lineCount == totalLines-1) // instead of this condition check file.available() to check a file EOF
//                     {
//                         Serial.printf("All lines are read form a file \n");
//                         lastPosition=0;
//                         file.close();
//                         delay(200);//small delay for a file to get closed completely
//                         if(deleteFromSd() && checkOtherFileisEmpty()) //file1 has to be deleted and file 2 is not empty
//                         {
//                             vTaskSuspend(dataTaskHandle); // Suspend Task 1
//                             // skipToLoop++;
//                             // Serial.print("skipToloop : ");Serial.println(skipToLoop);
//                             Serial.print("data is present in : ");Serial.println(fileSave);
//                             // fileRead=sdFile2;
//                             // fileSave=sdFile1;
//                             if(fileRead ==sdFile1)
//                             {
//                                 fileRead=sdFile2;
//                                 fileSave=sdFile1;
//                             }
//                             else if(fileRead==sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile2;
//                             }
//                             /***********************************/
//                             vTaskResume(dataTaskHandle); // Resume Task 1
//                             lineCount=0;
//                         }
//                         else
//                         {
//                             Serial.println(" other file " + String(fileSave) + "is empty ");
                            
//                             if(fileRead ==sdFile1)
//                                 fileSave = sdFile1;
//                             else if(fileRead == sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile1;
//                                 // fileSave=sdFile2;
//                             }
//                         }

//                         Serial.print("At fileclose, save to file : ");Serial.println(fileSave);
//                         Serial.print("At close Read from a file : ");Serial.println(fileRead);
//                         saveFilePosition(0,fileRead);
//                         break;
//                     }

//                 }
//                 else
//                 {
//                     file.close();
//                     Serial.printf("can't able to post data \n");
//                     tmrFlag=0;
//                     return;
//                 }
             
//             }
//         }
//         lineCount++;
//     }
    
    
//     Serial.print("file last after file read : " );Serial.println (lastPosition);
//     file.close();
//     tmrFlag=0;
// }


/************************* change the fileread and saveptr break from while  **********************/

void sdcard :: readFromSd(SemaphoreHandle_t fileMutex)
{
    /** read the file last position form a EEPROM */
    tmrFlag=1;
    int lineCount = 0;
    bool dataNotSent=0;
    findlenOfOneJson();
    Serial.print("lenOfOneJson : ");Serial.println(lenOfOneJson);
    char buffer[lenOfOneJson+100];  
    memset(buffer, 0, sizeof(buffer));

   
    noOfLinesToSend=((uint32_t)BUFFER_SIZE/lenOfOneJson);
    Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

    readFilePosition();
    if(fileRead == sdFile1)
        fileSave=sdFile2;
    else if(fileRead == sdFile2)
        fileSave=sdFile1;
        
    Serial.print("save to file : ");Serial.println(fileSave);
    Serial.print("Read from a file : ");Serial.println(fileRead);


    File file = SD.open(fileRead, FILE_READ);
    if (!file)
    {
        Serial.println("Failed to open file for reading");
        tmrFlag=0;
        return;
    }

    // Seek to the last position
    Serial.print("file last position : " );Serial.println (lastPosition);
    file.seek(lastPosition);


    while (file.available())
    {
        // memset(buffer, 0, sizeof(buffer));
        int bytesRead = file.readBytesUntil('\n', buffer, lenOfOneJson);//sizeof(buffer));
        Serial.printf("no of bytes : %d\n",bytesRead);
        Serial.print("last position : ");Serial.println(lastPosition);
        buffer[bytesRead] = '\0'; // Null-terminate the buffer
        Serial.println("data read form : " + String(fileRead) +" saved to : " + String(fileSave));

        if (lineCount < noOfLinesToSend)
        {
            Serial.print("lineCount : ");Serial.println(lineCount);
            appendDataTojson(buffer); //if not append and sent to server successfully
            memset(buffer, 0, sizeof(buffer)); // Clear send buffer
            if((lineCount == noOfLinesToSend-1) || (!file.available())) //cond to check if all data are packed as a json as per a buffer size of 4096
            {
                xSemaphoreTake(fileMutex, portMAX_DELAY);
                lastPosition = file.position();
                file.close();
                Serial.print("free heap in sdREAD : ");Serial.println(ESP.getFreeHeap());
                if(dBot.wifiStatus && dBot.checkServerConnection() && sendToServer()) //if data send to sever successfully change the file pointer
                {
                    xSemaphoreGive(fileMutex);
                    // lastPosition = file.position();
                    // file.close();
                    // delay(200);

                    Serial.printf("making a linecount 0 and continue\n");
                    lineCount=0;
                    if(lastPosition!=4294967295)
                        saveFilePosition(lastPosition,fileRead);

                    file = SD.open(fileRead, FILE_READ);
                    if (!file)
                    {
                        Serial.println("Failed to open file for reading");
                        tmrFlag=0;
                        return;
                    }
                    file.seek(lastPosition);
                    Serial.print("continue lastPosition: ");Serial.println(lastPosition);
                }
                else
                {
                    // file.close();
                    // delay(200);//small delay for a file to get closed completely
                    xSemaphoreGive(fileMutex);
                    Serial.printf("can't able to post data \n");
                    dataNotSent=1;
                    break;
                }
             
            }
        }
        lineCount++;
    }

    if(dataNotSent==0)
    {
        Serial.printf("All lines are read form a file \n");
        xSemaphoreTake(fileMutex, portMAX_DELAY);
        if(deleteFromSd() && checkOtherFileisEmpty()) //file1 has to be deleted and file 2 is not empty
        {
            // vTaskSuspend(dataTaskHandle); // Suspend Task 1
            Serial.print("data is present in : ");Serial.println(fileSave);
            if(fileRead ==sdFile1)
            {
                fileRead=sdFile2;
                fileSave=sdFile1;
            }
            else if(fileRead==sdFile2)
            {
                fileRead=sdFile1;
                fileSave=sdFile2;
            }
            // vTaskResume(dataTaskHandle); // Resume Task 1
            lineCount=0;

        }
        else
        {
            Serial.println(" other file " + String(fileSave) + "is empty ");
            
            if(fileRead ==sdFile1)
                fileSave = sdFile1;
            else if(fileRead == sdFile2)
            {
                fileRead=sdFile1;
                fileSave=sdFile1;
            }
        }

        Serial.print("At fileclose, save to file : ");Serial.println(fileSave);
        Serial.print("At close Read from a file : ");Serial.println(fileRead);
        saveFilePosition(0,fileRead);
        xSemaphoreGive(fileMutex);

    }

    
    
    Serial.print("file last after file read : " );Serial.println (lastPosition);
    file.close();
    delay(100);
    tmrFlag=0;
}


bool sdcard :: deleteFromSd()
{
    if (SD.remove(fileRead))
    {
        Serial.println("file  " + String(fileRead) + " deleted successfully");
        
        return 1;
    }
    else
    {
        Serial.println("Delete failed");
        return 0;
    }
}

void sdcard ::saveFilePosition(uint32_t position,char *fileReadname)
{
    preferenceSD.begin("sdFile",false);
    preferenceSD.putUInt("filePos", position);
    preferenceSD.putString("fileRead",fileReadname);
    preferenceSD.end();
}



void sdcard:: readFilePosition()
{
    String tempString="";
    preferenceSD.begin("sdFile",true);
    lastPosition=preferenceSD.getUInt("filePos",0);
    tempString=preferenceSD.getString("fileRead",readFrom1);
    preferenceSD.end();
    if(tempString == readFrom1)
        fileRead=sdFile1;
    else
        fileRead =sdFile2;
  
    Serial.print("lastPosition : ");Serial.println(lastPosition);
    Serial.print("fileRead : ");Serial.println(fileRead);
}

uint8_t sdcard :: appendDataTojson(char * tempBuff)
{
    Serial.print("tempBuff : ");Serial.println(tempBuff);
    Serial.printf("appending a data to form a json \n");

    DynamicJsonDocument inputDoc(lenOfOneJson);
    DeserializationError error = deserializeJson(inputDoc, tempBuff);
    if (error)
    {
        Serial.print("Input JSON deserialization failed: ");
        Serial.println(error.c_str());
        return 3;
    }

    docEnergy.add(inputDoc.as<JsonArray>());
    return 0;
}

bool sdcard:: sendToServer()
{
    bool tempBool=0;
    serializeJson(docEnergy, engString);
    Serial.print("engString : ");Serial.println(engString);
    tempBool = dBot.sentEnergyMeterData(engString);
    // if(dBot.sentEnergyMeterData(engString))
    // return 1;
    // else
    // return 0;
    docEnergy.clear();
    return tempBool;

}

bool sdcard :: checkOtherFileisEmpty()
{
    delay(200);
    Serial.println("checking other file " + String(fileSave) +" is empty or not");
    bool sizeFlag=1;
    if (SD.exists(fileSave))
    {
        Serial.println(String(fileSave) + " exists");
        File file = SD.open(fileSave, FILE_READ);
        if (file)
        {
            if (file.size() == 0)
            {
                Serial.println("File is empty.");
                sizeFlag=0;
            }
            else
            {
                Serial.println("File is not empty.");
                Serial.print("File size: ");
                Serial.print(file.size());
                Serial.println(" bytes.");
            }
            file.close();
        }
        else
        {
            Serial.println("Failed to open file.");
        }
    }
    else
    {
        Serial.println("File does not exist.");
        sizeFlag=0;
    }

   return sizeFlag;
}


void sdcard :: findlenOfOneJson()
{   
    String tempStr="";
    File tempFile = SD.open(fileRead, FILE_READ);
    while(tempFile.available())
    {
        tempStr=tempFile.readStringUntil('\n');
        break;
    }

    Serial.print("tempStr : ");Serial.println(tempStr);

    DeserializationError error=deserializeJson(docEnergy, tempStr);
    if(!error)
    {

        JsonObject firstObject = docEnergy[0];
        // Serial.print("Length of the JSON object: ");
        // Serial.println(firstObject.size());
        tempStr="";
        serializeJson(firstObject,tempStr);
        Serial.print("Stringify json : ");Serial.println(tempStr);
        Serial.print("len : ");Serial.println(tempStr.length());
        // lenOfOneJson=(tempStr.length()*dBot.numSlave)+ 2; //change temp tempStr.length()*dBot.salvenum
        lenOfOneJson=(tempStr.length()*dBot.numSlave)+ 4; //change temp tempStr.length()*dBot.salvenum
        Serial.print("findlenOfOneJson lenOfOneJson: ");Serial.println(lenOfOneJson);
    }
    else
        Serial.printf("DeserializationError in findlenOfOneJson\n");

    docEnergy.clear();
    tempFile.close();
}
/************************************* END ****************************************** */

/*int sdcard :: readNumofline(uint32_t readFrom)
{
    Serial.printf("reading total number of lines in a file\n");
    int recordCount=0;
    File tempFile = SD.open(fileRead, FILE_READ);
    tempFile.seek(readFrom);
    int buffersize=4096;
    char buffer[buffersize+1];
    while (tempFile.available())
    {
        int bytesRead = tempFile.readBytes(buffer, buffersize); // Read up to bufferSize bytes
        buffer[bytesRead] = '\0'; // Null-terminate the buffer to safely process it as a string
        for (int i = 0; i < bytesRead; i++) 
        {
            if (buffer[i] == '\n') 
                recordCount++; // Count the newline characters
        
        }

        // char c = (char)tempFile.read();
        // if (c == '\n')
        // {
        //     // Serial.print("file position : ");Serial.println(tempFile.position());
        //     // Serial.printf("************************\n");
        //     recordCount++;
        // }
    }
    Serial.print("recordCount : ");Serial.println(recordCount);

    tempFile.close();
    return recordCount;
}*/



//method 1
// void sdcard :: readFromSd()
// {
//     int totalLines=0;
//     int lineCount=0;
//     lenOfOneJson=319;
//     char buffer[lenOfOneJson+1];   // Buffer for each line
//     bool allDone=0;
//     memset(buffer, 0, sizeof(buffer)); // Clear send buffer

//     /* revisit this lines eg: reading a data form a 10 slaves only 5 slaves can able to give data  ,so we need to calulate for all 10 slaves of data */
//     // Serial.print("lenOfOneJson record :");Serial.println(noOfLinesToSend);

//     totalLines=readNumofline();

//     // noOfLinesToSend =(uint32_t)BUFFER_SIZE/lenOfOneJson; 
//     Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) > totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     // noOfLinesToSend =9; 
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);
//     if(totalLines == noOfLinesToSend)
//         allDone=1;


//     File file = SD.open(sdFile1, FILE_READ);
//     if (!file) 
//     {
//       Serial.println("Failed to open a energylog file for reading.");
//       return;
//     }

//     File fileTemp = SD.open(sdFile2,FILE_WRITE);
//     if (!fileTemp) 
//     {
//       Serial.println("Failed to open temp file for writing.");
//       fileTemp.close();
//       return;
//     }

//     // if(totalLines==1) // read a data from a file and sent to server (device has its internet connectivity )
//     //     sentToServer();

//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer

//         // if(totalLines==1)
//         //    break;

//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//             if(lineCount == noOfLinesToSend-1)
//             {
//                 if(sendToServer())
//                 {
//                 }
//                 else
//                 {
//                     file.close();
//                     return;
//                 }
             
//             }
//             if(allDone == 1 &&  lineCount==(totalLines-1))
//             {
//                 Serial.println("sending a last records");
//                 if(sendToServer())
//                     deleteFromSd();
//                 else
//                 {
//                     file.close();
//                     return;
//                 }
//             }
//         }
//         else
//         {
//             Serial.println("noOfLinesToSend is greater");
//             fileTemp.print(buffer);fileTemp.print('\n');
//             if(lineCount==totalLines-1)
//             {
//                 lineCount=0;
//                 file.close();
//                 fileTemp.close();
//                 deleteFromSd();
//                 SD.rename(sdFile2, sdFile1);
//                 delay(200);
//                 file = SD.open(sdFile1, FILE_READ);
//                 fileTemp = SD.open(sdFile2,FILE_WRITE);
//                 if (!file)
//                 {
//                     Serial.println("Failed to open a energylog file for reading.");
//                     return;
//                 }
//                 totalLines=readNumofline();
//                 allDone=(totalLines<=noOfLinesToSend)?1:0;
//                 Serial.print("allDOne flag : ");Serial.println(allDone);
//                 Serial.print("total lines : ");Serial.println(totalLines);
//                 if(totalLines!=0)
//                 {
//                     Serial.println("continue");
//                     continue;
//                 }
//                 else
//                 {
//                     Serial.println("break");
//                     break;
//                 }
//             }
//         }
//         lineCount++;
//     }

//     file.close();
//     fileTemp.close();

//     if(totalLines==1)
//     {
//      if(dBot.sentEnergyMeterData(buffer))
//         deleteFromSd();
//     }

//     Serial.printf("All lines are read from a file \n");
// }

//method 2
// void sdcard :: readFromSd()
// {
//     static int lastPosition = 0;
//     tmrFlag=1;
//     int lineCount = 0;
//     int totalLines=0;
//     // bool allDone=0;
//     lenOfOneJson=319;
//     char buffer[lenOfOneJson+1];  
//     memset(buffer, 0, sizeof(buffer));

//     totalLines=readNumofline();
//     Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

//     // if(totalLines>noOfLinesToSend)
//     // {
//     //     fileSave=sdFile2;
//     //     Serial.print("filename : ");Serial.println(fileSave);
//     // }


//     File file = SD.open(fileRead, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         return;
//     }

//     // Seek to the last position
//     file.seek(lastPosition);
//     Serial.print("file last position : " );Serial.println (lastPosition);


//     // while (file.available() && lineCount < 10) 
//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer

//         // if(totalLines==1 && dBot.sentEnergyMeterData(buffer))
//         // {
//         //     file.close();
//         //     deleteFromSd();
//         //     break;
//         // }
//         // else
//         //     break;

//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//            // if(lineCount == noOfLinesToSend-1 || lineCount==totalLines-1) //cond to check if all data are packed as a json
//             if(lineCount == noOfLinesToSend-1) //cond to check if all data are packed as a json
//             {
//                 if(dBot.wifiStatus && sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     if(noOfLinesToSend < totalLines)
//                     {
//                         Serial.printf("making a linecount 0 and continue\n");
//                         totalLines=totalLines-(lineCount+1);
//                         noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                         lineCount=0;
//                         lastPosition = file.position();
//                         file.seek(lastPosition);
//                         continue;
//                     }

//                     if(lineCount == totalLines-1)
//                     {
//                         Serial.printf("All lines are read form a file \n");
//                         lastPosition=0;
//                         file.close();
//                         deleteFromSd();
//                         break;
//                     }
//                     lastPosition = file.position();
//                     file.seek(lastPosition);
//                     /** update the file pointer lastposition to a EEprom as well */
//                 }
//                 else
//                 {
//                     file.close();
//                     return;
//                 }
             
//             }
//         }
//         lineCount++;
//     }
    

//     // Save the current file position
//     // lastPosition = file.position();
//     Serial.print("file last after file read : " );Serial.println (lastPosition);

//     // Close the file
//     file.close();
//     tmrFlag=0;
// }


/* A seperate file2 for storing a energy data while reading data form a file1*/
// void sdcard :: readFromSd()
// {

//     /** read the file last position form a EEPROM */
//     static int lastPosition = 0;
//     tmrFlag=1;
//     int lineCount = 0;
//     int totalLines=0;
//     // bool allDone=0;
//     lenOfOneJson=319;
//     char buffer[lenOfOneJson+1];  
//     memset(buffer, 0, sizeof(buffer));

//     if(SD.exists(card.sdFile1))
//         fileRead=sdFile1;
//     else
//         fileRead=sdFile2;

//     totalLines=readNumofline();
//     Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

//     if(totalLines>noOfLinesToSend)
//     {
//         // fileSave=sdFile2;
//         Serial.printf("total lines greater than no of lines to send \n");
//         if(fileRead == sdFile1)
//             fileSave=sdFile2;
//         else if(fileRead == sdFile2)
//             fileSave=sdFile1;
        
//     }
//     Serial.print("save to file : ");Serial.println(fileSave);
//     Serial.print("Read from a file : ");Serial.println(fileRead);


//     File file = SD.open(fileRead, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         return;
//     }

//     // Seek to the last position
//     file.seek(lastPosition);
//     Serial.print("file last position : " );Serial.println (lastPosition);


//     // while (file.available() && lineCount < 10) 
//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer
//         Serial.println("data read form : " + String(fileRead) +" saved to : " + String(fileSave));
//         // if(totalLines==1 && dBot.sentEnergyMeterData(buffer))
//         // {
//         //     file.close();
//         //     deleteFromSd();
//         //     break;
//         // }
//         // else
//         //     break;

//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//            // if(lineCount == noOfLinesToSend-1 || lineCount==totalLines-1) //cond to check if all data are packed as a json
//             if(lineCount == noOfLinesToSend-1) //cond to check if all data are packed as a json
//             {
//                 if(dBot.wifiStatus && sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     if(noOfLinesToSend < totalLines)
//                     {
//                         Serial.printf("making a linecount 0 and continue\n");
//                         totalLines=totalLines-(lineCount+1);
//                         noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                         lineCount=0;
                        // saveFilePosition(file.position(),fileRead);
//                         lastPosition = file.position();
//                         file.seek(lastPosition);
//                         continue;
//                     }

//                     if(lineCount == totalLines-1)
//                     {
//                         Serial.printf("All lines are read form a file \n");
//                         lastPosition=0;
//                         file.close();
//                         if(deleteFromSd() && checkOtherFileisEmpty()) //file1 has to be deleted and file 2 is not empty
//                         {
//                             Serial.print("data is present in : ");Serial.println(fileSave);
//                             // fileRead=sdFile2;
//                             // fileSave=sdFile1;
//                             if(fileRead ==sdFile1)
//                             {
//                                 fileRead=sdFile2;
//                                 fileSave=sdFile1;
//                             }
//                             else if(fileRead==sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile2;
//                             }
//                             /***********************************/
//                             totalLines=readNumofline();
//                             Serial.print("totalLines in file "+ String(fileRead));Serial.println(totalLines);
//                             noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                             lineCount=0;
                            // saveFilePosition(0,fileRead);
//                             file= SD.open(fileRead, FILE_READ);
//                             lastPosition = 0;
//                             file.seek(lastPosition);
//                             Serial.print("At file continue, save to file : ");Serial.println(fileSave);
//                             Serial.print("At file continue, Read from a file : ");Serial.println(fileRead);
//                             continue;
//                         }
//                         else
//                         {
//                             Serial.println(" other file " + String(fileSave) + "is empty ");
                            
//                             if(fileRead ==sdFile1)
//                                 fileSave = sdFile1;
//                             else if(fileRead == sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile1;
//                                 // fileSave=sdFile2;
//                             }
//                         }

//                         Serial.print("At fileclose, save to file : ");Serial.println(fileSave);
//                         Serial.print("At close Read from a file : ");Serial.println(fileRead);
//                         break;
//                     }

//                     lastPosition = file.position();
//                     file.seek(lastPosition);
//                     /** update the file pointer lastposition to a EEprom as well */
//                 }
//                 else
//                 {
//                     file.close();
//                     return;
//                 }
             
//             }
//         }
//         lineCount++;
//     }
    

//     // Save the current file position
//     // lastPosition = file.position();
//     Serial.print("file last after file read : " );Serial.println (lastPosition);

//     // Close the file
//     file.close();
//     tmrFlag=0;
// }
/************************************************************************************************/

/************** save a file pointer to a EEPROM and read a file position from a EEPROM ************/
// void sdcard :: readFromSd()
// {
//     /** read the file last position form a EEPROM */
//     // static int lastPosition = 0;
//     tmrFlag=1;
//     int lineCount = 0;
//     int totalLines=0;
//     // bool allDone=0;
//     lenOfOneJson=313;
//     Serial.print("lenOfOneJson : ");Serial.println(lenOfOneJson);
//     char buffer[lenOfOneJson+1];  
//     memset(buffer, 0, sizeof(buffer));

//     // if(SD.exists(card.sdFile1))
//     //     fileRead=sdFile1;
//     // else if(SD.exists(card.sdFile2))
//     //     fileRead=sdFile2;

//     readFilePosition(); //lastPosition and fileRead value got updated
//     totalLines=readNumofline(lastPosition+1);
//     Serial.print("Total no of lines in a file : ");Serial.println(totalLines);
//     noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//     Serial.print("noOfLinesToSend to server :");Serial.println(noOfLinesToSend);

//     if(totalLines>noOfLinesToSend)
//     {
//         // fileSave=sdFile2;
//         Serial.printf("total lines greater than no of lines to send \n");
//         if(fileRead == sdFile1)
//             fileSave=sdFile2;
//         else if(fileRead == sdFile2)
//             fileSave=sdFile1;
        
//     }
//     Serial.print("save to file : ");Serial.println(fileSave);
//     Serial.print("Read from a file : ");Serial.println(fileRead);


//     File file = SD.open(fileRead, FILE_READ);
//     if (!file)
//     {
//         Serial.println("Failed to open file for reading");
//         return;
//     }

//     // Seek to the last position
//     file.seek(lastPosition);
//     Serial.print("file last position : " );Serial.println (lastPosition);


//     // while (file.available() && lineCount < 10) 
//     while (file.available())
//     {
//         int bytesRead = file.readBytesUntil('\n', buffer, sizeof(buffer));
//         Serial.printf("no of bytes : %d\n",bytesRead);
//         Serial.print("last position : ");Serial.println(lastPosition);
//         buffer[bytesRead] = '\0'; // Null-terminate the buffer
//         Serial.println("data read form : " + String(fileRead) +" saved to : " + String(fileSave));
//         // if(totalLines==1 && dBot.sentEnergyMeterData(buffer))
//         // {
//         //     file.close();
//         //     deleteFromSd();
//         //     break;
//         // }
//         // else
//         //     break;

//         if (lineCount < noOfLinesToSend)
//         {
//             Serial.print("lineCount : ");Serial.println(lineCount);
//             appendDataTojson(buffer); //if not append and sent to server successfully
//             memset(buffer, 0, sizeof(buffer)); // Clear send buffer
//            // if(lineCount == noOfLinesToSend-1 || lineCount==totalLines-1) //cond to check if all data are packed as a json
//             if(lineCount == noOfLinesToSend-1) //cond to check if all data are packed as a json as per a buffer size of 4096
//             {
//                 if(dBot.wifiStatus && sendToServer()) //if data send to sever successfully change the file pointer
//                 {
//                     if(noOfLinesToSend < totalLines) //after sending a lines to sever (cond is redundant)
//                     {
//                         Serial.printf("making a linecount 0 and continue\n");
//                         totalLines=totalLines-(lineCount+1);
//                         noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                         lineCount=0;
//                         saveFilePosition(file.position(),fileRead);
//                         lastPosition = file.position();
//                         file.seek(lastPosition);
//                         Serial.print("continue lastPosition: ");Serial.println(lastPosition);
//                         continue;
//                     }

//                     if(lineCount == totalLines-1) // instead of this condition check file.available() to check a file EOF
//                     {
//                         Serial.printf("All lines are read form a file \n");
//                         lastPosition=0;
//                         file.close();
//                         if(deleteFromSd() && checkOtherFileisEmpty()) //file1 has to be deleted and file 2 is not empty
//                         {
//                             Serial.print("data is present in : ");Serial.println(fileSave);
//                             // fileRead=sdFile2;
//                             // fileSave=sdFile1;
//                             if(fileRead ==sdFile1)
//                             {
//                                 fileRead=sdFile2;
//                                 fileSave=sdFile1;
//                             }
//                             else if(fileRead==sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile2;
//                             }
//                             /***********************************/
//                             totalLines=readNumofline(lastPosition);
//                             Serial.print("totalLines in file "+ String(fileRead));Serial.println(totalLines);
//                             noOfLinesToSend=(((uint32_t)BUFFER_SIZE/lenOfOneJson) >= totalLines)?totalLines:(uint32_t)BUFFER_SIZE/lenOfOneJson;
//                             lineCount=0;
//                             saveFilePosition(0,fileRead);
//                             file= SD.open(fileRead, FILE_READ);
//                             lastPosition = 0;
//                             file.seek(lastPosition);
//                             Serial.print("At file continue, save to file : ");Serial.println(fileSave);
//                             Serial.print("At file continue, Read from a file : ");Serial.println(fileRead);
//                             continue;
//                         }
//                         else
//                         {
//                             Serial.println(" other file " + String(fileSave) + "is empty ");
                            
//                             if(fileRead ==sdFile1)
//                                 fileSave = sdFile1;
//                             else if(fileRead == sdFile2)
//                             {
//                                 fileRead=sdFile1;
//                                 fileSave=sdFile1;
//                                 // fileSave=sdFile2;
//                             }
//                         }

//                         Serial.print("At fileclose, save to file : ");Serial.println(fileSave);
//                         Serial.print("At close Read from a file : ");Serial.println(fileRead);
//                         saveFilePosition(0,fileRead);
//                         break;
//                     }

//                     lastPosition = file.position();
//                     file.seek(lastPosition);
//                     /** update the file pointer lastposition to a EEprom as well */
//                 }
//                 else
//                 {
//                     file.close();
//                     Serial.printf("can't able to post data \n");
//                     return;
//                 }
             
//             }
//         }
//         lineCount++;
//     }
    
//     // Save the current file position
//     // lastPosition = file.position();
//     Serial.print("file last after file read : " );Serial.println (lastPosition);
//     // Close the file
//     file.close();
//     tmrFlag=0;
// }
