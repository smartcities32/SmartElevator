#include "SmartElevator.h"

void SmartElevator::readStringFromEEPROM_safe(int address, char *buffer, size_t maxLen) {
  // Read byte by byte until the max length is reached or a null terminator is found.
  for (size_t i = 0; i < maxLen - 1; ++i) {
    char c = EEPROM.read(address + i);
    buffer[i] = c;
    if (c == '\0') {
      return; // Found null terminator, exit.
    }
  }
  buffer[maxLen - 1] = '\0'; // Ensure the buffer is always null-terminated.
}



void SmartElevator::handleUpdatePayment(){
       if (_server.hasArg("plain")) {
        StaticJsonDocument<200> doc;
        DeserializationError error = deserializeJson(doc, _server.arg("plain"));
        if (error) {
            _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
            return;
        }
        String data= doc["date"].as<String>();
        saveStringToEEPROM(Payment_Due_ADDR, data, 10);
        
        Serial.println(data);
        _server.send(200,"application/json","{\"status\":\"success\",\"message\":\"Payment updated\"}");
        return;
    }
    _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid request body. Expected {\"date\"8_digits\"}\"}");

}
void SmartElevator::resetConfig(){
       int usercount = getUserTagCountFromEEPROM();
    for (int i = 0; i < usercount; i++) {
        ClearIndexOfStatistics(i);
    }
    resetConfigurations();
}
void SmartElevator::handleResetStatistics(){
    int usercount = getUserTagCountFromEEPROM();
    for (int i = 0; i < usercount; i++) {
        ClearIndexOfStatistics(i);
    }
    _server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Statistics have been reset for all users\"}");


}
bool SmartElevator::DeleteTag(String tag) {
        String temp = "";
        for(int i = tag.length() ; i < USER_TAG_LEN ; i++){
            temp += "0";
        }
        tag = temp + tag;
        Serial.println(tag);


        int tagAddr = findUserTagAddress(tag);
                Serial.println(tagAddr);
                if (tagAddr == -1) {
            Serial.println("Tag not found");
            return false;
        }

        if (findUserTagAddress(tag) != -1) {
            int Users = getUserTagCountFromEEPROM();
            int index = (tagAddr - USER_TAGS_START_ADDR) / USER_TAG_LEN;
            
            // Shift subsequent tags to fill the gap
            for (int i = index; i < Users - 1; i++) {
                String nextTag = readStringFromEEPROM(USER_TAGS_START_ADDR + ((i + 1) * USER_TAG_LEN), USER_TAG_LEN);
                saveStringToEEPROM(USER_TAGS_START_ADDR + (i * USER_TAG_LEN), nextTag, USER_TAG_LEN);
                int next_count=GetStatistics(i+1);
                UpdateStatistics(i,next_count);
        
            }
          

            Users--;
            saveUserTagCountToEEPROM(Users);
            return true;
        } else {
            return false;
        }


}

 bool SmartElevator::storeTag(String tag) {
        // Pad with leading zeros if tag is shorter than USER_TAG_LEN
        String temp = "";
        for(int i = tag.length() ; i < USER_TAG_LEN ; i++){
            temp += "0";
        }
        tag = temp + tag;
        Serial.println(tag);
            if (findUserTagAddress(tag) != -1){
                Serial.println("Tag already exists");
                return false;
            }
     int userCount = getUserTagCountFromEEPROM();
        if (userCount < MAX_USER_TAGS) {
            saveStringToEEPROM(USER_TAGS_START_ADDR + (userCount * USER_TAG_LEN), tag, USER_TAG_LEN);
           ClearIndexOfStatistics(userCount);
            userCount++;
            saveUserTagCountToEEPROM(userCount);
        }
        return true;
    }
    
void SmartElevator::handleUseingUserTag() {
    if (_server.hasArg("plain")) {
        StaticJsonDocument<200> doc;
        DeserializationError error = deserializeJson(doc, _server.arg("plain"));
        if (error) {
            _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
            return;
        }
        String tag = doc["tag"].as<String>();
        if (tag.length() > USER_TAG_LEN) {
            _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Tag must be 11 digits long\"}");
            return;
        }
        // Pad with leading zeros if tag is shorter than USER_TAG_LEN (for consistent lookup)
        String temp = "";
        for(int i = tag.length() ; i < USER_TAG_LEN ; i++){
            temp += "0";
        }
        tag = temp + tag;
int index = findUserTagAddress(tag);
        
        if (index != -1) {
            Serial.print("User tag found: ");
            Serial.println(tag);
            setRelayPhysicalState(true);
            char payment_Due[10]; 
             // readStringFromEEPROM_safe(Payment_Due_ADDR, payment_Due, sizeof(payment_Due));

             String payment_Due_String = readStringFromEEPROM(Payment_Due_ADDR, 10);
             payment_Due_String.toCharArray(payment_Due, sizeof(payment_Due));
             Serial.println(payment_Due);
              String jsonResponse;
  jsonResponse.reserve(100); // Reserve memory to prevent reallocations
  jsonResponse = "{\"status\":\"success\",\"found\":true,\"message\":\"User tag found\", \"payment_due\":\"";
  jsonResponse += payment_Due; // Append the C-style string
  jsonResponse += "\"}";
            _server.send(200, "application/json", jsonResponse);
           // _server.send(200, "application/json", "{\"status\":\"success\",\"found\":true,\"message\":\"User tag found\", \"payment_due\":\"" + payment_Due + "\"}");
            delay(5000);
            setRelayPhysicalState(false);
            SetStatistics(index);
            return;
        } else {
            _server.send(200, "application/json", "{\"status\":\"error\",\"found\":false,\"message\":\"User tag not found\"}");
            Serial.print("User tag not found: ");
            Serial.println(tag);
            return;
        }
    }
    _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid request body. Expected {\"tag\":\"11_digits\"}\"}");
}

