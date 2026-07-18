/********************************************************************************************************
LW7DST 21/07/2023
*********************************************************************************************************/

//Libraries
#include <Wire.h>                 
#include <Rotary.h>               
#include <si5351.h>               
#include <SPI.h> 
#include <Adafruit_GFX.h>        
#include <Adafruit_SH1106.h>    

#define OLED_RESET 4         
#define  IF  -2000 // 2001 
#define FREQ_INIT  0   
#define S_GAIN     101 // 90 //303       
#define S_GAIN2    101 //303
#define XT_CAL_F  0 //  32800    
#define tunestep   A0        
#define adc        A7  
#define adc2       A6  
//------------------------------------------------------------------------------------------------------------

Rotary  r = Rotary(2, 3);
Adafruit_SH1106 display(OLED_RESET);
Si5351  si5351;

unsigned long freq = FREQ_INIT;
unsigned long freqold, fstep;
long  interfreq = IF;
long cal = XT_CAL_F;
unsigned int smval;
byte encoder = 1;
byte stp, n = 1;
byte count, x, xo;
bool sts = 0;
unsigned int period = 100;   
unsigned long time_now = 0;  
unsigned long long pll_freq = 60000000000ULL; //90000000000ULL;
ISR(PCINT2_vect) {
  char  result = r.process();
  if (result == DIR_CW) set_frequency(1);
  else if  (result == DIR_CCW) set_frequency(-1);
}

void set_frequency(short dir)  {
  if (encoder == 1) {                         
    if  (dir == 1) freq = freq + fstep;
    if (freq >= 15050000) freq = 15050000; 
    if (dir == -1) freq = freq - fstep;
    if (fstep == 1000000 && freq <= 1000000)  freq = 1000000;
    else if (freq < 3534000) freq = 3534000; 
    }
 }


