#include <Arduino.h>
#include <KY040.h>
#include "radio.ino"
#include <EEPROM.h>

#define CLK_PIN 4
#define DT_PIN 25
#define SW_PIN 26

//EEPROM
#define EEPROM_SIZE 512
#define MAX_SAVABLE_PRESETS 10
#define PRESET_SIZE (sizeof(float) + 9)
#define EEPROM_PRESETS_START 0

KY040 g_rotaryEncoder(CLK_PIN, DT_PIN);
volatile int encoder_value = 0;
portMUX_TYPE mux = portMUX_INITIALIZER_UNLOCKED;


struct EEPromPreset {
  float freq;      // frekvenci
  char name[9];    //station name 
};


int getEepromAddress(int index) {
  return EEPROM_PRESETS_START + (index * PRESET_SIZE);
}

// loading data from EEPROM
//return value is station name and frequenci if not found 0.0 for freq and EMPTY for EMPTY name
EEPromPreset loadPresetFromEEPROM(int index) {
  EEPromPreset loadedPreset;
  int addr = getEepromAddress(index);
  
  if (addr + PRESET_SIZE > EEPROM_SIZE) {
      Serial.println("Chyba: Index predvoľby je mimo rozsah EEPROM.");
    
      loadedPreset.freq = 0.0;
      strcpy(loadedPreset.name, "EMPTY");
      return loadedPreset;
  }
  
  EEPROM.get(addr, loadedPreset);
  return loadedPreset;
}

// save to EEPROM
void savePresetToEEPROM(int index, float freq, const String& name) {
  if (index >= MAX_SAVABLE_PRESETS || index < 0) {
    Serial.println("Wrong index");
    return;
  }
  
  EEPromPreset newPreset;
  newPreset.freq = freq;
  
  name.toCharArray(newPreset.name, 9);
  
  int addr = getEepromAddress(index);
  
  EEPROM.put(addr, newPreset);
  EEPROM.commit(); 
}

int get_free_ERPOM_index(){
  for(int i =0; i<MAX_SAVABLE_PRESETS; i++){
      EEPromPreset result = loadPresetFromEEPROM(i);
      if((uint16_t)result.freq == radio.getFrequency()) return -2; // return found duplicit
      if (result.freq < 1.0) return i; // EMPTY index foud
  }

  return -1;// no free index found
}

void save_station(int real_position){
  int back_up_index = real_position % 10;
  if (back_up_index < 0) back_up_index =10 + back_up_index;
   int index = get_free_ERPOM_index(); // fro 0 to 9 
    if(index == -2) return; // not nessesary to save saved freq
    if(index < 0){
        index = back_up_index;
    }
  if (index >= 0 && index < MAX_SAVABLE_PRESETS) {
      String nameToSave = radio.getRdsStationName();
      float  desiredFrequency = radio.getFrequency();
      savePresetToEEPROM(index, desiredFrequency, nameToSave);
  }

   
}
// loading station and setting up frequenci
void tuneToEepromPreset(int index) {
    EEPromPreset preset = loadPresetFromEEPROM(index);
    Serial.print(preset.freq);
    if (preset.freq > 8000 && strcmp(preset.name, "EMPTY") != 0) {
        radio.setFrequency(preset.freq );
        delay(50);
    } else {

    }
}

void IRAM_ATTR encoderISR() {
  portENTER_CRITICAL_ISR(&mux);
  
  switch (g_rotaryEncoder.getRotation()) {
    case KY040::CLOCKWISE:
      encoder_value++;
      break;
    case KY040::COUNTERCLOCKWISE:
      encoder_value--;
      break;
    default:
      // Nic
      break;
  }
  
  portEXIT_CRITICAL_ISR(&mux);
}

void rotary_setup() {
  //pin inicialization with pullup rezistor
  pinMode(CLK_PIN, INPUT_PULLUP);
  pinMode(DT_PIN, INPUT_PULLUP);
  pinMode(SW_PIN, INPUT_PULLUP);
  
  attachInterrupt(digitalPinToInterrupt(CLK_PIN), encoderISR, CHANGE);
  attachInterrupt(digitalPinToInterrupt(DT_PIN), encoderISR, CHANGE);
}

int get_button() {
 static bool lastButtonState = HIGH;
  static unsigned long pressStartTime = 0;
  static bool longPressTriggered = false;
  
  bool currentState = digitalRead(SW_PIN);
  unsigned long currentTime = millis();
  

  if (currentState != lastButtonState) {
    delay(10); 
    currentState = digitalRead(SW_PIN);
  }
  
  // button press
  if (currentState == LOW && lastButtonState == HIGH) {
    pressStartTime = currentTime;
    longPressTriggered = false;
    lastButtonState = currentState;
  }
  
  // button relies
  if (currentState == HIGH && lastButtonState == LOW) {
    lastButtonState = currentState;
    
   
    if (!longPressTriggered) {
      return 1;  // Short press
    }
    
    longPressTriggered = false;
  }
  
  // Long press detection (po 1000ms)
  if (currentState == LOW && !longPressTriggered && 
      (currentTime - pressStartTime >= 1000)) {
    longPressTriggered = true;
    return 2;  // Long press
  }
  
  lastButtonState = currentState;
  return 0;  // no akcia
}
// getting value from KY040 
int rotary_value() {

  static int last_value = 0;
  int current_value;
  
  portENTER_CRITICAL(&mux);
  current_value = encoder_value;
  portEXIT_CRITICAL(&mux);

  if (current_value != last_value) {
    last_value = current_value;
  }
  return current_value;
  delay(10);
}
// function for automatic radio station seaking
void manualSeek(bool seekUp) {
  uint16_t startFreq = radio.getFrequency();  
  uint16_t currentFreq = startFreq;

  for (int i = 0; i < 100; i++) {
    if (seekUp) {
      currentFreq += 10;  // +100kHz 
      if (currentFreq > MAX_FREQ) currentFreq = MIN_FREQ;  
    } else {
      currentFreq -= 10;  // -100kHz 
      if (currentFreq < MIN_FREQ) currentFreq = MAX_FREQ;  
    }
    radio.setFrequency(currentFreq);
    delay( 200);  

    int rssi = radio.getRssi();
    if (rssi > 46 && abs((int)currentFreq - (int)startFreq) >= 10) {
      return;
    }
  }
  
  radio.setFrequency(startFreq);  
}
// mode menu
void menu(int option,int value, int prev_value){
  bool clock_vise = (value > prev_value);
  switch(option){
    case 0: {// volume
      int new_volume = radio.getVolume() + ((clock_vise)? 1:-1);
      radio.setVolume(new_volume);
    break; }
    case 1:{// freq
      int new_freq = radio.getFrequency() + ((clock_vise)? 10:-10);
      if (new_freq > MAX_FREQ) new_freq = MIN_FREQ;
      if(new_freq < MIN_FREQ) new_freq = MAX_FREQ;
      radio.setFrequency(new_freq);
    break;}
    case 2: { //seek new station
        manualSeek(clock_vise);
      break;
    break;}
    case 3: // choose station from saved EEprom

    break;
    case 4: // save to EEprom
    break;

  }
  
}