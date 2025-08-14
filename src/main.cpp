#include <Arduino.h>
#include "SmartElevator.h" 
#include <SPI.h>
#include <MFRC522.h>

#define RC522_SS_PIN 5    // GPIO5 (D1)
#define RC522_RST_PIN 4   // GPIO4 (D2)

MFRC522 rfid(RC522_SS_PIN, RC522_RST_PIN);
char uidBuffer[10];        // Temp buffer for UID


#define BUTTON_CLEAR_PIN 3
#ifdef ESP32
WebServer server(80);
#elif ESP8266
ESP8266WebServer server(80);
#endif


#ifdef USE_EXTERNAL_EEPROM 
SmartElevator smartelevator(server, RELAY_PIN);
#else
SmartElevator smartelevator(server, RELAY_PIN, EEPROM);
#endif
String Add_Card="";
String Delete_Card="";
String ID="";

void setup() {
    Serial.begin(115200);
    while (!Serial) {
        ;
    }
    Serial.println("\nStarting Smart Timer Device ");
    pinMode(BUTTON_CLEAR_PIN, INPUT_PULLUP);
    //wg.begin(D5, D6);
  SPI.begin();
  rfid.PCD_Init();

    const char* default_ap_ssid = "Smart_Timer_AP";
    const char* default_ap_password = "smarttimer123";
    smartelevator.beginAPAndWebServer(default_ap_ssid, default_ap_password);
    Serial.println("Access Point and Web Server started.");
   
    smartelevator.setupSmartElevatorEndpoints();
    Serial.println("SmartElevator Endpoints configured.");
    
    Add_Card = smartelevator.readStringFromEEPROM(ADD_CARD_ADDR, USER_TAG_LEN);
        Serial.println("Add_Card: " + Add_Card);

    Add_Card = smartelevator._trim(Add_Card);
    Delete_Card = smartelevator.readStringFromEEPROM(REMOVE_CARD_ADDR, USER_TAG_LEN);
        Serial.println("Delete_Card: " + Delete_Card);

    Delete_Card = smartelevator._trim(Delete_Card);
    Serial.println("Add_Card: " + Add_Card);
    Serial.println("Delete_Card: " + Delete_Card);
    //smartelevator.saveUserTagCountToEEPROM(0);
    Serial.println("User Tag Count: " + String(smartelevator.getUserTagCountFromEEPROM()));
}

int check = 0;
unsigned long Time = 0;
unsigned long S_Time = 0;


void ResetFunc() {

  bool Clear_buttonPressed = digitalRead(BUTTON_CLEAR_PIN) == LOW;

  if (Clear_buttonPressed) {
    if (S_Time != 0) {
      if (millis() - S_Time >= 2000) {
         smartelevator.saveStringToEEPROM(Payment_Due_ADDR, "25/05/2025", 10);
        smartelevator.resetConfigurations();
        Serial.println("EEPROM Cleared");
        ESP.reset();
        S_Time = 0;
      }
    } else {
      S_Time = millis();
    }
  }
}
//=-=-=-=-=-=-=-=-=-=-=-=-=
bool readRFID(){
  if (!rfid.PICC_IsNewCardPresent() || !rfid.PICC_ReadCardSerial()) {
    delay(100);
    return false;
  }

  Serial.print("New Card UID: ");
  ID="";
  for (byte i = 0; i < rfid.uid.size; i++) {
    Serial.print(rfid.uid.uidByte[i], DEC);
//Serial.print(" ");
    uidBuffer[i] = rfid.uid.uidByte[i];
    ID+=String(rfid.uid.uidByte[i], DEC);
  }
  Serial.println();
  //Serial.println(ID);

  rfid.PICC_HaltA();
  delay(1000);
  return true;
}
//=-=-=-=-=-=-=-=-=-=-=-=-=
/////===========================================
void loop() {
    
    ResetFunc();

    if (check == 1 || check == 2) {
        if (millis() - Time >= 120000) { 
            check = 0;
            Serial.println("RFID management mode timed out. Returning to normal.");
        }
    }

    if (readRFID()) {
//Serial.println("test");

      //  if(readRFID()){
       // String ID = String(wg.getCode(), DEC);
        Serial.print("Scanned ID: ");
        Serial.println(ID);

        if (ID == Add_Card) { 
            if (check != 1) {
                check = 1;
                Serial.println("Entered 'Add User Tag' mode (2 minutes).");
            } else {
                check = 0;
                Serial.println("Exited 'Add User Tag' mode. Returning to normal.");
            }
            Time = millis();
        } else if (ID == Delete_Card) { 
            if (check != 2) {
                check = 2;
                Serial.println("Entered 'Delete User Tag' mode (2 minutes).");
            } else {
                check = 0;
                Serial.println("Exited 'Delete User Tag' mode. Returning to normal.");
            }
            Time = millis(); 
        }
        else {
            if (check == 0) {
               if( smartelevator.checkTag(ID)){
                smartelevator.setRelayPhysicalState(true);
                delay(3000);
                smartelevator.setRelayPhysicalState(false);
               }
            } else if (check == 1) {
                Time = millis();
             smartelevator.storeTag(ID);
            } else if (check == 2) { 
                Time = millis(); 
                smartelevator.DeleteTag(ID); 
            }
        }
    }

    smartelevator.handleClient();
}