void SmartElevator::SetStatistics(int index){
    #ifdef USE_EXTERNAL_EEPROM
    int count = externalEEPROMReadInt(index * 4 + Statistics_START_ADDR);
    count++;
    externalEEPROMWriteInt(index * 4 + Statistics_START_ADDR, count); 
#else
int count = _eeprom.readInt(index * 4 + Statistics_START_ADDR);
    count++;
    _eeprom.writeInt(index * 4 + Statistics_START_ADDR, count); 
_eeprom.commit();
#endif
}

void SmartElevator::UpdateStatistics(int index, int count){
       #ifdef USE_EXTERNAL_EEPROM
   
    externalEEPROMWriteInt(index * 4 + Statistics_START_ADDR, count); 
#else
    _eeprom.writeInt(index * 4 + Statistics_START_ADDR, count); 
_eeprom.commit();
#endif
}

void SmartElevator::saveusersMAXNumbers(){

     if (_server.hasArg("plain")) {
            StaticJsonDocument<200> doc;
            DeserializationError error = deserializeJson(doc, _server.arg("plain"));
            if (error) {
                _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid JSON\"}");
                return;
            }
            String userNum = doc["userNum"].as<String>();
            #ifdef USE_EXTERNAL_EEPROM
            externalEEPROMWriteInt(Max_Num_OF_USERS_ADD, userNum.toInt()); 
#else
            _eeprom.writeInt(Max_Num_OF_USERS_ADD, userNum.toInt()); 
_eeprom.commit();
#endif

    
         _server.send(200, "application/json", "{\"status\":\"success\",\"message\":\"Users Number added done\"}");
        Serial.print("Add card added done\"}");


    }
        _server.send(400, "application/json", "{\"status\":\"error\",\"message\":\"Invalid request body. Expected {\"tag\":\"11_digits\"}\"}");



}

void SmartElevator::ClearIndexOfStatistics(int index){
    #ifdef USE_EXTERNAL_EEPROM
   
    externalEEPROMWriteInt(index * 4 + Statistics_START_ADDR, 0); 
#else
    _eeprom.writeInt(index * 4 + Statistics_START_ADDR, 0); 
_eeprom.commit();
#endif
}

void SmartElevator::handleGetStatistics() {
  int usercount = getUserTagCountFromEEPROM();
  Serial.println(usercount);
  String jsonUsersArray = "["; // Start of the JSON array

  for (int i = 0; i < usercount; i++) {
    int currentTagAddr = USER_TAGS_START_ADDR + (i * USER_TAG_LEN);
    String storedTag = readStringFromEEPROM(currentTagAddr, USER_TAG_LEN);
    storedTag = _trim(storedTag); // Assuming _trim handles whitespace

    int count = GetStatistics(i); // Get the statistic for the current user

    // Append user and statistics as a JSON object to the array
    jsonUsersArray += "{\"tag\":\"" + storedTag + "\",\"count\":" + String(count) + "}";

    // Add a comma if it's not the last element
    if (i < usercount - 1) {
      jsonUsersArray += ",";
    }
  }

  jsonUsersArray += "]"; // End of the JSON array

  String response = "{\"status\":\"success\",\"users\":" + jsonUsersArray + "}";
  Serial.println(response);
  _server.send(200, "application/json", response);
}

