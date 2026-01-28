#include <ESP8266WiFi.h>

const char* ssid = "Magesh";
const char* password = "jayakumar";

WiFiServer server(80);

// --- PIN DEFINITIONS (Adjust these to match your wiring) ---
// Note: You need 6 pins for 6 distinct actions. 
// If using NodeMCU: 5=D1, 4=D2, 0=D3, 2=D4, 14=D5, 12=D6
const int pinForward = 5; 
const int pinBack    = 4;
const int pinLeft    = 0;
const int pinRight   = 2;      // Added pin
const int pinB_Up    = 14;     // Added pin (Bucket)
const int pinB_Down  = 12;     // Added pin (Bucket)

String currentStatus = "IDLE"; // To track what is happening for the screen

void setup() {
  Serial.begin(115200);
  delay(10);

  // Initialize all pins as outputs
  pinMode(pinForward, OUTPUT);
  pinMode(pinBack, OUTPUT);
  pinMode(pinLeft, OUTPUT);
  pinMode(pinRight, OUTPUT);
  pinMode(pinB_Up, OUTPUT);
  pinMode(pinB_Down, OUTPUT);

  // Turn everything OFF initially
  stopAll();

  // Connect to WiFi network
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.println("WiFi connected");

  // Start the server
  server.begin();
  Serial.println("Server started");

  // Print the IP address
  Serial.print("Use this URL to connect: ");
  Serial.print("http://");
  Serial.print(WiFi.localIP());
  Serial.println("/");
}

void stopAll() {
  digitalWrite(pinForward, LOW);
  digitalWrite(pinBack, LOW);
  digitalWrite(pinLeft, LOW);
  digitalWrite(pinRight, LOW);
  digitalWrite(pinB_Up, LOW);
  digitalWrite(pinB_Down, LOW);
}

void loop() {
  // Check if a client has connected
  WiFiClient client = server.available();
  if (!client) {
    return;
  }

  // Wait until the client sends some data
  while(!client.available()){
    delay(1);
  }

  // Read the first line of the request
  String request = client.readStringUntil('\r');
  Serial.println(request);
  client.flush();

  // --- CONTROL LOGIC ---
  // We use "else if" here so we don't activate opposing motors at once

  if (request.indexOf("/forward") > 0)  {
    stopAll(); // Safety first
    digitalWrite(pinForward, HIGH);
    currentStatus = "MOVING FORWARD";
  }
  else if (request.indexOf("/backward") > 0)  {
    stopAll();
    digitalWrite(pinBack, HIGH);
    currentStatus = "MOVING BACKWARD";
  }
  else if (request.indexOf("/left") > 0)  {
    stopAll();
    digitalWrite(pinLeft, HIGH);
    currentStatus = "TURNING LEFT";
  }
  else if (request.indexOf("/right") > 0)  {
    stopAll();
    digitalWrite(pinRight, HIGH);
    currentStatus = "TURNING RIGHT";
  }
  else if (request.indexOf("/bucketup") > 0)  {
    // Usually you can move AND move bucket, so we might not stopAll() here depending on your preference.
    // For safety in this code, I will stop drive motors before moving bucket.
    stopAll();
    digitalWrite(pinB_Up, HIGH);
    currentStatus = "BUCKET UP";
  }
  else if (request.indexOf("/bucketdown") > 0)  {
    stopAll();
    digitalWrite(pinB_Down, HIGH);
    currentStatus = "BUCKET DOWN";
  }
  else if (request.indexOf("/stop") > 0) {
    stopAll();
    currentStatus = "STOPPED";
  }

  // --- HTML RESPONSE ---
  client.println("HTTP/1.1 200 OK");
  client.println("Content-Type: text/html");
  client.println(""); 
  client.println("<!DOCTYPE HTML>");
  client.println("<html>");
  
  // --- HEAD & CSS STYLING ---
  client.println("<head>");
  client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>"); // Make it work on mobile
  client.println("<style>");
  client.println("body { font-family: 'Arial Black', Gadget, sans-serif; background-color: #2c2c2c; color: #ffcc00; text-align: center; margin: 0; }");
  client.println("h1 { border-bottom: 5px solid #ffcc00; padding: 10px; background-color: #000; margin-top: 0; }");
  client.println(".panel { display: inline-block; background-color: #1a1a1a; padding: 20px; border: 3px solid #ffcc00; border-radius: 10px; margin: 10px; }");
  client.println(".btn { background-color: #ffcc00; border: 2px solid #000; color: black; padding: 15px 25px; text-align: center; text-decoration: none; display: inline-block; font-size: 18px; margin: 5px; cursor: pointer; border-radius: 5px; font-weight: bold; width: 120px; }");
  client.println(".btn:active { background-color: #e6b800; transform: translateY(2px); }");
  client.println(".stop-btn { background-color: #cc0000; color: white; border: 2px solid white; width: 90%; }");
  client.println(".status { font-size: 20px; color: #fff; margin-bottom: 10px; }");
  client.println("</style>");
  client.println("</head>");
  
  // --- BODY ---
  client.println("<body>");
  client.println("<h1>SITE CONTROLLER</h1>");
  
  client.println("<div class='status'>STATUS: " + currentStatus + "</div>");

  // MOVEMENT PANEL
  client.println("<div class='panel'>");
  client.println("<h3>TRACKS</h3>");
  client.println("<a href=\"/forward\"><button class='btn'>FORWARD</button></a><br>");
  client.println("<a href=\"/left\"><button class='btn'>LEFT</button></a>");
  client.println("<a href=\"/right\"><button class='btn'>RIGHT</button></a><br>");
  client.println("<a href=\"/backward\"><button class='btn'>REVERSE</button></a>");
  client.println("</div>");

  // BUCKET PANEL
  client.println("<div class='panel'>");
  client.println("<h3>BUCKET</h3>");
  client.println("<a href=\"/bucketup\"><button class='btn'>LIFT UP</button></a><br><br>");
  client.println("<a href=\"/bucketdown\"><button class='btn'>DROP DN</button></a>");
  client.println("</div>");

  client.println("<br>");
  
  // EMERGENCY STOP
  client.println("<div class='panel' style='border-color: red;'>");
  client.println("<a href=\"/stop\"><button class='btn stop-btn'>EMERGENCY STOP</button></a>");
  client.println("</div>");

  client.println("</body>");
  client.println("</html>"); 
  
  delay(1);
  Serial.println("Client disconnected");
}