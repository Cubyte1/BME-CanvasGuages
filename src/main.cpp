/*********
  Rui Santos
  Complete instructions at https://RandomNerdTutorials.com/esp32-web-server-gauges/
  
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*********/

#include <Arduino.h>
#include <WiFi.h>
#include <AsyncTCP.h>
#include <ESPAsyncWebServer.h>
#include "SPIFFS.h"
#include <Arduino_JSON.h>
#include <Adafruit_BME280.h>
#include <Adafruit_Sensor.h>

#define APMODE true

#include<RF4463.h>
#include <SPI.h>

// Replace with your network credentials
const char* ssid = "";
const char* password = "";

// Create AsyncWebServer object on port 80
AsyncWebServer server(80);

// Create an Event Source on /events
AsyncEventSource events("/events");

// Json Variable to Hold Sensor Readings
JSONVar readings;

// Timer variables
unsigned long lastTime = 0;
unsigned long timerDelay = 10000;

// dean

// Create a sensor object
Adafruit_BME280 bme; // BME280 connect to ESP32 I2C (GPIO 21 = SDA, GPIO 22 = SCL)

RF4463 rf4463;
unsigned char rx_len;
unsigned char msg[20];
unsigned char rx_buf[20];      //Fixed number of bytes to receive

//==============================================================================================
void partInfoFunc(){

	rf4463.getCommand(9,RF4463_CMD_PART_INFO,msg);		// read part info to check if 4463 works
    uint8_t  chipRev    = msg[1];
	uint16_t part		= (msg[2]<<8) | msg[3];
	uint8_t  partBuild	= msg[4];
    uint16_t id		    = (msg[5]<<8) | msg[6];
	uint8_t  customer	= msg[7];
	uint8_t  romId		= msg[8];
    Serial.print("Chip Revision = ");Serial.println(chipRev,HEX);      
    Serial.print("SI Part ID    = ");Serial.println(part,HEX);
    Serial.print("Part Build    = ");Serial.println(partBuild,HEX);
    Serial.print("ID            = ");Serial.println(id,HEX);
    Serial.print("Customer      = ");Serial.println(customer,HEX);
    Serial.print("RomID         = ");Serial.print(romId,HEX);Serial.println(" (03 = revB1B, 06 = revC2A) ");
 		
	rf4463.getCommand(7,RF4463_CMD_FUNC_INFO,msg);
    uint8_t  revExternal = msg[1];
	uint8_t  revBranch	 = msg[2];
	uint8_t  revInternal = msg[3];
	uint16_t patch		 = (msg[4]<<8) | msg[5];
	uint8_t  func		 = msg[6];
    Serial.print("RevExternal   = ");Serial.println(revExternal);
    Serial.print("RevBranch     = ");Serial.println(revBranch);
    Serial.print("revInternal   = ");Serial.println(revInternal);
    Serial.print("Patch         = ");Serial.println(patch);
    Serial.print("Function      = ");Serial.println(func);
return;
}    
/*/==============================================================================================
void Get_Fifo_Info(){                                       //CHECK if FIFO's are in use / empty
    rf4463.getCommand(3,RF4463_CMD_FIFO_INFO,msg);
    uint8_t  rx_bytes = msg[1];
    uint8_t  tx_bytes = msg[2];
    Serial.println();
    Serial.print("rx_bytes   =0x");Serial.println(rx_bytes,HEX);
    Serial.print("tx_bytes   =0x");Serial.println(tx_bytes,HEX);
return;
}
*///==============================================================================================
//==============================================================================================
void Get_Fifo_Info(){     
                                   //CHECK if FIFO's are in use / empty
   	digitalWrite( 5 , LOW);
	rf4463.spiByte(0x15);
    rf4463.spiByte(0x00);	
	digitalWrite( 5, HIGH);
    rf4463.checkCTS();
    digitalWrite( 5 , LOW);
    rf4463.spiByte(0x44);
    rf4463.spiReadBuf(3,msg);
    digitalWrite( 5, HIGH);


////    Serial.println();
    //Serial.print("dummy      =0x");Serial.println(msg[0],HEX); // should be 0xFF(CTS)
////    Serial.print("rx_bytes   =0x");Serial.print(msg[1],HEX);Serial.print(" /Dec - ");Serial.println(msg[1],DEC);
//    Serial.print("tx_bytes   =0x");Serial.print(msg[2],HEX);Serial.print(" /Dec - ");Serial.println(msg[2],DEC);
return;
}
//==============================================================================================
void Get_rxFifo_Buffer(){                                              //FIXED PACKET = 18 bytes
    uint8_t i;
    i = 0;
	digitalWrite( 5 , LOW);
	rf4463.spiByte(RF4463_CMD_RX_FIFO_READ);	
	rf4463.spiReadBuf(18,rx_buf);		// read 18 bytes from receive buffer
	digitalWrite( 5, HIGH);
    i = 0;
    while(i < 18){
        if (rx_buf[i] <= 0x0f)
        {
            Serial.print('0') && Serial.print(rx_buf[i], HEX);             
        }        
        else if (rx_buf[i] > 0x0f)
        {
            Serial.print(rx_buf[i], HEX);
        }
         i++;  
    } 
            Serial.println();
        //    rf4463.fifoReset();
              
    //for (i = 0; i==18; i++) if (i<16) Serial.print('0'); Serial.print(rx_buf[i], HEX); Serial.println();
}
//==============================================================================================
uint16_t lfsr_digest16(uint8_t const message[], unsigned bytes, uint16_t gen, uint16_t key)
{
    uint16_t sum = 0;
    for (unsigned k = 0; k < bytes; ++k) {
        uint8_t data = message[k];
        for (int i = 7; i >= 0; --i) {
            // fprintf(stderr, "key at bit %d : %04x\n", i, key);
            // if data bit is set then xor with key
            if ((data >> i) & 1)
                sum ^= key;

            // roll the key right (actually the lsb is dropped here)
            // and apply the gen (needs to include the dropped lsb as msb)
            if (key & 1)
                key = (key >> 1) ^ gen;
            else
                key = (key >> 1);
        }
    }
   
    return sum;
}   
//============================================================================================== 



