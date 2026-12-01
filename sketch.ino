#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <WiFi.h> // WiFi library

// Display settings
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

// Pin definitions
const int relayPin = 4;  // Relay connected to pin 4
const int buttonPin = 5; // Push button connected to pin 5

// Variable to store relay state
bool relayState = false; 

// Wi-Fi credentials
const char* ssid = "Wokwi-GUEST"; // Simulator default Wi-Fi
const char* password = "";

// Create web server on port 80
WiFiServer server(80);

void setup() {
  Serial.begin(115200);
  
  // Initialize I2C display on pins 8 and 9
  Wire.begin(8, 9);
  
  // Configure pins
  pinMode(relayPin, OUTPUT);
  pinMode(buttonPin, INPUT_PULLUP); 
  
  // Turn off relay initially (Active LOW)
  digitalWrite(relayPin, HIGH); 

  // Initialize OLED display
  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
    for(;;);
  }
  
  updateDisplay();

  // --- Connect to Wi-Fi ---
  Serial.print("Connecting to WiFi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nWiFi connected.");
  Serial.print("IP Address: ");
  Serial.println(WiFi.localIP()); // IP address to open in browser
  
  server.begin(); // Start web server
}

void loop() {
  // --- 1. Physical button control ---
  if (digitalRead(buttonPin) == LOW) {
    relayState = !relayState; 
    digitalWrite(relayPin, relayState ? LOW : HIGH);
    updateDisplay(); 
    delay(500); 
  }

  // --- 2. Web interface control ---
  WiFiClient client = server.available(); 
  if (client) {
    String request = client.readStringUntil('\r');
    
    // Check if request has /ON
    if (request.indexOf("/ON") != -1) {
      relayState = true;
      digitalWrite(relayPin, LOW); 
      updateDisplay();
    }
    // Check if request has /OFF
    else if (request.indexOf("/OFF") != -1) {
      relayState = false;
      digitalWrite(relayPin, HIGH); 
      updateDisplay();
    }

    // Send HTML page to browser
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();
    client.println("<!DOCTYPE HTML><html>");
    client.println("<head><meta name=\"viewport\" content=\"width=device-width, initial-scale=1\">");
    client.println("<style>html { font-family: Helvetica; display: inline-block; margin: 0px auto; text-align: center;}</style></head>");
    client.println("<body><h1>Nex 37 - Web Control</h1>");
    
    if (relayState) {
      client.println("<p>Device is currently: <b>ON</b></p>");
    } else {
      client.println("<p>Device is currently: <b>OFF</b></p>");
    }
    
    client.println("<p><a href=\"/ON\"><button style=\"padding:20px; font-size:30px;\">TURN ON</button></a></p>");
    client.println("<p><a href=\"/OFF\"><button style=\"padding:20px; font-size:30px;\">TURN OFF</button></a></p>");
    client.println("</body></html>");
    
    delay(1);
    client.stop(); 
  }
}

// Function to update OLED screen
void updateDisplay() {
  display.clearDisplay();
  display.setTextSize(2);
  display.setTextColor(WHITE);
  display.setCursor(10, 10);
  display.println("NEX 37");
  
  display.setTextSize(1);
  display.setCursor(10, 40);
  display.print("Status: ");
  
  if (relayState) {
    display.println("ON");
    display.println("Device is active");
  } else {
    display.println("OFF");
    display.println("Device is idle");
  }
  
  display.display();
}
