#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(D8, D3);  // CE, CSN

const uint8_t num_channels = 126;
uint8_t values[126];

void setup() {
    Serial.begin(115200);
    while (!Serial) delay(10);
    
    Serial.println("\n=== nRF24L01+ RC Protocol Scanner ===\n");
    
    radio.begin();
    radio.setAutoAck(false);
    radio.setPALevel(RF24_PA_MAX);
    radio.setDataRate(RF24_1MBPS);
    
    Serial.println("Radio initialized");
    Serial.println("Scanning for active channels...\n");
}

void print_channel_activity() {
    // Scan all channels quickly
    for (uint8_t i = 0; i < num_channels; i++) {
        values[i] = 0;
    }
    
    // Multiple passes for better accuracy
    for (uint8_t pass = 0; pass < 20; pass++) {
        for (uint8_t i = 0; i < num_channels; i++) {
            radio.setChannel(i);
            radio.startListening();
            delayMicroseconds(128);
            
            if (radio.testCarrier()) {
                values[i]++;
            }
            
            radio.stopListening();
        }
    }
    
    // Print histogram
    Serial.println("Channel Activity (0-125):");
    Serial.println("Ch | Activity");
    Serial.println("---|------------------");
    
    for (uint8_t i = 0; i < num_channels; i++) {
        if (values[i] > 0) {
            Serial.print(i);
            if (i < 10) Serial.print("  | ");
            else if (i < 100) Serial.print(" | ");
            else Serial.print("| ");
            
            // Print bar graph
            for (uint8_t j = 0; j < values[i]; j++) {
                Serial.print("█");
            }
            Serial.print(" (");
            Serial.print(values[i]);
            Serial.println(")");
        }
    }
    
    // Identify most active channel
    uint8_t max_activity = 0;
    uint8_t best_channel = 0;
    for (uint8_t i = 0; i < num_channels; i++) {
        if (values[i] > max_activity) {
            max_activity = values[i];
            best_channel = i;
        }
    }
    
    if (max_activity > 0) {
        Serial.print("\n*** Best channel: ");
        Serial.print(best_channel);
        Serial.print(" (activity: ");
        Serial.print(max_activity);
        Serial.println(" / 20) ***\n");
    } else {
        Serial.println("\nNo activity detected. Is transmitter on?\n");
    }
}

void promiscuous_listen(uint8_t channel, uint16_t duration_ms) {
    Serial.print("=== Promiscuous mode on channel ");
    Serial.print(channel);
    Serial.println(" ===\n");
    
    // Configure promiscuous mode (Travis Goodspeed technique)
    radio.setChannel(channel);
    radio.setAutoAck(false);
    radio.setDataRate(RF24_1MBPS);  // Try 1Mbps first
    
    // Set illegal address length to trigger on preamble
    // Address: 0x00 + 0x55 (for 0-start addresses) or 0x00 + 0xAA (for 1-start)
    uint8_t promisc_addr_0[2] = {0x00, 0x55};
    uint8_t promisc_addr_1[2] = {0x00, 0xAA};
    
    // Disable CRC
    radio.disableCRC();
    
    uint8_t payload[32];
    unsigned long start = millis();
    uint16_t packet_count = 0;
    
    // Try both preamble patterns
    for (uint8_t pattern = 0; pattern < 2; pattern++) {
        if (pattern == 0) {
            radio.openReadingPipe(1, (uint64_t)0x0055);
            Serial.println("Listening for 0x55 preamble (address starts with 0)...");
        } else {
            radio.openReadingPipe(1, (uint64_t)0x00AA);
            Serial.println("Listening for 0xAA preamble (address starts with 1)...");
        }
        
        radio.startListening();
        
        while (millis() - start < duration_ms / 2) {
            if (radio.available()) {
                uint8_t len = 32;  // Read max payload
                radio.read(payload, len);
                
                packet_count++;
                
                Serial.print("PKT#");
                Serial.print(packet_count);
                Serial.print(" [");
                Serial.print(len);
                Serial.print("]: ");
                
                // Print hex
                for (uint8_t i = 0; i < len; i++) {
                    if (payload[i] < 0x10) Serial.print("0");
                    Serial.print(payload[i], HEX);
                    Serial.print(" ");
                }
                
                Serial.print(" | ASCII: ");
                // Print ASCII (if printable)
                for (uint8_t i = 0; i < len; i++) {
                    if (payload[i] >= 32 && payload[i] <= 126) {
                        Serial.print((char)payload[i]);
                    } else {
                        Serial.print(".");
                    }
                }
                Serial.println();
            }
            yield();
        }
        
        radio.stopListening();
    }
    
    Serial.print("\nTotal packets captured: ");
    Serial.println(packet_count);
    Serial.println();
}

void loop() {
    Serial.println("\n*** Press any key + Enter to scan ***");
    while (!Serial.available()) delay(100);
    while (Serial.available()) Serial.read();  // Clear buffer
    
    // Step 1: Find active channel
    print_channel_activity();
    
    delay(1000);
    
    // Step 2: Listen in promiscuous mode on most active channel
    uint8_t max_activity = 0;
    uint8_t best_channel = 0;
    
    for (uint8_t i = 0; i < num_channels; i++) {
        if (values[i] > max_activity) {
            max_activity = values[i];
            best_channel = i;
        }
    }
    
    if (max_activity > 5) {  // Only listen if significant activity
        Serial.println("Starting promiscuous capture...");
        Serial.println("Move the joysticks on your transmitter!\n");
        delay(2000);
        
        promiscuous_listen(best_channel, 10000);  // Listen for 10 seconds
    }
    
    Serial.println("\n=== Scan complete ===\n");
    delay(2000);
}