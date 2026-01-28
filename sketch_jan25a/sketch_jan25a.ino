#include <SPI.h>
#include <nRF24L01.h>
#include <RF24.h>

RF24 radio(D8, D3);  // CE, CSN

const uint8_t num_channels = 126;
uint8_t values[126];

void setup() {
    Serial.begin(9600);
    while (!Serial) delay(10);
    
    Serial.println("\n=== nRF24L01+ RC Protocol Scanner ===\n");
    
    if (!radio.begin()) {
        Serial.println("ERROR: Radio not responding!");
        Serial.println("Check wiring:");
        Serial.println("  nRF24    NodeMCU");
        Serial.println("  VCC   -> 3.3V");
        Serial.println("  GND   -> GND");
        Serial.println("  CE    -> D8");
        Serial.println("  CSN   -> D3");
        Serial.println("  SCK   -> D5");
        Serial.println("  MOSI  -> D7");
        Serial.println("  MISO  -> D6");
        while(1) delay(1000);
    }
    
    radio.setAutoAck(false);
    radio.setPALevel(RF24_PA_LOW);
    
    Serial.println("Radio OK!");
    Serial.println("\nTrying all data rates...\n");
}

void scan_at_datarate(rf24_datarate_e rate, const char* rate_name) {
    radio.setDataRate(rate);
    
    Serial.print("=== Scanning at ");
    Serial.print(rate_name);
    Serial.println(" ===");
    
    // Clear values
    for (uint8_t i = 0; i < num_channels; i++) {
        values[i] = 0;
    }
    
    // Quick scan - 10 passes
    for (uint8_t pass = 0; pass < 10; pass++) {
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
    
    // Print results
    bool found_any = false;
    for (uint8_t i = 0; i < num_channels; i++) {
        if (values[i] > 0) {
            found_any = true;
            Serial.print("Ch ");
            Serial.print(i);
            Serial.print(": ");
            for (uint8_t j = 0; j < values[i]; j++) {
                Serial.print("█");
            }
            Serial.print(" (");
            Serial.print(values[i]);
            Serial.println(")");
        }
    }
    
    if (!found_any) {
        Serial.println("No activity detected");
    }
    
    Serial.println();
}

void promiscuous_listen_simple(uint8_t channel, rf24_datarate_e rate) {
    Serial.print("Promiscuous listen - Ch ");
    Serial.print(channel);
    Serial.println(" (10 sec)");
    Serial.println("MOVE YOUR JOYSTICKS NOW!\n");
    
    radio.setChannel(channel);
    radio.setDataRate(rate);
    radio.setAutoAck(false);
    radio.disableCRC();
    
    // Try 0x55 preamble
    radio.openReadingPipe(1, 0x0055555555LL);
    radio.startListening();
    
    uint8_t payload[32];
    unsigned long start = millis();
    uint16_t count = 0;
    
    while (millis() - start < 10000) {
        if (radio.available()) {
            uint8_t len = 32;
            radio.read(payload, len);
            
            count++;
            Serial.print("PKT ");
            Serial.print(count);
            Serial.print(": ");
            
            for (uint8_t i = 0; i < len; i++) {
                if (payload[i] < 0x10) Serial.print("0");
                Serial.print(payload[i], HEX);
                Serial.print(" ");
            }
            Serial.println();
        }
        yield();
    }
    
    radio.stopListening();
    
    if (count == 0) {
        Serial.println("No packets captured");
        Serial.println("Try 0xAA preamble...\n");
        
        // Try 0xAA preamble
        radio.openReadingPipe(1, 0x00AAAAAAAAAA);
        radio.startListening();
        
        start = millis();
        while (millis() - start < 10000) {
            if (radio.available()) {
                uint8_t len = 32;
                radio.read(payload, len);
                
                count++;
                Serial.print("PKT ");
                Serial.print(count);
                Serial.print(": ");
                
                for (uint8_t i = 0; i < len; i++) {
                    if (payload[i] < 0x10) Serial.print("0");
                    Serial.print(payload[i], HEX);
                    Serial.print(" ");
                }
                Serial.println();
            }
            yield();
        }
        radio.stopListening();
    }
    
    Serial.print("\nTotal: ");
    Serial.print(count);
    Serial.println(" packets\n");
}

void loop() {
    Serial.println("Press any key + Enter to scan");
    while (!Serial.available()) delay(100);
    while (Serial.available()) Serial.read();
    
    // Try all three data rates
    scan_at_datarate(RF24_250KBPS, "250KBPS");
    delay(500);
    
    scan_at_datarate(RF24_1MBPS, "1MBPS");
    delay(500);
    
    scan_at_datarate(RF24_2MBPS, "2MBPS");
    delay(500);
    
    // Find noisiest overall
    uint8_t max_val = 0;
    uint8_t noisiest = 0;
    
    for (uint8_t i = 0; i < num_channels; i++) {
        if (values[i] > max_val) {
            max_val = values[i];
            noisiest = i;
        }
    }
    
    if (max_val > 0) {
        Serial.print("*** Noisiest: Channel ");
        Serial.print(noisiest);
        Serial.println(" ***\n");
        
        // Try promiscuous mode at all data rates
        Serial.println("Trying promiscuous capture...\n");
        
        promiscuous_listen_simple(noisiest, RF24_1MBPS);
        delay(1000);
        
        Serial.println("Trying 2MBPS...\n");
        promiscuous_listen_simple(noisiest, RF24_2MBPS);
        delay(1000);
        
        Serial.println("Trying 250KBPS...\n");
        promiscuous_listen_simple(noisiest, RF24_250KBPS);
    } else {
        Serial.println("*** NO ACTIVITY DETECTED ***");
        Serial.println("Is your transmitter ON?");
        Serial.println("Is it close to the receiver?");
    }
    
    Serial.println("\n=== Done ===\n");
    delay(2000);
}