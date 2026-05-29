#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include "DHT.h"
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <LittleFS.h>
#include <ESPAsyncTCP.h>
#include <ESPAsyncWebServer.h>

const char* ssid = "Mi9T Pro";
const char* password = "10320137";
const char* serverName = "http://192.168.206.247:3001/api/data";

#define DHTPIN 14 
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 32
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1);

#define MAX_LOG_SIZE 102400

String pcData = "";
int cpuTemp = 0;
int gpuTemp = 0;
float roomTemp = 0.0;
float humidity = 0.0;

unsigned long lastDisplayUpdate = 0;
unsigned long lastServerUpdate = 0;
unsigned long lastSensorRead = 0;
unsigned long lastFlashWrite = 0;
int displayState = 0; 

AsyncWebServer server(80);
const char* LOG_FILE_PATH = "/access_logs.csv";
const char* LOG_FILE_OLD = "/access_logs_old.csv";
const char* CSV_HEADER = "timestamp_ms,cpuTemp,gpuTemp,roomTemp,humidity";
String lastFlashError = "None";
bool isFSReady = false;

void initLogFile() {
  if (!LittleFS.exists(LOG_FILE_PATH) || LittleFS.open(LOG_FILE_PATH, "r").size() == 0) {
    File file = LittleFS.open(LOG_FILE_PATH, "w");
    if (file) {
      file.println(CSV_HEADER);
      file.close();
      Serial.println("Created new CSV file with header.");
    }
  }
}

void setupWebEndpoints() {
  server.on("/flash-logs.csv", HTTP_GET, [](AsyncWebServerRequest *request){
    if (LittleFS.exists(LOG_FILE_PATH)) {
      request->send(LittleFS, LOG_FILE_PATH, "text/csv");
    } else {
      request->send(404, "text/plain", "Log file not found");
    }
  });

  server.on("/download-flash-logs", HTTP_GET, [](AsyncWebServerRequest *request){
    if (LittleFS.exists(LOG_FILE_PATH)) {
      request->send(LittleFS, LOG_FILE_PATH, "text/csv", true);
    } else {
      request->send(404, "text/plain", "Log file not found");
    }
  });

  server.on("/clear-flash-logs", HTTP_POST, [](AsyncWebServerRequest *request){
    LittleFS.remove(LOG_FILE_PATH);
    initLogFile();
    request->send(200, "text/plain", "Logs cleared and header recreated");
  });

  server.on("/flash-logs", HTTP_GET, [](AsyncWebServerRequest *request){
    String html = "<html><head><meta charset='UTF-8'><style>table{border-collapse:collapse;width:100%;}th,td{border:1px solid #ddd;padding:8px;text-align:left;}th{background-color:#f2f2f2;}</style></head><body>";
    html += "<h2>Локальні логи моніторингу</h2><table id='logTable'></table>";
    html += "<script>fetch('/flash-logs.csv').then(r=>r.text()).then(csv=>{";
    html += "let rows=csv.split('\\n');let t='';";
    html += "rows.forEach((r,i)=>{if(r.trim()!==''){t+='<tr>'+r.split(',').map(c=>i==0?'<th>'+c+'</th>':'<td>'+c+'</td>').join('')+'</tr>';}});";
    html += "document.getElementById('logTable').innerHTML=t;});</script></body></html>";
    request->send(200, "text/html", html);
  });

  server.on("/debug", HTTP_GET, [](AsyncWebServerRequest *request){
    String debugInfo = "FS Mounted: " + String(isFSReady ? "Yes" : "No") + "\n";
    debugInfo += "Log Path: " + String(LOG_FILE_PATH) + "\n";
    if (LittleFS.exists(LOG_FILE_PATH)) {
      File file = LittleFS.open(LOG_FILE_PATH, "r");
      debugInfo += "File Size: " + String(file.size()) + " bytes\n";
      file.close();
    }
    debugInfo += "Last Write Status: " + lastFlashError + "\n";
    request->send(200, "text/plain", debugInfo);
  });
}

