#include "esp_wifi.h"

// This function handles the packets the ESP32 "sees"
void sniffer_callback(void* buf, wifi_promiscuous_pkt_type_t type) {
  wifi_promiscuous_pkt_t *pkt = (wifi_promiscuous_pkt_t *)buf;
  
  // The payload starts after the header
  uint8_t *payload = pkt->payload;
  
  // RSSI (Received Signal Strength) - closer to 0 is stronger
  signed int rssi = pkt->rx_ctrl.rssi;

  // Extract Source MAC Address (standard offset for Data/Management frames)
  // Usually starts at the 10th byte of the payload
  Serial.printf("RSSI: %d | Type: %d | Source: %02X:%02X:%02X:%02X:%02X:%02X\n", 
                rssi, type, 
                payload[10], payload[11], payload[12], 
                payload[13], payload[14], payload[15]);
}

void setup() {
  Serial.begin(115200);
  
  // Initialize Wi-Fi in Station Mode first
  wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
  esp_wifi_init(&cfg);
  esp_wifi_set_storage(WIFI_STORAGE_RAM);
  esp_wifi_set_mode(WIFI_MODE_STA);
  esp_wifi_start();

  // Enable Promiscuous (Monitor) Mode
  esp_wifi_set_promiscuous(true);
  esp_wifi_set_promiscuous_rx_cb(&sniffer_callback);
  
  Serial.println("Monitor Mode Started. Scanning for packets...");
}

void loop() {
  // Nothing needed here; the callback handles the heavy lifting
}