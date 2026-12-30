/**************************************************************************/
/*! 
 SAMD21 (Seeed XIAO M0) basiertes sACN/Artnet nach DMX Gateway
 Einbau im 2TE Hutschienengehäuse
*/
/**************************************************************************/


/**************************************************************************
 Änderungen in der LXSAMD21DMX Library:

//********************** optional sercom macros 5 **********************
// --might be used for SEEED XIAO M0  sercom2 pins 3 and 4

#define PIN_DMX_RX (7ul)
#define PIN_DMX_TX (6ul)
#define PAD_DMX_RX SERCOM_RX_PAD_3
#define PAD_DMX_TX UART_TX_PAD_0

// Set to PIO_SERCOM or PIO_SERCOM_ALT
#define MUX_DMX_RX PIO_SERCOM_ALT
#define MUX_DMX_TX PIO_SERCOM_ALT

// SERCOMn is pointer to memory address where SERCOM registers are located.
#define DMX_SERCOM SERCOM4

// sercomN is C++ wrapper for SERCOMn (passed to UART constructor)
#define DMX_sercom sercom4

// sercom handler functio
#define DMX_SERCOM_HANDLER_FUNC SERCOM4_Handler

#warning Using use_optional_sercom_macros = 5
*/

#define USE_SACN 0        // Nutze sACN oder Art-Net, beides simultan geht nicht
//  Uncomment to use multicast, which requires extended Ethernet library
//  see note in LXDMXEthernet.h file about method added to library
//#define USE_MULTICAST 1

bool DMXactive=true;
bool lightsON=false;
uint8_t displayHB=0;      // Kann momentan der Heartbeat auf dem Display angezeigt werden?
bool displayON=true;      // Ist das Display grad aktiv oder nicht?


#include <Wire.h>             // Wird zum Zugriff auf das EEPROM benötigt
#include <LXSAMD21DMX.h>      // DMX Library, Source geändert damit auf A6/A7 gearbeitet wird (s.o.)
#include <SPI.h>
#include <Ethernet.h>
#include <EthernetUdp.h>
#include "ArduinoUniqueID.h"

#include <LXDMXEthernet.h>
#include <LXArtNet.h>
#include <LXSACN.h>
// buffer
unsigned char packetBuffer[ARTNET_BUFFER_MAX];
// An EthernetUDP instance to let us send and receive packets over UDP
EthernetUDP eUDP;
// LXDMXEthernet instance ( created in setup so its possible to get IP if DHCP is used )
LXDMXEthernet* interface;
// sACN uses multicast, Art-Net uses broadcast. Both can be set to unicast (use_multicast = 0)
uint8_t use_multicast = USE_SACN;

#include <TaskScheduler.h>
Scheduler ts;
void LED_ETH_RX_OFF();
void LED_DMX_TX_OFF();
void showIP();
void showHB();
void displaySaver();
Task showip(2500,TASK_ONCE,&showIP);               // Zeigt nach 2.5s die IP im Display an
Task led_eth_rx_off(20,TASK_ONCE,&LED_ETH_RX_OFF); // Task läuft einmalig nach 20ms
Task led_dmx_tx_off(20,TASK_ONCE,&LED_DMX_TX_OFF); // Task läuft einmalig nach 20ms
Task taskHB(1000,TASK_FOREVER,&showHB); // zeigt sekündlich den Heartbeat im Display
Task displayBlank(30*1000,TASK_ONCE,&displaySaver); // Task läuft einmalig nach 30s

#include <PCF8574.h>          // Fürs Daughterboard benötigt
#define IRQ_PIN 1             // IRQ Pin vom Daughterboard
void dbKeyPress();            // IRQ Handler fürs Daughterboard
bool dbKey=false;             // Taster auf Daughterboard betätigt
bool dbPresent=false;         // Daughterboard vorhanden oder nicht?
bool displayPresent=false;    // Display vorhanden oder nicht?
bool eepromPresent=false;     // EEPROM (zur Ermittlung der EUI-48) vorhanden oder nicht?
PCF8574 pcf8574(0x20,IRQ_PIN,dbKeyPress);
// Pin am PCF     Funktion
// -----------------------------------
// 0              ETH Activity LED
// 1              ETH DMX RX LED
// 2              DMX TX LED
// 3              Lights ON LED
// 4              Lights ON/OFF Button
// 5              DMX Enabled LED
// 6              DMX ON/OFF
// 7              Reset Taster



// Display
#include <U8x8lib.h>
U8X8_SSD1306_64X32_1F_HW_I2C u8x8(/* reset=*/ U8X8_PIN_NONE);


uint8_t mac[6]={0,0,0,0,0,0};
uint8_t ip[4]={0,0,0,0};
IPAddress defIP=(192,168,5,1);
uint8_t netmask[4]={255,255,255,0};
uint8_t broadcast[4]={192,168,0,255};