void  setup() {
  Wire.begin();
  display.begin(SH1106_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.setTextColor(WHITE);
  display.display();

  pinMode(2, INPUT_PULLUP);
  pinMode(3, INPUT_PULLUP);
  pinMode(A1, INPUT_PULLUP); // banda 20m
  pinMode(A2, INPUT_PULLUP); // banda 40m
  pinMode(A3, INPUT_PULLUP); // banda 60m
  pinMode(tunestep,  INPUT_PULLUP);


  startup_text();

  si5351.init(SI5351_CRYSTAL_LOAD_8PF,  0, cal);
  si5351.output_enable(SI5351_CLK0, 1);                  
  si5351.output_enable(SI5351_CLK1, 0);
  si5351.output_enable(SI5351_CLK2,  0);
  si5351.drive_strength(SI5351_CLK0, SI5351_DRIVE_8MA);  
 

  

  PCICR |= (1 << PCIE2);
  PCMSK2 |= (1 << PCINT18)  | (1 << PCINT19);
  sei();
  
  stp = 2;
  setstep();
  layout();
  displayfreq();


}

void loop() {
  if (freqold != freq) {
    time_now  = millis();
    tunegen();
    freqold = freq;
  }

  if (xo != x) {
    time_now = millis();
    xo = x;
  }

  if (digitalRead(tunestep)  == LOW) {
    time_now = (millis() + 300);
    setstep();
    delay(300);
  }

  if ((time_now + period) > millis()) {
    displayfreq();
    layout();
  }
////////////////////////////////////////////////////////////////////////

  if (digitalRead(A1) == LOW) {
  if (encoder == 1) {                         
     if (freq >= 3900000) freq = 3900000; 
     if (fstep == 1000000 && freq <= 1000000)  freq = 1000000;
    else if (freq < 3535000) freq = 3535000; 
    }
 }
   
 if (digitalRead(A2) == LOW ) {
  
  if (encoder == 1) {   

     if (freq >= 7900000) freq = 7900000; 
     
     if (fstep == 1000000 && freq <= 1000000)  freq = 1000000;
    else if (freq < 6800000) freq = 6800000; 
    }
 }
  
  if (digitalRead(A3) == LOW) {
    if (encoder == 1) {                         
      if (freq >= 14900000) freq = 14900000; 
     if (fstep == 1000000 && freq <= 1000000)  freq = 1000000;
    else if (freq < 13500000) freq = 13500000; 
    }
 }

///////////////////////////////////////////////////////////////////////
 
  sgnalread();
}


void tunegen() {
  si5351.set_freq_manual((freq + (interfreq  * 1000ULL)) * 100ULL, pll_freq, SI5351_CLK0);
}

void displayfreq() {
  unsigned int m = freq / 1000000;
  unsigned int k = (freq % 1000000) / 1000;
  unsigned int h = (freq % 1000) / 1;

  display.clearDisplay();
  display.setTextSize(2);

  char buffer[15] = "";
  if (m < 1) {
    display.setCursor(41, 1); sprintf(buffer,  "%003d.%003d", k, h);
  }
  else if (m < 100) {
    display.setCursor(5,  1); sprintf(buffer, "%2d.%003d.%003d", m, k, h);
  }
  else if (m >= 100)  {
    unsigned int h = (freq % 1000) / 10;
    display.setCursor(5, 1); sprintf(buffer,  "%2d.%003d.%02d", m, k, h);
  }
  display.print(buffer);
}

void  setstep() {
  switch (stp) {
    case 1:
      stp = 2;
      fstep  = 1;
      break;
    case 2:
      stp = 3;
      fstep = 10;
      break;
    case 3:
      stp = 4;
      fstep = 100;
      break;
    case 4:
      stp = 5;
      fstep = 1000;
      break;
    case 5:
      stp = 6;
      fstep = 5000;
      break;
    case 6:
      stp  = 7;
      fstep = 10000;
      break;
    case 7:
      stp = 8;
      fstep = 100000;
      break;
    case 8:
      stp = 1;
      fstep = 1000000;
      break;
  }
}



void layout() {
  display.setTextColor(WHITE);
  display.drawLine(0, 20, 105, 20, WHITE);
  display.drawLine(0, 47, 127, 47,  WHITE);
  display.setTextSize(1);
  display.setCursor(2, 25);
  display.print("STEP:");
  if (stp == 2) display.print("1Hz");  if (stp == 3) display.print("10Hz"); if (stp == 4) display.print("100hz");
  if (stp == 5) display.print("1Khz"); if (stp == 6) display.print("5Khz"); if  (stp == 7) display.print("10khz");
  if (stp == 8) display.print("100khz"); if  (stp == 1) display.print("1Mhz");
  display.setTextSize(1);
  display.setCursor(65, 25);
  display.print(" BAND:");
  if (freq >= 3635000 && freq <= 3800000) display.print("80M");
  if (freq >= 7000000 && freq <= 7300000) display.print("40M");
  if (freq >= 14000000 && freq <= 14350000) display.print("20M");
  display.setTextSize(1);
  display.setCursor(2, 49);
  display.print("LW7DST CAHUANE FR300  VFO 2023 ARGENTINA");
  display.setTextSize(1);
  display.setCursor(110, 17);
  display.print("MHz");
  drawbargraph();
  display.display();
}

void sgnalread() {


  if (analogRead(adc2) < 90) {
     smval = analogRead(adc); x = map(smval, 0, S_GAIN, 1, 15); if (x > 14) x = 14;
    
  } else {
    smval = analogRead(adc2); x = map(smval, 0, S_GAIN2, 1, 15); if (x > 14) x = 14;
   
  }

}


void drawbargraph() {
  
  display.setTextSize(1);



display.setCursor(2, 37); display.print("S-METER:");
   switch (x) {
    case 14: display.setCursor(110, 35); display.print("+30"); display.fillRect(110, 43, 2, 1, WHITE); display.fillRect(111, 43, 2, 1, WHITE); display.fillRect(112, 43, 2, 1, WHITE); 
    display.fillRect(112, 43, 2, 1, WHITE); display.fillRect(113, 43, 2, 1, WHITE);display.fillRect(114, 43, 2, 1, WHITE);display.fillRect(115, 43, 2, 1, WHITE);
    display.fillRect(116, 43, 2, 1, WHITE);display.fillRect(117, 43, 2, 1, WHITE);display.fillRect(118, 43, 2, 1, WHITE);display.fillRect(119, 43, 2, 1, WHITE); 
    display.fillRect(120, 43, 2, 1, WHITE);display.fillRect(121, 43, 2, 1, WHITE);display.fillRect(122, 43, 2, 1, WHITE);display.fillRect(123, 43, 2, 1, WHITE);
    display.fillRect(124, 43, 2, 1, WHITE);display.fillRect(125, 43, 2, 1, WHITE);
    case  13: display.fillRect(105, 35, 2, 9, WHITE);
    case 12: display.fillRect(100, 35, 2, 9, WHITE);
    case 11: display.fillRect(95, 35, 2, 9, WHITE);
    case 10: display.fillRect(90, 35, 2, 9, WHITE);
    case 9: display.fillRect(85, 36, 2, 8, WHITE);
    case 8: display.fillRect(80, 37, 2, 7, WHITE);
    case  7: display.fillRect(75, 38, 2, 6, WHITE);
    case 6: display.fillRect(70, 39, 2, 5, WHITE);
    case 5: display.fillRect(65, 40, 2, 4, WHITE);
    case  4: display.fillRect(60, 41, 2, 3, WHITE);
    case 3: display.fillRect(55, 42, 2, 2, WHITE);
    case 2: display.fillRect(50, 43, 2, 1, WHITE);
    case 1: display.fillRect(4, 43, 2, 0, WHITE);
     }
}

 void startup_text() {
   display.setTextSize(1);
   display.setCursor(4, 5);
   display.print("21/07/2023");
   display.setCursor(4,  20);
   display.print("DDS");
   display.setCursor(4, 35);
   display.print("Cahuane FR300 VFO");
   display.setCursor(4, 50);
   display.print(">>LW7DST<<");
   display.display();
   delay(4000);
   display.clearDisplay();
 } 

