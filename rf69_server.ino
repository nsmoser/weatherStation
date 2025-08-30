// rf69_server.pde
// -*- mode: C++ -*-
// Example sketch showing how to create a simple messageing server
// with the RH_RF69 class. RH_RF69 class does not provide for addressing or
// reliability, so you should only use RH_RF69  if you do not need the higher
// level messaging abilities.
// It is designed to work with the other example rf69_client
// Demonstrates the use of AES encryption, setting the frequency and modem
// configuration.
// Tested on Moteino with RFM69 http://lowpowerlab.com/moteino/
// Tested on miniWireless with RFM69 www.anarduino.com/miniwireless
// Tested on Teensy 3.1 with RF69 on PJRC breakout board

#include <SPI.h>
#include <RH_RF69.h>
#include <RHSoftwareSPI.h>
#include "Adafruit_GFX.h"
#include "Adafruit_ILI9341.h"
#include "TouchScreen.h"
#include <SdFat.h>
#include <Adafruit_SPIFlash.h>
#include <Adafruit_ImageReader.h> 

#define RFM69_CS 9
#define RFM69_INT 21
#define RFM69_RST 14
#define RFM69_MISO 12
#define RFM69_MOSI 11
#define RFM69_SCK 10
#define USE_SD_CARD

#define TFT_CS 17
#define TFT_DC 6
#define TFT_BL 1
#define TFT_RST
#define SD_CS 2

#define YP A1
#define XM A0
#define YM 7
#define XP 8

// Singleton instance of the radio driver
RHSoftwareSPI spi;
RH_RF69 rf69(RFM69_CS,RFM69_INT,spi);

//sdcard setup
SdFat SD;
Adafruit_ImageReader reader(SD);

// If using the breakout, change pins as desired
Adafruit_ILI9341 tft(TFT_CS, TFT_DC); //TFT_MOSI, TFT_CLK, TFT_RST, TFT_MISO
Adafruit_Image img;
int32_t width = 0,height = 0;

//setup touchscreen
TouchScreen ts = TouchScreen(XP, YP, XM, YM, 280);

int xpos = 0;
int ypos = 0;
int rawxmin = 180;
int rawxmax = 880;
int rawymin = 100;
int rawymax = 900;

void setup() 
{
  spi.setPins(RFM69_MISO,RFM69_MOSI,RFM69_SCK);
  pinMode(RFM69_RST,OUTPUT);
  digitalWrite(RFM69_RST,LOW);
  Serial.begin(9600);
  digitalWrite(RFM69_RST,HIGH);
  delay(10);
  digitalWrite(RFM69_RST,LOW);
  delay(10);
  pinMode(TFT_BL,OUTPUT);
  for (int i = 0; i<256; i++){
    analogWrite(TFT_BL, i);
    delay(10);
  }
  //while (!Serial) 
    ;
  if (!rf69.init())
    Serial.println("init failed");
  // Defaults after init are 434.0MHz, modulation GFSK_Rb250Fd250, +13dbM (for low power module)
  // No encryption
  if (!rf69.setFrequency(916.0))
    Serial.println("setFrequency failed");

  // If you are using a high power RF69 eg RFM69HW, you *must* set a Tx power with the
  // ishighpowermodule flag set like this:
  rf69.setTxPower(20, true);

  // The encryption key has to be the same as the one in the client
  uint8_t key[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  rf69.setEncryptionKey(key);
  
#if 0
  // For compat with RFM69 Struct_send
  rf69.setModemConfig(RH_RF69::GFSK_Rb250Fd250);
  rf69.setPreambleLength(3);
  uint8_t syncwords[] = { 0x2d, 0x64 };
  rf69.setSyncWords(syncwords, sizeof(syncwords));
  rf69.setEncryptionKey((uint8_t*)"thisIsEncryptKey");
#endif

  ImageReturnCode stat;
  tft.begin();
  tft.fillScreen(ILI9341_BLACK);
  if(!SD.begin(SD_CS, SD_SCK_MHZ(25))){
    tft.println("SD Fail");
    while(1){
      Serial.println(F("Failed startup of SD"));
      delay(5000);
     }
  }
  stat = reader.drawBMP("/snowflake2_test.bmp", tft, 0, 0);
  reader.printStatus(stat);
  tft.fillRect(0,240,240,320,ILI9341_BLACK);
  tft.setCursor(0,240);
  tft.setTextColor(ILI9341_GREEN); tft.setTextSize(2);
  tft.println("Temperature: ");
  tft.println("Pressure: ");
  tft.println("Humidity: ");
  tft.println("VOC: ");
}

int BLIntensity = 100;
int dataValue;
int lowBattPings;
float temperature=0,humidity=0,pressure=0,VOC=0;
bool nodePower = true, prevNodePower = true;
void loop()
{
  if (rf69.available())
  {
    // Should be a message for us now   
    uint8_t buf[RH_RF69_MAX_MESSAGE_LEN];
    uint8_t len = sizeof(dataValue);
    if (rf69.recv((uint8_t *)&dataValue, &len))
    {
      while (1){
        if(dataValue < 2000000){
          nodePower = true;
          temperature = (dataValue - 1000000)/100.0;
          tft.fillRect(150,240,240,256,ILI9341_BLACK);
          tft.setCursor(150,240);
          tft.print(temperature);
          break;
        }
        if(dataValue < 3000000){
          nodePower = true;
          pressure = (dataValue - 2000000);
          tft.fillRect(110,256,240,272,ILI9341_BLACK);
          tft.setCursor(110,256);
          tft.print(pressure);
          break;
        }
        if(dataValue < 4000000){
          nodePower = true;
          humidity = (dataValue - 3000000)/100.0;
          tft.fillRect(110,272,240,288,ILI9341_BLACK);
          tft.setCursor(110,272);
          tft.print(humidity);
          break;
        }
        if(dataValue < 5000000){
          nodePower = true;
          VOC = (dataValue - 4000000);
          tft.fillRect(50,288,240,304,ILI9341_BLACK);
          tft.setCursor(60,288);
          tft.print(VOC);
          break;
        }
        if(dataValue == 9999999){
          nodePower = false;
          lowBattPings++;
          tft.fillRect(0,288,240,304,ILI9341_BLACK);
          tft.setCursor(0,288);
          tft.print(lowBattPings);
          break;
        }
      }
      uint8_t data[] = "received";
      rf69.send(data, sizeof(data));
      rf69.waitPacketSent();
      Serial.println("Sent a reply");
    }
    else
    {
      Serial.println("recv failed");
    }
    if(nodePower != prevNodePower){
      if(nodePower && !prevNodePower){
        tft.fillRect(0,240,240,320,ILI9341_BLACK);
        tft.setCursor(0,240);
        tft.println("Temperature: ");
        tft.println("Pressure: ");
        tft.println("Humidity: ");
        tft.println("VOC: ");
        lowBattPings=0;
      }
      if(!nodePower && prevNodePower){
        tft.fillRect(0,240,240,320,ILI9341_BLACK);
        tft.setCursor(0,240);
        tft.println("Sensor Batt Low");
        tft.println("Replace Sensor Batt");
        tft.println("Low Batt Pings");
        tft.print(lowBattPings);
      }
    }
    prevNodePower = nodePower;
  }
  TSPoint p = ts.getPoint();

  if (p.z > ts.pressureThreshhold){
    xpos = map(p.x,rawxmin,rawxmax,0,tft.width());
    ypos = map(p.y,rawymin,rawymax,0,tft.height());
    tft.fillCircle(xpos,ypos,1,ILI9341_BLUE);
  }
}