// Init BME280
void initBME(){
  if (!bme.begin(0x76)) {
    Serial.println("Could not find a valid BME280 sensor, check wiring!");
    while (1);
  }
}

// Get Sensor Readings and return JSON object
String getSensorReadings(){
  readings["temperature"] = String(bme.readTemperature());
  readings["humidity"] =  String(bme.readHumidity());


  String jsonString = JSON.stringify(readings);
  return jsonString;
}

// Initialize SPIFFS
void initSPIFFS() {
  if (!SPIFFS.begin()) {
    Serial.println("An error has occurred while mounting SPIFFS");
  }
  Serial.println("SPIFFS mounted successfully");
}

// Initialize WiFi
void initWiFi() {
/*  WiFi.mode(WIFI_AP);
  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi ..");
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print('.');
    delay(1000);
  }
  Serial.println(WiFi.localIP());
}
*/
                                 // Initialise ESP32 ADC
            Serial.begin(115200);
            //Serial.print("");
            Serial.println("Start");
            if(APMODE)
            {
              WiFi.mode(WIFI_AP);
              IPAddress apIP(192, 168, 1, 1);                 // Here IP is determined
              WiFi.softAPConfig(apIP, apIP, IPAddress(255, 255, 255, 0));
              WiFi.softAP("EnvMon", "12345678");             // Name and password of the Wi-Fi network
              delay(500);
              Serial.println("Start AP Mode");
              Serial.print("IP Address ");                    // Output of current IP of the server
              Serial.println(WiFi.softAPIP());
            }
            else
            {
              WiFi.begin(ssid, password);
              while (WiFi.status() != WL_CONNECTED) 
              {
                delay(500);
                Serial.print(".");
              }
              Serial.println("");
              Serial.println("WiFi connected");
              Serial.println("IP address: ");
              Serial.println(WiFi.localIP());
            }
            
           
            Serial.println("HTTP Server Started");
          
            
          }

void setup() {
  // Serial port for debugging purposes
 //
  Serial.begin(115200);

  initBME();
  initWiFi();
  initSPIFFS();

  if(!rf4463.init())
  {
     Serial.println("Radio Initialise = Fail!");
  }
  else
  {
     Serial.println("Radio Initialise = Ok");
  }
  rf4463.clrInterrupts();
  partInfoFunc();
  rf4463.fifoReset();               //(15,02)
  Get_Fifo_Info();                  //see if anything in buffer--NOTE should probably resetfifo first?
  rf4463.rxInit();                  //clrInterrupts(20,00,00,00),enterRxMode(32,00,00,00,12,00,03,03)




  // Web Server Root URL
  server.on("/", HTTP_GET, [](AsyncWebServerRequest *request){
    request->send(SPIFFS, "/index.html", "text/html");
  });

  server.serveStatic("/", SPIFFS, "/");

  // Request for the latest sensor readings
  server.on("/readings", HTTP_GET, [](AsyncWebServerRequest *request){
    String json = getSensorReadings();
    request->send(200, "application/json", json);
    json = String();
  });

  events.onConnect([](AsyncEventSourceClient *client){
    if(client->lastId()){
      Serial.printf("Client reconnected! Last message ID that it got is: %u\n", client->lastId());
    }
    // send event with message "hello!", id current millis
    // and set reconnect delay to 1 second
    client->send("hello!", NULL, millis(), 10000);
  });
  server.addHandler(&events);

  // Start server
  server.begin();

}


