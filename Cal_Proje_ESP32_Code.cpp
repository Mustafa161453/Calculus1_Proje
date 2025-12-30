/*
 * MATH PROJECT - RECEIVER (ESP32)
 * Language: English
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

RF24 radio(4, 5); 
const int pinJoy = 34;      
const int pinJoyX = 35;    

const byte address[6] = "00001";
LiquidCrystal_I2C lcd(0x27, 16, 2); 

struct __attribute__((packed)) Packet {
  int16_t mode; 
  float x;      
  float result; 
};
Packet rxData;

String screenLines[5]; 
int totalLines = 0;    
int scrollIndex = 0;   
int scrollX = 0;       
int lastMode = -99; 
bool dataReceived = false;

void setup() {
  Serial.begin(115200);
  Wire.begin(21, 22);
  lcd.begin();
  lcd.backlight();
  
  lcd.setCursor(0,0); lcd.print("SYSTEM READY");
  delay(1000);

  if (radio.begin()) {
    Serial.println("NRF CONNECTED");
  } else {
    lcd.clear(); lcd.print("NRF ERROR!"); while(1);
  }
  
  radio.openReadingPipe(0, address);
  radio.setPALevel(RF24_PA_MIN);
  radio.startListening();
}

void loop() {
  if (radio.available()) {
    radio.read(&rxData, sizeof(rxData));
    dataReceived = true; 
    prepareScreenData();
  }

  if (!dataReceived) {
    lcd.setCursor(0, 0); lcd.print("Waiting for Data");
    lcd.setCursor(0, 1); lcd.print("No Connection...");
    delay(100);
    return; 
  }


  int joyVal = analogRead(pinJoy);   
  int joyValX = analogRead(pinJoyX); 
  
  
  if (joyVal < 1000) { // YUKARI
    if (scrollIndex > 0) {
      scrollIndex--;
      scrollX = 0; 
      displayScreen();
      delay(200);
    }
  }
  else if (joyVal > 3000) { 
    if (scrollIndex < totalLines - 2) { 
      scrollIndex++;
      scrollX = 0; 
      displayScreen();
      delay(200);
    }
  }

  int len1 = screenLines[scrollIndex].length();
  int len2 = 0;
  if(scrollIndex + 1 < totalLines) len2 = screenLines[scrollIndex+1].length();
  int maxLen = max(len1, len2);

 
  
  if (joyValX < 1000) { 
    if (scrollX < maxLen - 16) { 
       scrollX++;
       displayScreen();
       delay(100); 
    }
  }
  else if (joyValX > 3000) { 
    if (scrollX > 0) {
       scrollX--;
       displayScreen();
       delay(100);
    }
  }
  
  displayScreen();
  delay(50); 
}

void prepareScreenData() {
  if (rxData.mode != lastMode) {
    scrollIndex = 0;
    scrollX = 0; 
    lastMode = rxData.mode;
    lcd.clear();
  }

  switch (rxData.mode) {
    case 0: // LIMIT
      totalLines = 3; 
      screenLines[0] = "(x^2 +x - 2)/(x^2-x)   "; 
      screenLines[1] = "Lim x -> " + String(rxData.x, 1) + "   ";
      
      if (abs(rxData.x - 1.00) < 0.03) {
         screenLines[2] = "Ans: Undefined  ";
      } else {
      
        float pay = (rxData.x * rxData.x) + rxData.x - 2.0;
        float payda = (rxData.x * rxData.x) - rxData.x;
        float yerelSonuc = pay / payda;
        screenLines[2] = "Ans: " + String(yerelSonuc, 1);
      }
      screenLines[3] = ""; 
      break;

    case 1: // Derivation
      totalLines = 4;
      screenLines[0] = "f(x)=(x^2 + 1)(x^3 + 3)";
      screenLines[1] = "f'(x)= 5x^4 + 3x^2 +6x"; 
      screenLines[2] = "x:" + String(rxData.x, 1) + " Ans:" + String(rxData.result, 1);
      screenLines[3] = ""; 
      break;

    case 2: // FONKSIYON
      totalLines = 3;
      screenLines[0] = "f(x)= (22 - 2x)*(14 - 2x)*x"; 
      screenLines[1] = "x Value: " + String(rxData.x, 1);
      screenLines[2] = "Result: " + String(rxData.result, 1);
      screenLines[3] = "";
      break;
  }
}

void displayScreen() {
  lcd.setCursor(0, 0);
  printLineScrolled(screenLines[scrollIndex]);

  if (scrollIndex + 1 < totalLines) {
    lcd.setCursor(0, 1);
    printLineScrolled(screenLines[scrollIndex + 1]);
  } else {
    lcd.setCursor(0, 1);
    lcd.print("                ");
  }
}

void printLineScrolled(String text) {
  int len = text.length();
  
  if (len <= 16) {
    lcd.print(text);
    for(int i=len; i<16; i++) lcd.print(" ");
  } 
  else {
    if (scrollX < len) {
      String parca = text.substring(scrollX, min(scrollX + 16, len));
      lcd.print(parca);
      for(int i=parca.length(); i<16; i++) lcd.print(" ");
    } else {
      lcd.print("                ");
    }
  }
}