int SmartElevator::GetStatistics(int index){

#ifdef USE_EXTERNAL_EEPROM
    int count = externalEEPROMReadInt(index * 4 + Statistics_START_ADDR); 
#else
int count = _eeprom.readInt(index * 4 + Statistics_START_ADDR);
#endif
 return count;
    
}
/* please check */
// --- UserManagementClass Implementations ---
#ifdef USE_EXTERNAL_EEPROM
SmartElevator::SmartElevator(WebServer& serverRef, int relayPin)
    : UserManagementClass(serverRef, relayPin) {
#else
UserManagementClass::UserManagementClass(WebServer& serverRef, int relayPin, EEPROMClass& eepromRef)
    : MainControlClass(serverRef, relayPin, eepromRef) {
#endif
}

//----------- Smart Elevator class fumctions -----------------------


 

    void SmartElevator::setupSmartElevatorEndpoints()
    {
        _server.on("/api/users/add_tag", HTTP_POST, [this]()
                   { handleAddUserTag(); });
        _server.on("/api/users/delete_tag", HTTP_POST, [this]()
                   { handleDeleteUserTag(); });
        _server.on("/api/users/delete_all_tags", HTTP_POST, [this]()
                   { handleDeleteAllUserTags(); });
        _server.on("/api/users/check_tag", HTTP_POST, [this]()
                   { handleCheckUserTag(); });
        _server.on("/api/users/get_count", HTTP_GET, [this]()
                   { handleGetUserTagCount(); });
        _server.on("/api/users/use_phone", HTTP_POST, [this]()
                   { handleUseingUserTag(); });
        _server.on("/api/users/remove_card", HTTP_POST, [this]()
                   { removeCard(); });
        _server.on("/api/users/add_card", HTTP_POST, [this]()
                   { addCard(); });
        _server.on("/api/users/get_statistics", HTTP_GET, [this]()
                   { handleGetStatistics(); });
        _server.on("/api/users/get_tags", HTTP_GET, [this]()
                   { handleGettags(); });
        _server.on("/api/admin/generateSSID", HTTP_GET, [this]()
                   { handleGenerateSSID(); });
        _server.on("/api/admin/UpdatePayment", HTTP_POST, [this]()
                   { handleUpdatePayment(); });
        _server.on("/api/admin/ResetStatistics", HTTP_GET, [this]()
                   { handleResetStatistics(); });
        _server.on("/api/admin/saveusersMAXNumbers", HTTP_POST, [this]()
                   { saveusersMAXNumbers(); });
        _server.on("/api/reset", HTTP_POST, [this]()
                   { resetConfig(); });

    }

// Functions to get random characters of specific types
char getRandomUpperCase() {
  const char upperCaseLetters[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";
  return upperCaseLetters[random(0, sizeof(upperCaseLetters) - 1)];
}

char getRandomLowerCase() {
  const char lowerCaseLetters[] = "abcdefghijklmnopqrstuvwxyz";
  return lowerCaseLetters[random(0, sizeof(lowerCaseLetters) - 1)];
}

char getRandomNumber() {
  const char numbers[] = "0123456789";
  return numbers[random(0, 9)];
}

char getRandomSymbol() {
  const char symbols[] = "!@$&*";
  return symbols[random(0, 4)];
}

// Function to get a random character from the available sets
char getRandomCharacter() {
  int charType = random(0, 4);  // 0 = uppercase, 1 = lowercase, 2 = numbers, 3 = symbols

  switch (charType) {
    case 0: return getRandomUpperCase();
    case 1: return getRandomLowerCase();
    case 2: return getRandomNumber();
    case 3: return getRandomSymbol();
  }
  return '!';  // Fallback character
}

// Function to generate a random password
String generatePassword() {
  //int length = 9;
  String password = "";

  // Ensure at least one character of each type is included
  password += getRandomUpperCase();
  password += getRandomLowerCase();
  password += getRandomSymbol();


  // Fill the remaining length with random characters
  for (int i = 0; i < 6; i++) {
    password += getRandomNumber();
  }

  // Shuffle the password to mix the characters
  //password = shuffleString(password);

  return password;
}

void SmartElevator::handleGenerateSSID(){

#ifdef ESP32
   uint64_t mac = ESP.getEfuseMac(); // Get 64-bit MAC for ESP32
#elif ESP8266
   uint32_t mac = ESP.getChipId();   // Get 32-bit Chip ID for ESP8266
#endif

  char macStr[13]; // Buffer for the 12-character hex string + null terminator
  sprintf(macStr, "%012llX", mac); // Format to 12-char uppercase hex, zero-padded

  String ssid = String(macStr); // Convert char array to String for use as SSID
  String password = generatePassword(); // Generate a random password

  //saveFixedStringToEEPROM(SSID_ADDR, ssid,15);
  //saveFixedStringToEEPROM(PASSWORD_ADDR, password,15);
  String jsonResponse = "{\"ssid\":\"" + ssid + "\",\"password\":\"" + password + "\"}";

    Serial.println(jsonResponse);
    _server.send(200, "application/json", jsonResponse);
    //delay(500);
    //delay(3000);
    // saveStringToEEPROM(SSID_ADDR, ssid, 16);
    // saveStringToEEPROM(PASSWORD_ADDR, password, 16);
    // delay(3000);
//     #ifdef ESP32
// ESP.restart();
// #elif ESP8266
// ESP.reset();
// #endif
}


