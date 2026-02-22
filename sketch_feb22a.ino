#include "esp_wifi.h"
#include <BLEDevice.h>
#include <BLEServer.h>
#include <BLEUtils.h>

// BLE Global Variables
BLECharacteristic *pCharacteristic;
bool deviceConnected = false;

// Channel Hopping Variables
int current_channel = 1;
unsigned long last_channel_switch = 0;
const int HOP_INTERVAL_MS = 500; // Stay on each channel for 500 milliseconds

// BLE Connection Callbacks
class MyServerCallbacks: public BLEServerCallbacks {
    void onConnect(BLEServer* pServer) { deviceConnected = true; }
    void onDisconnect(BLEServer* pServer) { 
        deviceConnected = false; 
        pServer->getAdvertising()->start(); // Restart advertising if app disconnects
    }
};

// Wi-Fi Sniffer Callback
void sniffer_callback(void* buf, wifi_promiscuous_pkt_type_t type) {
  if (!deviceConnected) return; // Don't waste power processing if the app isn't connected

  wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *)buf;
  uint8_t *payload = pkt->payload;
  int rssi = pkt->rx_ctrl.rssi;
  
  // Format the data: MAC_ADDRESS,RSSI,CHANNEL
  // Example: "A1:B2:C3:D4:E5:F6,-65,6"
  char outData[50];
  sprintf(outData, "%02X:%02X:%02X:%02X:%02X:%02X,%d,%d", 
          payload[10], payload[11], payload[12], 
          payload[13], payload[14], payload[15], rssi, current_channel);
          
  // Push the data string over BLE to your mobile app
  if (pCharacteristic != nullptr) {
      pCharacteristic->setValue(outData);
      pCharacteristic->notify();
  }
}

void setup() {
  Serial.begin(115200);
  
  // --- 1. SETUP BLE SERVER ---
  BLEDevice::init("NetworkMath_Scanner"); // This is the name your app will look for
  BLEServer *pServer = BLEDevice::createServer();
  pServer->setCallbacks(new MyServerCallbacks());
  
  // Create a BLE Service and Characteristic
  BLEService *pService = pServer->createService(BLEUUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b"));
  pCharacteristic = pService->createCharacteristic(
                      BLEUUID("beb5483e-36e1-4688-b7f5-ea07361b26a8"),
                      BLECharacteristic::PROPERTY_READ   |
                      BLECharacteristic::PROPERTY_NOTIFY // Notify allows pushing data
                    );
  pService->start();
  BLEAdvertising *pAdvertising = BLEDevice::getAdvertising();
  pAdvertising->addServiceUUID("4fafc201-1fb5-459e-8fcc-c5c9c331914b");
  pAdvertising->start();
  Serial.println("BLE Started. Waiting for app connection...");

  // --- 2. SETUP WIFI MONITOR ---
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&cfg);
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  esp_wifi_set_mode(WIFI_MODE_STA);
  esp_wifi_start();
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&sniffer_callback);
}

void loop() {
  // --- 3. CHANNEL HOPPING LOGIC ---
  if (millis() - last_channel_switch > HOP_INTERVAL_MS) {
    current_channel++;
    if (current_channel > 13) { 
      current_channel = 1;
    }
    
    // Command the Wi-Fi radio to switch frequencies
    esp_wifi_set_channel(current_channel, WIFI_SECOND_CHAN_NONE);
    last_channel_switch = millis();
    
    Serial.printf("Hopped to Channel: %d\n", current_channel);
  }
}