void setup() {
  Serial.begin(115200);
  dht.begin();

  if (!LittleFS.begin()) {
    Serial.println("LittleFS Mount Failed");
  } else {
    isFSReady = true;
    initLogFile();
  }

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    Serial.println(F("SSD1306 allocation failed"));
  }
  
  display.clearDisplay();
  display.setTextSize(1);
  display.setTextColor(SSD1306_WHITE);
  display.setCursor(0, 10);
  display.print("Connecting Wi-Fi...");
  display.display();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }
  
  display.clearDisplay();
  display.setCursor(0, 10);
  display.print("Wi-Fi Connected!");
  display.display();
  delay(1000);
  
  setupWebEndpoints();
  server.begin();
  
  Serial.print("Web Server ready! IP address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  readPCData();
  readSensors();
  updateDisplay();
  sendDataToServer();
  saveDataToFlash();
}

void readPCData() {
  if (Serial.available() > 0) {
    pcData = Serial.readStringUntil('\n');
    int cpuIndex = pcData.indexOf("CPU:");
    int gpuIndex = pcData.indexOf("GPU:");
    int pipeIndex = pcData.indexOf("|");
    
    if (cpuIndex != -1 && gpuIndex != -1) {
      cpuTemp = pcData.substring(cpuIndex + 4, pipeIndex).toInt();
      gpuTemp = pcData.substring(gpuIndex + 4).toInt();
    }
  }
}

void readSensors() {
  if (millis() - lastSensorRead > 2000) {
    humidity = dht.readHumidity();
    roomTemp = dht.readTemperature();
    lastSensorRead = millis();
  }
}

void sendDataToServer() {
  if (millis() - lastServerUpdate > 5000) {
    if (WiFi.status() == WL_CONNECTED && !isnan(roomTemp)) {
      WiFiClient client;
      HTTPClient http;
      http.begin(client, serverName);
      http.addHeader("Content-Type", "application/json");
      String httpRequestData = "{\"cpuTemp\":" + String(cpuTemp) + 
                               ",\"gpuTemp\":" + String(gpuTemp) + 
                               ",\"roomTemp\":" + String(roomTemp) + 
                               ",\"humidity\":" + String(humidity) + "}";
      http.POST(httpRequestData);
      http.end();
    }
    lastServerUpdate = millis();
  }
}

void saveDataToFlash() {
  if (millis() - lastFlashWrite > 10000) { 
    if (!isnan(roomTemp) && isFSReady) {
      
      File file = LittleFS.open(LOG_FILE_PATH, "r");
      if (file && file.size() > MAX_LOG_SIZE) {
        file.close();
        if (LittleFS.exists(LOG_FILE_OLD)) {
          LittleFS.remove(LOG_FILE_OLD);
        }
        LittleFS.rename(LOG_FILE_PATH, LOG_FILE_OLD);
        initLogFile();
      } else if (file) {
        file.close();
      }
      
      File appendFile = LittleFS.open(LOG_FILE_PATH, "a");
      if (appendFile) {
        String logLine = String(millis()) + "," + String(cpuTemp) + "," + String(gpuTemp) + "," + String(roomTemp) + "," + String(humidity);
        appendFile.println(logLine);
        appendFile.close();
        lastFlashError = "OK";
      } else {
        lastFlashError = "ERROR";
      }
    }
    lastFlashWrite = millis();
  }
}

void updateDisplay() {
  if (millis() - lastDisplayUpdate > 3000) {
    display.clearDisplay();
    display.setTextSize(2);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 8);
    
    switch(displayState) {
      case 0:
        display.print("CPU: "); display.print(cpuTemp); display.print("C");
        break;
      case 1:
        display.print("GPU: "); display.print(gpuTemp); display.print("C");
        break;
      case 2:
        display.print("ROOM: "); 
        if(!isnan(roomTemp)) { display.print(roomTemp, 1); display.print("C"); }
        else { display.print("ERR"); }
        break;
      case 3:
        display.print("HUM: "); 
        if(!isnan(humidity)) { display.print(humidity, 1); display.print("%"); }
        else { display.print("ERR"); }
        break;
    }
    
    display.display();
    displayState++;
    if (displayState > 3) displayState = 0; 
    lastDisplayUpdate = millis();
  }
}