#define UUID_I2C_ADDRESS 0x50    // i2c Address of UUID EEPROM
byte readUUIDRegister(byte r) {
  //from http://www.freetronics.com.au/pages/setting-the-mac-address-using-the-mcp-24aa025e48
  unsigned char v;
  Wire.beginTransmission(UUID_I2C_ADDRESS);
  Wire.write(r);  // Register to read
  Wire.endTransmission();
  Wire.requestFrom(UUID_I2C_ADDRESS, 1); // Read a byte
  while (!Wire.available()) {} //wait
  v=Wire.read();
  return v;
}


void setup() {
  Serial.begin(115200);
  Wire.begin();
//  while(!Serial);     // auf serielle Schnittstelle warten
  serialP3();
  Serial.println();
  Serial.println("SAMD21 sACN/DMX Gateway");
  Serial.println();
  delay(500);
  Serial.print("ChipID: ");
  for (size_t i = 0; i < UniqueIDsize; i++) {
    if (UniqueID[i] < 0x10) Serial.print("0");
    Serial.print(UniqueID[i], HEX);
    Serial.print(" ");
  }
  Serial.println();

  byte error;
  Serial.print("I2C Bus scannen");
  const int i2cIDs [] = {0x20,0x3c,0x50};     // Moegliche I2C Adressen, bzw diejenigen, die uns interessieren könnten
  for (byte address : i2cIDs) {
//  for(byte address = 1; address < 127; address++ ) {
    Serial.print(".");
    Wire.beginTransmission(address);
    error = Wire.endTransmission(); 
    Wire.beginTransmission(address+1);
    if (error == 0 && Wire.endTransmission() != 0 ) { // Special flag for SAMD Series
      Serial.println();
      Serial.print("I2C device found at address 0x");
      if (address<16) Serial.print("0");
      Serial.print(address,HEX);
      Serial.println("!");
      if (address==0x20) dbPresent=true;
      if (address==0x50) eepromPresent=true;
      if (address==0x3c) displayPresent=true;
    } else if (error==4) {
      Serial.println();
      Serial.print("Unknown error at address 0x");
      if (address<16) Serial.print("0");
      Serial.println(address,HEX);
    }
  }
  Serial.println();
  Serial.print("EEPROM.......... ");
  if (eepromPresent==true) { Serial.println("CHECK"); } else { Serial.println("-----"); }
  Serial.print("Daughterbaord... ");
  if (dbPresent==true) {
    Serial.println("CHECK"); 
    Serial.print("Display......... ");
    if (displayPresent==true) { Serial.println("CHECK"); } else { Serial.println("-----"); }
  } else {
    Serial.println("-----");
  }
  Serial.println();

  if (dbPresent==true) {
    ts.addTask(led_eth_rx_off);
    ts.addTask(led_dmx_tx_off);
    pcf8574.pinMode(P0,OUTPUT,HIGH);
    pcf8574.pinMode(P1,OUTPUT,HIGH);
    pcf8574.pinMode(P2,OUTPUT,HIGH);
    if (lightsON==true) pcf8574.pinMode(P3,OUTPUT,LOW); else pcf8574.pinMode(P3,OUTPUT,HIGH);
    pcf8574.pinMode(P4,INPUT);
    if (DMXactive==true) pcf8574.pinMode(P5,OUTPUT,LOW); else pcf8574.pinMode(P5,OUTPUT,HIGH);
    pcf8574.pinMode(P6,INPUT);
    pcf8574.pinMode(P7,INPUT);
    pcf8574.begin();
    if (displayPresent==true) {
      u8x8.begin();
      u8x8.setPowerSave(0);
      u8x8.setFont(u8x8_font_chroma48medium8_r);
      u8x8.drawString(0,1,"Starting");
      u8x8.drawString(0,2,"up      ");
      ts.addTask(showip);
      ts.addTask(taskHB);
      ts.addTask(displayBlank);
      taskHB.enable();
    }
  }
  delay(500);

  LED_ETH_LINK_ON();
  // Locally administered unicast MAC Adressen fangen mit 02, 06, 0a oder 0e an!!!
  if (eepromPresent==true) {
    Serial.print("Generiere MAC aus EEPROM... ");
    mac[0]=0x02;
    mac[1]=readUUIDRegister(0xFB);
    mac[2]=readUUIDRegister(0xFC);
    mac[3]=readUUIDRegister(0xFD);
    mac[4]=readUUIDRegister(0xFE);
    mac[5]=readUUIDRegister(0xFF);
  } else {
    Serial.print("Generiere MAC aus ChipID... ");
    mac[0]=0x02;
    for (int i = 0; i < 5; i++) mac[i+1] = UniqueID[(UniqueIDsize - 5) + i];
  }
  char tmpBuf[17];
  sprintf(tmpBuf, "%02X:%02X:%02X:%02X:%02X:%02X", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
  Serial.println(tmpBuf);


  LED_ETH_LINK_OFF();
  if (displayPresent==true) u8x8.drawString(0,2,"up.     ");
  delay(250);

  LED_ETH_LINK_ON();
  Serial.println("Netzwerksetup... ");
  bool ethHWerr=false;
  Ethernet.init(3);       // CS Pin 3
  if (Ethernet.begin(mac) == 0) {
    Serial.println("Keine DHCP Adresse erhalten");
    // Check for Ethernet hardware present
    if (Ethernet.hardwareStatus() == EthernetNoHardware) {
      Serial.println("Keine Ethernet Hardware gefunden :(");
      ethHWerr=true;
    } else if (Ethernet.linkStatus() == LinkOFF) {
      Serial.println("Ethernet Link Down");
      ethHWerr=true;
    }
    if (ethHWerr) {
      // Alle LEDs anmachen, dann ETH_ACT blinken lassen
      if (dbPresent) {
        pcf8574.digitalWrite(P0,LOW);
        pcf8574.digitalWrite(P1,LOW);
        pcf8574.digitalWrite(P2,LOW);
        pcf8574.digitalWrite(P3,LOW);
        pcf8574.digitalWrite(P5,LOW);
        if (displayPresent==true) u8x8.drawString(0,1,"Network ");
        if (displayPresent==true) u8x8.drawString(0,2,"ERROR   ");
        // no point in carrying on, so do nothing forevermore:
        for (int i=0; i<25; i++) {
          LED_ETH_LINK_OFF();
          delay(100);
          LED_ETH_LINK_ON();
          delay(100);
        }
      }
      ucReset();
    } else {
      Serial.println("Konfiguriere Fallback-IP...");
      Ethernet.begin(mac,defIP);
    }
  } else {
    Serial.println("DHCP erfolgreich...");
  }
  for (int i=0;i<4;i++) {
    ip[i]=Ethernet.localIP()[i];
    netmask[i]=Ethernet.subnetMask()[i];
    broadcast[i]=ip[i]|(~netmask[i]);      // Broadcast ist invertierte Maske OR ip
  }
  LED_ETH_LINK_OFF();
  if (displayPresent==true) u8x8.drawString(0,2,"up..    ");


  if ( USE_SACN ) {                       // Initialize Interface (defaults to first universe)
    if (displayPresent==true) u8x8.drawString(0,1,"Net-Mode");
    if (displayPresent==true) u8x8.drawString(0,2,"sACN    ");
    interface = new LXSACN();
    //interface->setUniverse(1);           // for different universe, change this line and the multicast address below
  } else {
    if (displayPresent==true) u8x8.drawString(0,1,"Net-Mode");
    if (displayPresent==true) u8x8.drawString(0,2,"Art-Net ");
    interface = new LXArtNet(Ethernet.localIP(), Ethernet.subnetMask());
    use_multicast = 0;
    //((LXArtNet*)interface)->setSubnetUniverse(0, 0);  //for different subnet/universe, change this line
  }
  delay(1000);
  if ( use_multicast ) {                  // Start listening for UDP on port
    eUDP.beginMulticast(IPAddress(239,255,0,1), interface->dmxPort());
  } else {
    eUDP.begin(interface->dmxPort());
  }

  SAMD21DMX.setDirectionPin(2);
  SAMD21DMX.startOutput();
  
  if ( ! USE_SACN ) ((LXArtNet*)interface)->send_art_poll_reply(&eUDP);

  if (displayPresent) {
    showIP();
    displayBlank.restartDelayed();
  }
}

void loop() {
  ts.execute();
  
  auto link = Ethernet.linkStatus();
  switch (link) {
    case LinkON: LED_ETH_LINK_ON(); break;
    default: LED_ETH_LINK_OFF();
  }

  if (dbKey)  {
    dbKey = false;
    PCF8574::DigitalInput val = pcf8574.digitalReadAll();
    if (val.p7==LOW) {
      if (!displayON) {
        displayOn();
      } else {
        Serial.println("RESET...");
        displayHB=0;
        if (displayPresent==true) {
          u8x8.drawString(0,1,"Reset...");
          u8x8.drawString(0,2,"        ");
        }
        delay(500);
        ucReset();
      }
    }
    if (val.p6==LOW) {
      if (!displayON) {
        displayOn();
      } else {
        DMXactive=!DMXactive;
        if (dbPresent) pcf8574.digitalWrite(P5,!DMXactive);
        if (DMXactive) {
          Serial.println("DMX activated...");
          displayHB=0;
          if (displayPresent==true) {
            u8x8.drawString(0,1,"DMX Mode");
            u8x8.drawString(0,2,"ACTIVE  ");
            showip.restartDelayed();
          }
        } else {
          Serial.println("DMX deactivated...");
          displayHB=0;
          if (displayPresent) {
            u8x8.drawString(0,1,"DMX Mode");
            u8x8.drawString(0,2,"INACTIVE");
            showip.restartDelayed();
          }
        }
      }
    }
    if (val.p4==LOW) {
      if (!displayON) {
        displayOn();
      } else {
        for (int i = 1; i <= interface->numberOfSlots(); i++) SAMD21DMX.setSlot(i,0);
        lightsON=false;
        if (dbPresent) pcf8574.digitalWrite(P3,!lightsON);
        Serial.println("Lights switched off...");
        displayHB=0;
        if (displayPresent==true)  {
          u8x8.drawString(0,1,"Lights  ");
          u8x8.drawString(0,2,"OFF     ");
          showip.restartDelayed();
        }
      }
    }
  }

  uint8_t result = interface->readDMXPacket(&eUDP);
  if (result!=0) {
    LED_ETH_RX_ON();
    if ( result == RESULT_DMX_RECEIVED ) {
      if (DMXactive==true) {
        bool lights=false;
        for (int i = 1; i <= interface->numberOfSlots(); i++) {
          SAMD21DMX.setSlot(i , interface->getSlot(i));
          if (interface->getSlot(i)!=0) lights=true;
        }
        if (lights!=lightsON) {
          lightsON=lights;
          if (dbPresent) pcf8574.digitalWrite(P3,!lightsON);
        }
        LED_DMX_TX_ON();
      }
    } else {
      Serial.print("RESULT: ");
      Serial.println(result);
      LED_ETH_RX_ON();
    }
  }

}

void ucReset() {
  NVIC_SystemReset();      // processor software reset
}

void displayOn() {
  displayON=true;
  showIP();
  displayBlank.restartDelayed();
}

void showHB() {
  if (!displayPresent) return;
  if (!displayON) return;
  switch (displayHB) {
    case 0: return; break;
    case 1: u8x8.drawString(7,2,"/"); break;
    case 2: u8x8.drawString(7,2,"-"); break;
    case 3: u8x8.drawString(7,2,"\\"); break;
    case 4: u8x8.drawString(7,2,"|"); break;
    case 5: if ( USE_SACN ) { u8x8.drawString(7,2,"S"); } else { u8x8.drawString(7,2,"A"); }
  }
  displayHB++;
  if (displayHB==6) displayHB=1;
}

void displaySaver() {
  displayON=false;
  u8x8.clear();
}

void showIP() {
  if (!displayPresent) return;
  if (!displayON) return;
  u8x8.clear();
  char buf[16];
  sprintf(buf,"%d.%d.",ip[0],ip[1]);
  u8x8.drawString(0,1,buf);
  sprintf(buf,"%d.%d",ip[2],ip[3]);
  u8x8.drawString(0,2,buf);
  displayHB=1;
}

void LED_ETH_LINK_OFF() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P0,HIGH);
}

