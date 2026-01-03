#ifndef radio_ino
#define radio_ino

#include <Arduino.h>
#include <Wire.h>
#include <RDA5807.h> //
#include <EEPROM.h> 
#define D_VOLUME 10
#define MIN_FREQ 7600
#define MAX_FREQ 10800
float desiredFrequency = 0.0;
String desiredStationName = "---";
String currentStationName = "---";
bool rdsAvailable = false;
RDA5807 radio;



void setRadio(float Freq, String newName) {
  if (Freq < MIN_FREQ) Freq = MIN_FREQ;
  if (Freq > MAX_FREQ) Freq = MAX_FREQ;

  
  radio.setFrequency(Freq);

  desiredFrequency = Freq;
  desiredStationName = newName;
      
  currentStationName = "---";
  rdsAvailable = false;
  delay(100);
}


/// Setup a FM only radio configuration
void initRadio(float radioFreq) {

    static bool wireInit = false;
    if (!wireInit) {
        Wire.begin(21, 22); // SDA=GPIO 21, SCL=GPIO 22
        wireInit = true;
    }

    radio.setup();
    radio.setBand(0);
    setRadio(9490, "Neznáma"); 
        
    radio.setFmDeemphasis(1);
    radio.setSpace(0);
    
    radio.setVolume(D_VOLUME);
    radio.setMute(false);

    radio.setRDS(true);
    radio.setRdsFifo(true);

}


/// show the current chip data every 3 seconds.
String infoRadio() {
    String result = "";

    result += String(desiredFrequency, 1);
    result += " MHz - ";

    if (radio.getRdsReady()) {
    rdsAvailable = true;

    char* rdsNamePtr = radio.getRdsStationName();

    if (rdsNamePtr != nullptr && rdsNamePtr[0] != '\0') {

    char safeName[9]; 
    memcpy(safeName, rdsNamePtr, 8);
    safeName[8] = '\0';

    currentStationName = String(safeName);
    currentStationName.trim();
    rdsAvailable = true;

    result += currentStationName;
    }
    else {
    result += desiredStationName; // stored name
    }
    } else {
            result += desiredStationName;
        }

    return result;
}


void setRadioFrequency(float newFreq) {
    setRadio(newFreq, "FM " + String(newFreq, 1));
}


// get current  station name
String getCleanStationName() {
  if (rdsAvailable && currentStationName != "---" && currentStationName.length() > 0) {
      return currentStationName;
 }
    else {
        return desiredStationName;
    }
}

// function for cuttrent frequency
String getCleanFrequency() {
    desiredFrequency = radio.getFrequency(); 
    return String(desiredFrequency/100, 1) + " MHz";
}

#endif // radio_ino