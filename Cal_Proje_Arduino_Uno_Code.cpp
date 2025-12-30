/*
 * MATH PROJECT - Transmitter (Arduino Uno)
 * Language: English
 */

#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

bool COMMON_ANODE = true; 


RF24 radio(9, 10);       // NRF24L01: CE -> 9, CSN -> 10
const int pinButton = 2; 
const int pinRed = 3;    
const int pinGreen = 4; 
const int pinBlue = 5;   
const int pinPot = A0;   


const byte address[6] = "00001";


struct __attribute__((packed)) Packet {
  int16_t mode; 
  float x;      
  float result; 
};
Packet data; 


int16_t currentMode = 0;       
int lastButtonState = HIGH; 


void setColor(int r, int g, int b);
void testLEDs();

void setup() {
  Serial.begin(115200); 
  
  pinMode(pinButton, INPUT_PULLUP);
  pinMode(pinRed, OUTPUT);
  pinMode(pinGreen, OUTPUT);
  pinMode(pinBlue, OUTPUT);

  Serial.println("Starting LED Test...");
  testLEDs(); 

  if (radio.begin()) {
    Serial.println("NRF Module SUCCESS (Transmitter)");
  } else {
    Serial.println("ERROR: NRF Module Not Found! Check cables.");
  }
  
  radio.openWritingPipe(address);
  radio.setPALevel(RF24_PA_MIN); 
  radio.stopListening();         
}

void loop() {
 
  int reading = digitalRead(pinButton);
  if (reading == LOW && lastButtonState == HIGH) {
    currentMode++;
    if (currentMode > 2) currentMode = 0; 
    delay(200); 
    Serial.print("Mode Changed: "); Serial.println(currentMode);
  }
  lastButtonState = reading;

  
  long total = 0;
  for(int i=0; i<10; i++) { 
    total += analogRead(pinPot);
    delay(2); 
  }
  int rawPot = total / 10; 

  int stepValue = map(rawPot, 0, 1023, 0, 100); 
  data.x = stepValue / 10.0; 
  data.mode = currentMode;

  // --- 3. MATEMATİKSEL MANTIK ---
  switch (currentMode) {
    
    // --- MODE 0: LIMIT ---
    case 0: //Limit
      
      if (abs(data.x - 1.00) < 0.03) { 
        setColor(255, 0, 0); 
      } else {
        setColor(255, 0, 0); 
        
        float pay = (data.x * data.x) + data.x - 2.0;
        float payda = (data.x * data.x) - data.x;
        data.result = pay / payda;
        
        // Sonuç 3'e çok yakınsa (Limit bulunduysa) MAVİ yak
        if (abs(data.result - 3.0) < 0.1) setColor(0, 0, 255);
      }
      break;

    // --- MODE 1: (Derivative) ---
    case 1: 
      setColor(0, 0, 255); // Mavi Tema
      // f(x) = x^3 + 3x^2 + 10 -> f'(x) = 3x^2 + 6x
      data.result = (5 * data.x * data.x*data.x*data.x) + (3 * data.x*data.x) + 6*data.x; 
      break;

    
    case 2: { //Fonction
      setColor(0, 255, 0);
      
      // f(x) = (14-2x)*(22-2x)*x
      float height = data.x;
      float en = 14 - (data.x * 2);
      float boy = 22 - (data.x * 2);
      
      
      if (en < 0 || boy < 0) {
         data.result = 0; 
         setColor(255, 0, 0); 
      } else {
         data.result = height * en * boy;
      }
    } break; 
  }

  
  bool report = radio.write(&data, sizeof(data));
  
  
  Serial.print("Mod: "); Serial.print(currentMode);
  Serial.print(" | X: "); Serial.print(data.x); 
  if(report) Serial.println(" -> Send: OK");
  else Serial.println(" -> Send: FAILED");
  
  delay(50); 
}


void setColor(int r, int g, int b) {
  if (COMMON_ANODE == true) { 
    digitalWrite(pinRed,   r > 0 ? LOW : HIGH);
    digitalWrite(pinGreen, g > 0 ? LOW : HIGH);
    digitalWrite(pinBlue,  b > 0 ? LOW : HIGH);
  } else {
    digitalWrite(pinRed,   r > 0 ? HIGH : LOW);
    digitalWrite(pinGreen, g > 0 ? HIGH : LOW);
    digitalWrite(pinBlue,  b > 0 ? HIGH : LOW);
  }
}

void testLEDs() {
  setColor(255, 0, 0); delay(500); 
  setColor(0, 255, 0); delay(500); 
  setColor(0, 0, 255); delay(500); 
  setColor(0, 0, 0);   
}