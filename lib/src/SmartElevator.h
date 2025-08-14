#ifndef UserST_H
#define UserST_H
#include "SC_Library.h"
#define Payment_Due_ADDR 30000



//----- Samrt elevator class
class SmartElevator: public UserManagementClass{
    private:
    int _userTagCount; // Internal variable to keep track of the count

public:
    // Constructor for UserManagementClass, calls base class constructor
#ifdef USE_EXTERNAL_EEPROM
    SmartElevator(WebServer& serverRef, int relayPin);
#else
    SmartElevator(WebServer& serverRef, int relayPin, EEPROMClass& eepromRef);
#endif
    public:
   // SmartElevator(WebServer& serverRef, int relayPin);
    void setupSmartElevatorEndpoints();
    void handleGenerateSSID();
    bool storeTag(String tag);
    bool DeleteTag(String tag);
    void handleUseingUserTag();
    void SetStatistics(int index);
    int GetStatistics(int index);
    void ClearIndexOfStatistics(int index);
    void handleGetStatistics();
   void UpdateStatistics(int index, int count);
   void saveusersMAXNumbers();
   void handleUpdatePayment();
   void handleResetStatistics();
   void readStringFromEEPROM_safe(int address, char *buffer, size_t maxLen);
   void resetConfig();
    //test add phone and add ID
    //test delete user
    //add reset statistics in factory reset
    


};


#endif // SC_LIBRARY_H