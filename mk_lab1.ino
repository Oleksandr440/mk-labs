#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const uint8_t buttonPin = 15;
const uint8_t led1 = 13;
const uint8_t led2 = 0;
const uint8_t led3 = 2;

const char* ssid = "Mi9T Pro";
const char* password = "10320137";

ESP8266WebServer server(80);

volatile bool directionForward = true;
volatile unsigned long lastInterruptTime = 0;

unsigned long previousMillis = 0;
const long interval = 500;
int currentLed = 0;

void ICACHE_RAM_ATTR handleButtonDoubleClick() {
  unsigned long interruptTime = millis();
  
  if (interruptTime - lastInterruptTime > 200) {
    if (interruptTime - lastInterruptTime < 600) {
      directionForward = !directionForward;
      lastInterruptTime = 0;
    } else {
      lastInterruptTime = interruptTime;
    }
  }
}

void handleRoot() {
  String html = R"rawliteral(
    <!DOCTYPE html><html>
    <head>
      <meta charset="utf-8">
      <meta name="viewport" content="width=device-width, initial-scale=1, maximum-scale=1, user-scalable=no">
      <title>ESP8266 LED Controller</title>
      <style>
        body { font-family: Arial, sans-serif; text-align: center; margin-top: 50px; background-color: #f0f0f0; }
        button { 
          padding: 20px 40px; 
          font-size: 20px; 
          cursor: pointer; 
          border-radius: 10px; 
          background-color: #007BFF; 
          color: white; 
          border: none; 
          touch-action: manipulation; 
          user-select: none; 
          -webkit-user-select: none;
        }
        button:active { background-color: #0056b3; }
      </style>
    </head>
    <body>
      <h1>Керування світлодіодами</h1>
      <button onclick="checkDoubleClick()">2Click</button>
      <p id="status"></p>
      <script>
        let lastClickTime = 0;
        
        function checkDoubleClick() {
          let currentTime = new Date().getTime();
          
          if (currentTime - lastClickTime < 400) { 
            fetch('/toggle').then(response => {
              if(response.ok) {
                document.getElementById('status').innerText = "Напрямок змінено";
                setTimeout(() => document.getElementById('status').innerText = "", 2000);
              }
            });
            lastClickTime = 0;
          } else {
            lastClickTime = currentTime;
          }
        }
      </script>
    </body>
    </html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

void handleToggle() {
  directionForward = !directionForward;
  server.send(200, "text/plain", "OK");
}

void setup() {
  Serial.begin(115200);

  pinMode(led1, OUTPUT);
  pinMode(led2, OUTPUT);
  pinMode(led3, OUTPUT);

  pinMode(buttonPin, INPUT);
  
attachInterrupt(digitalPinToInterrupt(buttonPin), handleButtonDoubleClick, RISING);

  WiFi.begin(ssid, password);
  Serial.print("Підключення до Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  
  Serial.println("\nПідключено");
  Serial.print("IP адреса: ");
  Serial.println(WiFi.localIP());

  server.on("/", HTTP_GET, handleRoot);
  server.on("/toggle", HTTP_GET, handleToggle);
  
  server.begin();
  Serial.println("Вебсервер запущено");
}

void loop() {
  server.handleClient();

  unsigned long currentMillis = millis();
  
  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    digitalWrite(led1, LOW);
    digitalWrite(led2, LOW);
    digitalWrite(led3, LOW);

    if (currentLed == 0) digitalWrite(led1, HIGH);
    else if (currentLed == 1) digitalWrite(led2, HIGH);
    else if (currentLed == 2) digitalWrite(led3, HIGH);

    if (directionForward) {
      currentLed++;
      if (currentLed > 2) currentLed = 0;
    } else {
      currentLed--;
      if (currentLed < 0) currentLed = 2;
    }
  }
}