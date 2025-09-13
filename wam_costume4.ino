#include <Wire.h>
#include <Adafruit_NeoPixel.h>
#include "Adafruit_MPR121.h"
#include "WS2812_Definitions.h"


#define lcd_address 0x2c

#define lcd_cmd_cursor_off 0x54
#define lcd_cmd_clear_display 0x58
#define lcd_send_cursor 0x47

#define OUCH_PIN 4

// temporary, 1 mole with 3 leds on pin 9
#define PIN_MOLE0 5
#define PIN_MOLE1 6
#define PIN_MOLE2 7
#define PIN_MOLE3 8
#define PIN_MOLE4 9
#define LED_COUNT 3

// Default address for MPR121 is 0x5A, if tied to 3.3V its 0x5B
// If tied to SDA its 0x5C and if SCL then 0x5D
#define cap_address 0x5A

// maximum number of moles supported
#define maxMoles 5
#define maxStay 17

// Create an instance of the Adafruit_NeoPixel class called "leds".
Adafruit_NeoPixel led_mole0 = Adafruit_NeoPixel(LED_COUNT, PIN_MOLE0, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel led_mole1 = Adafruit_NeoPixel(LED_COUNT, PIN_MOLE1, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel led_mole2 = Adafruit_NeoPixel(LED_COUNT, PIN_MOLE2, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel led_mole3 = Adafruit_NeoPixel(LED_COUNT, PIN_MOLE3, NEO_GRB + NEO_KHZ800);
Adafruit_NeoPixel led_mole4 = Adafruit_NeoPixel(LED_COUNT, PIN_MOLE4, NEO_GRB + NEO_KHZ800);

// You can have up to 4 on one i2c bus but one is enough for testing!
Adafruit_MPR121 cap = Adafruit_MPR121();

// Keeps track of the last pins touched
// so we know when buttons are 'released'
uint16_t lasttouched = 0;
uint16_t currtouched = 0;

// this code will just be single threaded with no 
// timers, so we'll need some counters to determine
// how often to do certain actions
uint16_t moveMole = 0;
uint16_t molePos = 0;

uint16_t score = 0;

void lcd_send_pos (int col, int row) {
  Wire.beginTransmission(lcd_address); 
  Wire.write(0xFE);
  Wire.write(lcd_send_cursor); 
  Wire.write(col); // col
  Wire.write(row); // row
  Wire.endTransmission();     // stop transmitting
  
}

void lcd_write_text (char * text_to_write) {
  Wire.beginTransmission(lcd_address); 
  Wire.write(text_to_write); 
  Wire.endTransmission();    
 
}

void lcd_send_cmd (char cmd) {
  Wire.beginTransmission(lcd_address); 
  Wire.write(0xFE);
  Wire.write(cmd); 
  Wire.endTransmission();
}


void setup() {

  digitalWrite(OUCH_PIN, HIGH);
  pinMode(OUCH_PIN, OUTPUT);      // sets the digital pin as output



  led_mole0.begin();  // Call this to start up the LED strip.
  led_mole1.begin();  // Call this to start up the LED strip.
  led_mole2.begin();  // Call this to start up the LED strip.
  led_mole3.begin();  // Call this to start up the LED strip.
  led_mole4.begin();  // Call this to start up the LED strip.

  randomSeed(analogRead(0));
  
  while (!Serial);        // needed to keep leonardo/micro from starting too fast!

  Serial.begin(9600);
  Serial.println("Adafruit MPR121 Capacitive Touch sensor test"); 
    
  if (!cap.begin(cap_address)) {
    Serial.println("MPR121 not found, check wiring?");
    while (1);
  }
  Serial.println("MPR121 found!");
  cap.writeRegister(MPR121_ECR, 0x00);  // start with first 5 bits of baseline tracking
  cap.writeRegister(MPR121_CONFIG1, 0x28); // default, 16uA charge current
  cap.writeRegister(MPR121_CONFIG2, 0x40); // 0.5uS encoding, 1ms period
  cap.writeRegister(MPR121_FDLR, 0x4);
  cap.writeRegister(MPR121_FDLF, 0x4);

  cap.setThreshholds(9, 5);

  cap.writeRegister(MPR121_ECR, 0x8F);  // start with first 5 bits of baseline tracking


  lcd_send_cmd (lcd_cmd_clear_display);
  lcd_send_cmd (lcd_cmd_cursor_off);

  lcd_send_pos (1, 1);

  set_mole_color(led_mole0, BLUE);
  set_mole_color(led_mole1, BLUE);
  set_mole_color(led_mole2, BLUE);
  set_mole_color(led_mole3, BLUE);
  set_mole_color(led_mole4, BLUE);
  
  
  lcd_write_text ("READY");
  delay (1000);
  lcd_send_pos (1, 1);
  lcd_write_text ("SET  ");
  delay (1000);
  lcd_send_pos (1, 1);
  lcd_write_text ("GO   ");

  
}



void loop() {
  if (moveMole == 0) 
    {
      molePos = random(maxMoles);      
      moveMole = random(maxStay) + 3;
      Serial.print (molePos); Serial.println ("  mole moved");
      set_mole_color(led_mole0, BLACK);
      set_mole_color(led_mole1, BLACK);
      set_mole_color(led_mole2, BLACK);
      set_mole_color(led_mole3, BLACK);
      set_mole_color(led_mole4, BLACK);
      set_single_mole_color (molePos, GREEN);
    }
   else
    { 
      moveMole--;
    }    
  
  // Get the currently touched pads
  currtouched = cap.touched();
  
  for (uint8_t i=0; i<maxMoles; i++) {
    // it if *is* touched and *wasnt* touched before, alert!
    if ((currtouched & _BV(i)) && !(lasttouched & _BV(i)) ) {
      Serial.print(i); Serial.println(" touched");
      if (i == molePos)
       {
        Serial.println (" Mole touched");
        set_single_mole_color (molePos, RED);
          digitalWrite(OUCH_PIN, LOW);
          delay(50);
          digitalWrite(OUCH_PIN, HIGH);

       } else if (i <= maxMoles) {
        Serial.println (" Mole missed");
        set_single_mole_color (i, YELLOW);
        // don't move the mole for a bit on a move
        delay (100);
       }
    }
    // if it *was* touched and now *isnt*, alert!
    if (!(currtouched & _BV(i)) && (lasttouched & _BV(i)) ) {
      Serial.print(i); Serial.println(" released");      
      set_single_mole_color (i, BLACK);
    }
  }

  // reset our state
  lasttouched = currtouched;

  
  // put a delay so it isn't overwhelming
  delay(50);
}


// debug info for cap touch sensor, normally not called
void cap_debug () {

    // debugging info, what
  Serial.print("\t\t\t\t\t\t\t\t\t\t\t\t\t 0x"); Serial.println(cap.touched(), HEX);
  Serial.print("Filt: ");
  for (uint8_t i=0; i<12; i++) {
    Serial.print(cap.filteredData(i)); Serial.print("\t");
  }
  Serial.println();
  Serial.print("Base: ");
  for (uint8_t i=0; i<12; i++) {
    Serial.print(cap.baselineData(i)); Serial.print("\t");
  }
  Serial.println();

}


void set_mole_color (class Adafruit_NeoPixel & led_mole, uint32_t color)
{
   for (int i=0; i < LED_COUNT; i++)
   {
     led_mole.setPixelColor(i,color);
   } 
   led_mole.show();
  
}


void set_single_mole_color (uint16_t mole, uint32_t color)
{
      switch (mole) {
       case 0:
        set_mole_color(led_mole0, color);
       break;
       case 1:
        set_mole_color(led_mole1, color);
       break;
       case 2:
        set_mole_color(led_mole2, color);
       break;
       case 3:
        set_mole_color(led_mole3, color);
       break;
       case 4:
        set_mole_color(led_mole4, color);
       break;
      }
  
  
}


