#define BLYNK_TEMPLATE_ID "TMPL3vfVTKr6y"
#define BLYNK_TEMPLATE_NAME "SMART STREET LIGHT"
#define BLYNK_AUTH_TOKEN "fOUW496Dg89BNNlXSkryp0VBXwlj1Frq"

#include <WiFi.h>
#include <BlynkSimpleEsp32.h>

char ssid[] = "vivo Y39 5G";
char pass[] = "baranee@2008";

// --- PINS & THRESHOLDS ---
const int sensors[] = {34, 35, 32, 33, 26, 27, 16, 17, 14, 23, 36, 39};
const int pwr[]     = {4, 15, 13, 2, 5, 12, 18, 19, 21, 22, 25, 25};
int thresholds[] = {2200, 2200, 2200, 2800, 1500, 2600, 0, 0, 0, 0, 3500, 2500}; 

// Trackers
int street_on[3] = {0,0,0};
int notified[12] = {0,0,0,0,0,0,0,0,0,0,0,0};
BlynkTimer timer;

// Switches
BLYNK_WRITE(V13) { street_on[0] = param.asInt(); for(int i=0; i<4; i++) digitalWrite(pwr[i], street_on[0]); }
BLYNK_WRITE(V14) { street_on[1] = param.asInt(); for(int i=4; i<8; i++) digitalWrite(pwr[i], street_on[1]); }
BLYNK_WRITE(V15) { street_on[2] = param.asInt(); for(int i=8; i<12; i++) digitalWrite(pwr[i], street_on[2]); }

void setup() {
  Serial.begin(115200); // Initialize the Serial Monitor
  for(int i=0; i<12; i++) { pinMode(sensors[i], INPUT); pinMode(pwr[i], OUTPUT); }
  Blynk.begin(BLYNK_AUTH_TOKEN, ssid, pass);
  timer.setInterval(2000L, checkAllHardware); // Runs every 2 seconds
}

void loop() { 
  Blynk.run(); 
  timer.run(); 
}

void checkAllHardware() {
  String allFailingLights = ""; 
  int newFaults = 0;
  int totalFaults = 0;
  
  // Adding a separator line just for an easier reading experience in the Serial Monitor
  Serial.println("--- Checking Sensors ---");

  for(int i=0; i<12; i++) {
    int street = i / 4;
    int status = 1; // Default to working (1)

    // Only check if the switch for this street is turned ON
    if (street_on[street] == 1) {
       
       Serial.print("Street " + String(street+1) + " Light " + String((i%4)+1) + " -> ");
       
       // Read Sensor
              // Read Sensor
       if (sensors[i] == 16 || sensors[i] == 17 || sensors[i] == 23 || sensors[i] == 26 || sensors[i] == 27 || sensors[i] == 14) {
          int val = digitalRead(sensors[i]);
          
          // SPECIAL CASE FOR PIN 14:
          if (sensors[i] == 14) {
             // For pin 14, a reading of 0 means the light is ON (OK)
             status = (val == 0) ? 1 : 0;
          } 
          // NORMAL CASE FOR ALL OTHER PINS:
          else {
             // For other pins, a reading of 1 means the light is ON (OK)
             status = val; 
          }
          
          Serial.println("Digital Value: " + String(val) + " | Status: " + (status ? "OK" : "FAULT"));
       } else {
          int val = analogRead(sensors[i]);
          status = (val >= thresholds[i]);
          Serial.println("Analog Value: " + String(val) + " | Threshold: " + String(thresholds[i]) + " | Status: " + (status ? "OK" : "FAULT"));
       }


       // Look at CURRENT status
       if (status == 0) {
          
          // ADD EVERY broken light to the master list
          if (totalFaults > 0) allFailingLights += ", "; // Add a comma before the next item
          allFailingLights += "Street " + String(street+1) + " Light " + String((i%4)+1);
          totalFaults++;

          // Check if this is a NEWly discovered failure to trigger a notification
          if (notified[i] == 0) {
             notified[i] = 1; // Mark as notified
             newFaults++;
          }
       } 
       // If it is working again, reset the notification flag
       else if (status == 1) {
          notified[i] = 0; 
       }
    }
    
    // Update the Blynk Web Dashboard virtual pin for this status LED
    Blynk.virtualWrite(i + 1, status);
  }

  // If ANY completely new fault was found during this 2-second check, 
  // send one combined notification containing the list of ALL currently broken lights.
  if (newFaults > 0) {
     Serial.println("⚠️ BLYNK NOTIFICATION SENT: " + allFailingLights);
     Blynk.logEvent("led_fault", "⚠️ FAILED: " + allFailingLights);
  }
  Serial.println("------------------------\n");
}