void LED_ETH_LINK_ON() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P0,LOW);
}

void LED_ETH_RX_OFF() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P1,HIGH);
}

void LED_ETH_RX_ON() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P1,LOW);
  led_eth_rx_off.restartDelayed();
}

void LED_DMX_TX_OFF() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P2,HIGH);
}

void LED_DMX_TX_ON() {
  if (!dbPresent) return;
  pcf8574.digitalWrite(P2,LOW);
  led_dmx_tx_off.restartDelayed();
}

void dbKeyPress(){
//  if (!displayON) {
    // Display ist bereits aktiv, leite Tastendruck weiter, verlaengere Displaylaufzeit
    dbKey=true;
//  } else {
    // Display ist inaktiv, schalte Display an, leite Tastendruck noch nicht weiter
//    displayON=true;
//  }
  displayBlank.restartDelayed();
}

void serialP3() {
  Serial.println("           ████████████████▄▄");
  Serial.println("         ████████████████████");
  Serial.println("                       ▀██████");
  Serial.println("                        ██████");
  Serial.println("                       ,██████");
  Serial.println("      ,▄▄▄▄▄▄▄  ╓▄▄▄▄▄███████─");
  Serial.println("  ▄███████████  ╫███████████");
  Serial.println("┌██████▀▀╙└└└└  └└└└╙╙▀██████▄");
  Serial.println("██████─                 ██████");
  Serial.println("██████                  ██████");
  Serial.println("██████                 ▓█████▌");
  Serial.println("██████   ███████████████████▀");
  Serial.println("██████   ███████████████▀▀╙");
  Serial.println("██████");
  Serial.println("██████");
  Serial.println("██████");
}