void loop(){
   //const char* wind_dir = "275";  
   //const char* wdir = wind_dir;
   //  events.send("RFmessage",wdir);

    
    if(rf4463.waitnIRQ())    // wait for RX interrupt
    {
          
            Get_Fifo_Info();
        Serial.println();
        ReReadRxBuffer:    
            Get_rxFifo_Buffer();
                 
        // LFSR-16 digest, generator 0x8810 init 0x5412
        int chkdgst = (rx_buf[0] << 8) | rx_buf[1];
        int digest  = lfsr_digest16(&rx_buf[2], 15, 0x8810, 0x5412);
           if (chkdgst != digest)
            {
            Serial.print("Checksum Error = ");
            Serial.println(digest,HEX);
            Serial.println("Receive FiFo CLEARED");
            rf4463.rxInit();    // Re-Init receiver and wait for next interrupt from Si446x
            rf4463.fifoReset();               //(15,02)
            }
           else 
            {
            Serial.print("Checksum Ok    = ");
            Serial.println(digest,HEX);
            }

            if (digest == 0)
            {
             //Try re-boot of rf446x
             rf4463.powerOnReset();
             delay(200);
           }
             
        uint32_t id  = ((uint32_t)rx_buf[2] << 24) | (rx_buf[3] << 16) | (rx_buf[4] << 8) | (rx_buf[5]);    
            Serial.print("Device ID      = ");
            Serial.println(id,HEX);
        int s_type   = (rx_buf[6] >> 4); // 1: Weather Station, 2: Temperature/Humidity Sensor, 4: Soil Probe
            Serial.print("Device Type    = ");
            Serial.println(s_type,HEX);                   
        int batt     = (rx_buf[6] >> 3) & 1;
            Serial.print("Battery level  = ");
            Serial.println(batt,HEX);         
        int chan     = (rx_buf[6] & 0x7);
            Serial.print("Device Channel = ");
            Serial.println(chan,HEX);         
        
              // read Windspeeds and Direction 
    if (s_type == 1)
    {
        // Windspeed Gust/Average/Direction
        rx_buf[7] ^= 0xff;
        rx_buf[8] ^= 0xff;
        rx_buf[9] ^= 0xff;        
        int gust_raw    = (rx_buf[7] >> 4) * 100 + (rx_buf[7] & 0x0f) * 10 + (rx_buf[8] >> 4);
    //    Serial.print("WindGust-raw     = ");Serial.print(gust_raw);Serial.println(" m/sec  ");

        float wind_gust = gust_raw * 0.1f;
           Serial.print("WindGust       = ");Serial.print(wind_gust,1);Serial.println("  m/sec ");
           Serial.print("WindGust-mph   = ");Serial.print((wind_gust)* 2.23694);Serial.println(" mph "); 
 /// Serial.print("WindGust : "); Serial.print(wind_gust); Serial.println(",");
        int wavg_raw    = (rx_buf[9] >> 4) * 100 + (rx_buf[9] & 0x0f) * 10 + (rx_buf[8] & 0x0f);
    //    Serial.print("Wind average-raw = ");Serial.print(wavg_raw);Serial.println("  m/sec ");

        float wind_avg  = wavg_raw * 0.1f;
            Serial.print("Wind Average   = ");Serial.print(wind_avg,1);Serial.println("  m/sec ");
            Serial.print("Wind-Avg-mph   = ");Serial.print((wind_avg)* 2.23694);Serial.println(" mph ");
 /// Serial.println(wind_avg); Serial.println(" ");            
        int wind_dir    = ((rx_buf[10] & 0xf0) >> 4) * 100 + (rx_buf[10] & 0x0f) * 10 + ((rx_buf[11] & 0xf0) >> 4);
            Serial.print("Wind Direction = ");Serial.print(wind_dir);Serial.println("  Degrees ");
 /// Serial.println(wind_dir); Serial.println(" ");
    }

              // if m_flag = 0, and s_type = 1: Weather Station, ... read Windspeed/Direction/Temp/Humidity/UV
        byte m_flag = (rx_buf[16] & 0x0f);
        Serial.print("M_flag = "); Serial.print(m_flag); Serial.print("  Dev-Type = "); Serial.println(s_type);

        if ((m_flag == 0) && (s_type == 1)) 
        {
        //Temperature/Humidity
        int temp_raw = (rx_buf[12] >> 4) * 100 + (rx_buf[12] & 0x0f) * 10 + (rx_buf[13] >> 4);
        float temp_c = temp_raw * 0.1f;
        //    Serial.print("Temp-raw = ");Serial.println(temp_raw);Serial.print("  Temp_c = ");Serial.println(temp_c,1);

 //                                     temp_raw = 600;                 //TEST condition   
        if (temp_raw >= 600)        // temperature is negative 600 = -40.0C changed from "if (temp_raw > 600)"
        {
        temp_c = (temp_raw - 1000) * 0.1f;
            Serial.print("Temperature    = "); Serial.print(temp_c,1);  Serial.println("C");
        }
        Serial.print("Temperature    = "); Serial.print(temp_c,1);  Serial.println("C");
 /// Serial.println(temp_c); Serial.println(" ");
        int humidity    = (rx_buf[14] >> 4) * 10 + (rx_buf[14] & 0x0f);
        Serial.print("Humidity       = "); Serial.print(humidity) ;Serial.println("%");
 /// Serial.println(humidity); Serial.println(" ");        
        //UV -Index 0~16
        rx_buf[15] ^= 0xff;
        rx_buf[16] ^= 0xff;         
        int uv_raw = ((rx_buf[15] & 0xf0) >> 4) * 100 + (rx_buf[15] & 0x0f) * 10 + ((rx_buf[16] & 0xf0) >> 4);
        float uv   = uv_raw * 0.1f; 
        ////    Serial.print("UV-Index-raw    = "); Serial.println(uv_raw);
            Serial.print("UV-Index       = "); Serial.println(uv);
        }

 // if m_flag = 1, and s_type = 1: Weather Station... read Rainfall
        if ((m_flag == 1) && (s_type == 1))        
        {
        //Rainfall
        rx_buf[12] ^= 0xff;
        rx_buf[13] ^= 0xff;
        rx_buf[14] ^= 0xff;
        rx_buf[15] ^= 0xff;
        
        int rain_raw = (rx_buf[12] >> 4) * 10000000 + (rx_buf[12] & 0x0f) *1000000 + (rx_buf[13] >> 4) * 100000 + (rx_buf[13] & 0x0f) * 10000 + (rx_buf[14] >> 4) * 1000
            + (rx_buf[14] & 0x0f) * 100 + (rx_buf[15] >> 4) * 10 + (rx_buf[15] & 0x0f) * 1; // 6 digits 
 ////            Serial.print("Rain Raw       = "); Serial.print(rain_raw); Serial.println(" mm ");
        float rain_mm = rain_raw * 0.001;
            Serial.print("Rainfall       = "); Serial.print(rain_mm,3);Serial.println(" mm ");
        }

 // if s_type = 2: Remote Sensor, ... read Temperature/Humidity only
        //if (s_type == 2)
        if ((m_flag == 0) && (s_type == 2)) 
        {
        //Temperature/Humidity
        int temp_raw = (rx_buf[12] >> 4) * 100 + (rx_buf[12] & 0x0f) * 10 + (rx_buf[13] >> 4);
        float temp_c = temp_raw * 0.1f;
        ////    Serial.print("Temp-raw = ");Serial.println(temp_raw);Serial.print("  Temp_c = ");Serial.println(temp_c,1);
 //                                     temp_raw = 601;                 //TEST condition
        if (temp_raw >= 600)        // temperature is negative 600 = -40.0C changed from "if (temp_raw > 600)"
        {
        temp_c = (temp_raw - 1000) * 0.1f;
        Serial.print("Temperature    = "); Serial.print(temp_c,1);  Serial.println("C");
        }
        Serial.print("Temperature    = "); Serial.print(temp_c,1);  Serial.println("C");
        
        int humidity    = (rx_buf[14] >> 4) * 10 + (rx_buf[14] & 0x0f);
        Serial.print("Humidity       = "); Serial.print(humidity) ;Serial.println("%");
        }

    // Send Events to the client with the Sensor Readings Interrupt
    events.send("ping",NULL,millis());
    events.send(getSensorReadings().c_str(),"new_readings" ,millis());
    
    Serial.print("new readings = ");
    Serial.println(getSensorReadings().c_str());

    
           Get_Fifo_Info();
  ////           Serial.println();
           
        if  (msg[1] > 0)
        {
  ////        Serial.print("Rx Buffer not empty - re-read"), Serial.println();  
        goto ReReadRxBuffer;
        }    
           rf4463.rxInit();    // Re-Init receiver and wait for next interrupt from Si446x

            // TODO: Check if the rx_buffer has not received another message before Re-Init
            // as Re-Init auto clears rx_buffer .... and data maybe dumped? 
            //allthough interrupts maybe disabled on ESP the Si446x can still RX data into it's rx_buffer
    }
  
}

