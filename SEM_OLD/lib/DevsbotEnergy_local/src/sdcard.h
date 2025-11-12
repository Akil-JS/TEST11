#ifndef SDCARDRTC_H
#define SDCARDRTC_H

#include <SPI.h>
#include"DevsbotEnergyLocal.h"
#include "FS.h"
#include "SD.h"
#define BUFFER_SIZE 4096




class sdcard
{
    public:
    // File dataFile;

    // char* sdFilename = "/energylog.txt";
    // char* sdTempFile="/logtemp.txt";
   const String readFrom1 = "/energylog1.txt";
   const String readFrom2 = "/energylog2.txt";

    char* sdFile1 = "/energylog1.txt";
    char* sdFile2="/energylog2.txt";
    const char* delimiter = "\n"; // Newline as delimiter

    bool file1Insd=0;
    bool file2Insd=0;

    bool cardMountFail=0;

    bool tmrFlag=0;
    bool filePtrFlag=0;//if val is zero file1 ,if val is 1 file2
    char *fileSave=sdFile1; //by default 
    char *fileRead=sdFile1; // by default
    String engString="";
    uint32_t lenOfOneJson;
    uint32_t noOfLinesToSend;
    uint32_t lastPosition=0;
    void sdInit();
    bool saveToSd(String &saveTosd,SemaphoreHandle_t fileMutex);
    void readFromSd(SemaphoreHandle_t fileMutex);
    // int readNumofline(uint32_t readFrom);
    uint8_t appendDataTojson(char * tempBuff);
    bool deleteFromSd();
    bool sendToServer();
    bool checkOtherFileisEmpty();
    void saveFilePosition(uint32_t position,char *fileReadname);
    void readFilePosition();
    void findlenOfOneJson();

};

#endif
