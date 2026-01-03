#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <RDA5807.h>
#include "radio.ino"

#include "menu.h"

// SPI pins for OLED 
#define OLED_MOSI   23
#define OLED_MISO   19  //NOT USED
#define OLED_SCLK   18
#define OLED_CS     5
#define OLED_DC     27  
#define OLED_RESET  17   
#define WATCH_DOG_TIME 250


int mode =0;

 String info() {
      String menu_mode = "Volume ";
      switch(mode){
        case 0: // volume
          menu_mode = "Volume ";
        break; 
        case 1:// freq
          menu_mode = "Frequency ";
        break;
        case 2:// outomatic station 
            menu_mode = " Automatic Station ";
        break;
        case 3: // choose station from saved EEprom
          menu_mode = "Saved Stations";
        break;
        case 4: // save to EEprom
            menu_mode = " Save Station ";
        break;
      
    }
    return menu_mode;
 }


Adafruit_SSD1306 display(128, 64, OLED_MOSI, OLED_SCLK, OLED_DC, OLED_RESET, OLED_CS);


unsigned long lastDisplayUpdate = 0;
const unsigned long DISPLAY_UPDATE_INTERVAL = 1000; 

void setup() {
  Serial.begin(115200);
  delay(2000);
  EEPROM.begin(EEPROM_SIZE);


  SPI.begin(OLED_SCLK, OLED_MISO, OLED_MOSI, OLED_CS);

  if(!display.begin(SSD1306_SWITCHCAPVCC)) {
    for(;;);
  }
  rotary_setup();
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 0);
  display.println("FM Radio RDS");
  display.println("PU2CLR Library");
  display.println("Wemos D1 R32");
  display.println("SPI OLED");
  display.display();
  delay(2000);
  
  //radio inicialization in Khz
  float startFrequency = 9660; 
  initRadio(startFrequency);
  
  
}

// function for display 
void updateDisplayInfo(int rotary_scroll ) {
  int scroll = rotary_scroll % 10;
  if (scroll < 0) scroll =10 + scroll;
  display.clearDisplay();
  display.setTextSize(1);
  display.setCursor(0, 0);
  display.print(info());
 if(mode!=3){ 
      display.setTextSize(2);
      display.setCursor(0, 10);
      display.print(getCleanFrequency());
      
      // station name
      display.setTextSize(1);
      display.setCursor(0, 30);
      display.print("Stanica: ");
      
      display.setTextSize(1);
      display.setCursor(0, 50);
      String stationName = getCleanStationName();
      
      if (stationName.length() > 16) {
        display.print(stationName.substring(0, 16));
      } else {
        display.print(stationName);
      }
      
      //  RSSI
      display.setCursor(50, 45);
      display.print("S:");
      display.print(radio.getRssi());
      
      //Volume
      display.setCursor(85, 45);
      display.print("V:");
      display.print(radio.getVolume());
      
      // RDS 
      if (radio.getRdsReady()) {
        display.setCursor(110, 0);
        display.setTextSize(1);
        display.print("RDS");
      }
  }
else {

  
  display.setTextSize(1);
  
  int stations_per_page = 5;
  
  
  int page = scroll / stations_per_page; 
  int offset = page * stations_per_page;  // 0 or 5
  
  // actual page
  for (int i = 0; i < stations_per_page; i++) {
    int slotIndex = offset + i;
    if (slotIndex >= MAX_SAVABLE_PRESETS) break;  
    
    EEPromPreset preset = loadPresetFromEEPROM(slotIndex);
    int yPos = 10 + (i * 11);
    
    // current 
    if (slotIndex == scroll) {
      display.fillRect(0, yPos - 1, 128, 10, SSD1306_WHITE);
      display.setTextColor(SSD1306_BLACK);
    } else {
      display.setTextColor(SSD1306_WHITE);
    }
 
    display.setCursor(2, yPos);
    display.print(slotIndex);
    display.print(".");
    
    // freqeunci
    display.setCursor(15, yPos);
    if (preset.freq > 0 && strcmp(preset.name, "EMPTY") != 0) {
      display.print(preset.freq, 1);
      
      //Name
      display.setCursor(55, yPos);
      String name = String(preset.name);
      if (name.length() > 8) name = name.substring(0, 8);
      display.print(name);
    } else {
      display.print("<empty>");
    }
    
    display.setTextColor(SSD1306_WHITE);
  }
  
}
  
  display.display();
}

int prev_value = 0;
int prev_button = 0;
int watch_dog=0;

void loop() {

  int current_value = rotary_value();
  if (current_value != prev_value) {
    watch_dog =0;
    Serial.print("Encoder: ");
    Serial.println(current_value);
    menu(mode,current_value,prev_value);
    prev_value = current_value;
  }
  
  // read button mode
  int button_pressed = get_button();
  
  if (button_pressed == 1 && !prev_button) {// press
  
    mode = (mode+1)%5;
    prev_value = 0;
    prev_button = 1;
    watch_dog =0;
    
  } 
  else if (button_pressed == 2 && !prev_button){ // long press
  
    save_station(current_value);
    watch_dog =0;
  }
  else if (!button_pressed) { // no press
    prev_button = 0;
  }

  int btn_action = current_value % 10;
  if (btn_action < 0) btn_action = 10 + btn_action;

  if (mode == 4){
     tuneToEepromPreset(btn_action );
     mode = 0;
  }

  if (millis() - lastDisplayUpdate > DISPLAY_UPDATE_INTERVAL) {
    updateDisplayInfo(prev_value);
    lastDisplayUpdate = millis();
    
    static unsigned long lastSerialInfo = 0;
    if (millis() - lastSerialInfo > 10000) {
       infoRadio();
      lastSerialInfo = millis();
    }
  }
  
  delay(50);
  if(watch_dog == WATCH_DOG_TIME) {
    mode = 0;
    watch_dog = 0;
    }

  watch_dog++;
  
}