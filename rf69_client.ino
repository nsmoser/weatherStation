#include <SPI.h>
#include <RH_RF69.h>
#include <RHSoftwareSPI.h>
#include <Wire.h>
#include <SPI.h>
#include <Adafruit_Sensor.h>
#include "Adafruit_BME680.h"

//define radio pins
#define RFM69_CS 9
#define RFM69_INT 21
#define RFM69_RST 14
#define RFM69_MISO 12
#define RFM69_MOSI 11
#define RFM69_SCK 10
#define RFM69_EN 22
#define PG 29

#define IS_RFM69HW

// set up radio
RHSoftwareSPI spi;
RH_RF69 rf69(RFM69_CS,RFM69_INT,spi);

//set up BME680
Adafruit_BME680 bme;

int powerBad = 9999999;

void setup() 
{
  //set up radio; initialize SPI pins and reset module
  spi.setPins(RFM69_MISO,RFM69_MOSI,RFM69_SCK);
  pinMode(RFM69_EN, OUTPUT);
  digitalWrite(RFM69_EN, HIGH);
  delay(5000);
  pinMode(RFM69_RST,OUTPUT);
  digitalWrite(RFM69_RST,LOW);
  delay(10);
  digitalWrite(RFM69_RST,HIGH);
  delay(10);
  digitalWrite(RFM69_RST,LOW);
  delay(10);

  pinMode(PG, INPUT);
  
  //set up and start serial
  Serial.begin(115200);
  //while (!Serial);
  //initialize BME680 & set up filters
  if(!bme.begin()){
    Serial.println("no sensor found; check that it is connected");
    while(1);
  }
  bme.setTemperatureOversampling(BME680_OS_8X);
  bme.setHumidityOversampling(BME680_OS_2X);
  bme.setPressureOversampling(BME680_OS_4X);
  bme.setIIRFilterSize(BME680_FILTER_SIZE_3);
  bme.setGasHeater(320, 150); // 320*C for 150 ms

  //start radio
  if (!rf69.init())
    Serial.println("init failed");
  // Defaults after init are 434.0MHz, modulation GFSK_Rb250Fd250, +13dbM (for low power module)
  // No encryption
  if (!rf69.setFrequency(916.0))
    Serial.println("setFrequency failed");

  // If you are using a high power RF69 eg RFM69HW, you *must* set a Tx power with the
  // ishighpowermodule flag set like this:
  rf69.setTxPower(20, true);

  // The encryption key has to be the same as the one in the server
  uint8_t key[] = { 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08,
                    0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07, 0x08};
  rf69.setEncryptionKey(key);
}


void loop()
{
  if(!bme.performReading()){
    Serial.println("Sensor read failed");
  }
  while(!digitalRead(PG)){
    Serial.println("battery is bad");
    rf69.send((uint8_t*)&powerBad, sizeof(powerBad));
    rf69.waitPacketSent();
    delay(60000);
  }
  Serial.println("Sending to rf69_server");
  // Send a message to rf69_server
  float data = 1000000+(((bme.temperature*(9.0/5.0))+32.0)*100);
  int data1 = data;
  rf69.send((uint8_t*)&data1, sizeof(data1));
  Serial.println(data1);
  
  rf69.waitPacketSent();
  // Now wait for a reply
  uint8_t buf[RH_RF69_MAX_MESSAGE_LEN];
  uint8_t len = sizeof(buf);

  if (rf69.waitAvailableTimeout(500))
  { 
    // Should be a reply message for us now   
    if (rf69.recv(buf, &len))
    {
      Serial.print("got reply: ");
      Serial.println((char*)buf);
    }
    else
    {
      Serial.println("recv failed");
    }
  }
  else
  {
    Serial.println("No reply, is rf69_server running?");
  }
    Serial.println("Sending to rf69_server");
  // Send a message to rf69_server
  data = 2000000+bme.pressure;
  data1 = data;
  rf69.send((uint8_t*)&data1, sizeof(data1));
  Serial.println(data1);
  
  rf69.waitPacketSent();
  // Now wait for a reply
  len = sizeof(buf);

  if (rf69.waitAvailableTimeout(500))
  { 
    // Should be a reply message for us now   
    if (rf69.recv(buf, &len))
    {
      Serial.print("got reply: ");
      Serial.println((char*)buf);
    }
    else
    {
      Serial.println("recv failed");
    }
  }
  else
  {
    Serial.println("No reply, is rf69_server running?");
  }
    Serial.println("Sending to rf69_server");
  // Send a message to rf69_server
  data = 3000000+(bme.humidity*100.0);
  data1 = data;
  rf69.send((uint8_t*)&data1, sizeof(data1));
  Serial.println(data1);
  
  rf69.waitPacketSent();
  // Now wait for a reply
  len = sizeof(buf);

  if (rf69.waitAvailableTimeout(500))
  { 
    // Should be a reply message for us now   
    if (rf69.recv(buf, &len))
    {
      Serial.print("got reply: ");
      Serial.println((char*)buf);
    }
    else
    {
      Serial.println("recv failed");
    }
  }
  else
  {
    Serial.println("No reply, is rf69_server running?");
  }
    Serial.println("Sending to rf69_server");
  // Send a message to rf69_server
  data = 4000000+bme.gas_resistance;
  data1 = data;
  rf69.send((uint8_t*)&data1, sizeof(data1));
  Serial.println(data1);
  
  rf69.waitPacketSent();
  // Now wait for a reply
  len = sizeof(buf);

  if (rf69.waitAvailableTimeout(500))
  { 
    // Should be a reply message for us now   
    if (rf69.recv(buf, &len))
    {
      Serial.print("got reply: ");
      Serial.println((char*)buf);
    }
    else
    {
      Serial.println("recv failed");
    }
  }
  else
  {
    Serial.println("No reply, is rf69_server running?");
  }
  delay(5000);
}
