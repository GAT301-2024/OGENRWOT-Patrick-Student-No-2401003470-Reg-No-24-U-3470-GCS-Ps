#include <WiFi.h>
#include <WebServer.h>
#include <DHT.h>

// WiFi Configuration
const char* ssid = "Infinix HOT 9";
const char* password = "755b32400613";

// Pin Definitions
#define DHTPIN 4
#define MOISTURE_PIN 34
#define PUMP_PIN 5
#define DHTTYPE DHT11

DHT dht(DHTPIN, DHTTYPE);
WebServer server(80);

// System Variables
float humidity = 0;
float temperature = 0;
int moisture = 0;
int moisturePercent = 0;
bool pumpStatus = false;
bool autoMode = true;
const int dryValue = 650;
const int wetValue = 300;

void handleRoot();
void handleData();
void handleControl();
void handleTerms();
void handlePrivacy();
void readSensors();
void printNetworkInfo();

void setup() {
  Serial.begin(115200);
  delay(2000);  // Extended delay for serial initialization
  
  Serial.println("\n\nBooting Smart Irrigation System...");
  Serial.println("===================================");
  
  pinMode(PUMP_PIN, OUTPUT);
  digitalWrite(PUMP_PIN, LOW);
  dht.begin();
  
  // Connect to WiFi
  Serial.print("Connecting to: ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  
  int attempts = 0;
  while (WiFi.status() != WL_CONNECTED && attempts < 20) {
    delay(500);
    Serial.print(".");
    attempts++;
  }

  Serial.println();
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\nWiFi connected successfully!");
    Serial.print("Signal strength: ");
    Serial.print(WiFi.RSSI());
    Serial.println(" dBm");
  } else {
    Serial.println("\nWiFi connection failed!");
    Serial.println("Starting Access Point...");
    WiFi.mode(WIFI_AP);
    WiFi.softAP("SmartIrrigation", "12345678");
    Serial.println("AP Mode activated");
  }

  // Print network information
  printNetworkInfo();

  // Server setup
  server.on("/", handleRoot);
  server.on("/data", handleData);
  server.on("/control", handleControl);
  server.on("/terms", handleTerms);
  server.on("/privacy", handlePrivacy);
  
  server.begin();
  Serial.println("HTTP server started");
  Serial.println("===================================");
}

void loop() {
  server.handleClient();
  static unsigned long lastSensorRead = 0;
  
  if (millis() - lastSensorRead > 2000) {
    readSensors();
    lastSensorRead = millis();
    
    if (autoMode) {
      if (moisturePercent < 30) {
        digitalWrite(PUMP_PIN, HIGH);
        pumpStatus = true;
      } else if (moisturePercent > 60) {
        digitalWrite(PUMP_PIN, LOW);
        pumpStatus = false;
      }
    }
  }
}

void readSensors() {
  humidity = dht.readHumidity();
  temperature = dht.readTemperature();
  moisture = analogRead(MOISTURE_PIN);
  moisturePercent = constrain(map(moisture, dryValue, wetValue, 0, 100), 0, 100);
  
  if (isnan(humidity)) humidity = 0;
  if (isnan(temperature)) temperature = 0;
}

void printNetworkInfo() {
  Serial.println("\nNetwork Configuration:");
  Serial.println("----------------------");
  
  if (WiFi.getMode() == WIFI_AP) {
    Serial.print("AP SSID:     SmartIrrigation");
    Serial.print("\nAP Password: 12345678");
    Serial.print("\nAP IP:       ");
    Serial.println(WiFi.softAPIP());
  } else {
    Serial.print("Connected SSID: ");
    Serial.println(WiFi.SSID());
    Serial.print("Local IP:      ");
    Serial.println(WiFi.localIP());
  }
  
  Serial.println("\nDashboard Access:");
  Serial.print("=> Open browser to: http://");
  if (WiFi.getMode() == WIFI_AP) {
    Serial.print(WiFi.softAPIP());
  } else {
    Serial.print(WiFi.localIP());
  }
  Serial.println("/");
  Serial.println("----------------------");
}

void handleRoot() {
  String html = R"rawliteral(
  <!DOCTYPE html><html>
  <head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>Automated Smart Irrigation System</title>
    <link rel="stylesheet" href="https://cdnjs.cloudflare.com/ajax/libs/font-awesome/6.4.0/css/all.min.css">
    <style>
      :root {
        --primary: #2c3e50;
        --secondary: #3498db;
        --success: #27ae60;
        --danger: #e74c3c;
        --warning: #f39c12;
        --background: linear-gradient(135deg, #1a2a3a, #2a4a6a);
      }
      
      * {
        box-sizing: border-box;
        margin: 0;
        padding: 0;
      }
      
      body {
        font-family: 'Segoe UI', Tahoma, Geneva, Verdana, sans-serif;
        background: var(--background);
        color: #fff;
        line-height: 1.6;
        min-height: 100vh;
        padding: 20px;
      }
      
      .container {
        max-width: 1200px;
        margin: 0 auto;
      }
      
      header {
        text-align: center;
        padding: 25px 0;
        animation: fadeIn 1s;
      }
      
      header h1 {
        font-size: 2.5rem;
        margin-bottom: 10px;
        color: white;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      
      .connection-status {
        display: inline-block;
        padding: 8px 20px;
        border-radius: 30px;
        font-weight: bold;
        margin: 10px 0;
        background: rgba(255,255,255,0.2);
        backdrop-filter: blur(10px);
        color: white;
      }
      
      .status-connected {
        background: var(--success);
      }
      
      .status-ap {
        background: var(--warning);
      }
      
      .dashboard {
        display: grid;
        grid-template-columns: repeat(auto-fit, minmax(300px, 1fr));
        gap: 25px;
        margin-top: 20px;
      }
      
      .card {
        background: rgba(255, 255, 255, 0.12);
        border-radius: 20px;
        padding: 25px;
        box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        transition: transform 0.3s, box-shadow 0.3s;
        text-align: center;
        backdrop-filter: blur(10px);
        border: 1px solid rgba(255,255,255,0.1);
      }
      
      .card:hover {
        transform: translateY(-5px);
        box-shadow: 0 15px 35px rgba(0,0,0,0.3);
        background: rgba(255,255,255,0.18);
      }
      
      .card i {
        font-size: 3.5rem;
        margin-bottom: 20px;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      
      .temp i { color: #ff9a8b; }
      .humidity i { color: #8bc6fc; }
      .moisture i { color: #a9f0a9; }
      
      .value {
        font-size: 2.8rem;
        font-weight: 700;
        margin: 15px 0;
        color: white;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      
      .label {
        color: rgba(255,255,255,0.8);
        font-size: 1.1rem;
        text-transform: uppercase;
        letter-spacing: 1px;
      }
      
      .progress-container {
        height: 25px;
        background: rgba(0,0,0,0.2);
        border-radius: 12px;
        margin: 25px 0;
        overflow: hidden;
        box-shadow: inset 0 2px 5px rgba(0,0,0,0.2);
      }
      
      .progress-bar {
        height: 100%;
        background: linear-gradient(90deg, var(--success), #2ecc71);
        border-radius: 12px;
        width: 0%;
        transition: width 1s ease;
        box-shadow: 0 0 10px rgba(46, 204, 113, 0.5);
      }
      
      .control-panel {
        grid-column: 1 / -1;
        padding: 30px;
      }
      
      .status-grid {
        display: grid;
        grid-template-columns: repeat(auto-fit, minmax(250px, 1fr));
        gap: 20px;
        margin-bottom: 30px;
      }
      
      .status-card {
        background: rgba(255,255,255,0.15);
        border-radius: 15px;
        padding: 20px;
        text-align: center;
        box-shadow: 0 5px 15px rgba(0,0,0,0.1);
        backdrop-filter: blur(5px);
      }
      
      .status-value {
        font-size: 2.2rem;
        font-weight: 700;
        margin-top: 10px;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      
      .pump-on { color: #a9f0a9; }
      .pump-off { color: #ff9a8b; }
      .mode-auto { color: #8bc6fc; }
      .mode-manual { color: #ffcc70; }
      
      .btn-container {
        display: flex;
        justify-content: center;
        flex-wrap: wrap;
        gap: 15px;
        margin-top: 25px;
      }
      
      .btn {
        padding: 15px 35px;
        border: none;
        border-radius: 50px;
        font-size: 1.1rem;
        font-weight: 600;
        cursor: pointer;
        transition: all 0.3s;
        display: flex;
        align-items: center;
        gap: 10px;
        box-shadow: 0 5px 15px rgba(0,0,0,0.2);
        color: white;
        text-shadow: 0 1px 2px rgba(0,0,0,0.2);
      }
      
      .btn:active {
        transform: scale(0.98);
      }
      
      .btn-on {
        background: linear-gradient(to right, var(--success), #2ecc71);
      }
      
      .btn-off {
        background: linear-gradient(to right, var(--danger), #e74c3c);
      }
      
      .btn-auto {
        background: linear-gradient(to right, var(--secondary), #3498db);
      }
      
      .btn-manual {
        background: linear-gradient(to right, var(--warning), #f39c12);
      }
      
      footer {
        text-align: center;
        color: rgba(255,255,255,0.7);
        margin-top: 40px;
        padding: 20px;
        font-size: 1rem;
        background: rgba(0,0,0,0.2);
        border-radius: 15px;
      }
      
      .footer-links {
        margin: 15px 0;
        display: flex;
        justify-content: center;
        flex-wrap: wrap;
      }
      
      .footer-links a {
        color: rgba(255,255,255,0.9);
        text-decoration: none;
        margin: 0 15px;
        transition: all 0.3s;
        display: flex;
        align-items: center;
        gap: 5px;
      }
      
      .footer-links a:hover {
        color: var(--secondary);
        text-decoration: underline;
      }
      
      .copyright {
        margin-top: 15px;
        font-size: 0.9rem;
      }
      
      @keyframes fadeIn {
        from { opacity: 0; transform: translateY(-20px); }
        to { opacity: 1; transform: translateY(0); }
      }
      
      @media (max-width: 768px) {
        .dashboard {
          grid-template-columns: 1fr;
        }
        
        header h1 {
          font-size: 2rem;
        }
        
        .btn {
          width: 100%;
          justify-content: center;
        }
        
        .footer-links {
          flex-direction: column;
          gap: 10px;
        }
      }
    </style>
    <script>
      function updateData() {
        fetch('/data')
          .then(response => response.json())
          .then(data => {
            document.getElementById('temp-value').innerText = data.temperature.toFixed(1) + '°C';
            document.getElementById('hum-value').innerText = data.humidity.toFixed(1) + '%';
            document.getElementById('moist-value').innerText = data.moisture + '%';
            
            // Update progress bar
            document.getElementById('moisture-bar').style.width = data.moisture + '%';
            
            // Update pump status
            const pumpStatus = document.getElementById('pump-status');
            pumpStatus.innerText = data.pumpStatus ? 'ON' : 'OFF';
            pumpStatus.className = 'status-value ' + (data.pumpStatus ? 'pump-on' : 'pump-off');
            
            // Update mode status
            const modeStatus = document.getElementById('mode-status');
            modeStatus.innerText = data.autoMode ? 'AUTO' : 'MANUAL';
            modeStatus.className = 'status-value ' + (data.autoMode ? 'mode-auto' : 'mode-manual');
            
            // Update buttons
            const pumpBtn = document.getElementById('btn-pump');
            pumpBtn.className = data.pumpStatus ? 'btn btn-off' : 'btn btn-on';
            pumpBtn.innerHTML = (data.pumpStatus ? '<i class="fas fa-power-off"></i> TURN OFF' : '<i class="fas fa-power-off"></i> TURN ON');
            
            const modeBtn = document.getElementById('btn-mode');
            modeBtn.className = data.autoMode ? 'btn btn-manual' : 'btn btn-auto';
            modeBtn.innerHTML = (data.autoMode ? '<i class="fas fa-cogs"></i> MANUAL MODE' : '<i class="fas fa-robot"></i> AUTO MODE');
          })
          .catch(error => console.error('Error:', error));
      }
      
      function togglePump() {
        fetch('/control?pump=toggle')
          .then(response => updateData());
      }
      
      function toggleMode() {
        fetch('/control?mode=toggle')
          .then(response => updateData());
      }
      
      // Update data every 2 seconds
      setInterval(updateData, 2000);
      window.onload = updateData;
    </script>
  </head>
  <body>
    <div class="container">
      <header>
        <h1><i class="fas fa-tint"></i>  AUTOMATED SMART IRRIGATION SYSTEM</h1>
        <div class="connection-status status-)rawliteral";
  
  // Add connection status
  if (WiFi.getMode() == WIFI_AP) {
    html += "ap";
  } else {
    html += "connected";
  }
  
  html += R"rawliteral(">
          <i class="fas fa-wifi"></i> 
          )rawliteral";
  
  // Add connection type
  if (WiFi.getMode() == WIFI_AP) {
    html += "ACCESS POINT MODE";
  } else {
    html += "WIFI CONNECTED";
  }
  
  html += R"rawliteral(
        </div>
        <p>IP Address: )rawliteral";
  
  // Add IP address
  if (WiFi.getMode() == WIFI_AP) {
    html += WiFi.softAPIP().toString();
  } else {
    html += WiFi.localIP().toString();
  }
  
  html += R"rawliteral(</p>
      </header>
      
      <div class="dashboard">
        <div class="card temp">
          <i class="fas fa-thermometer-half"></i>
          <div class="value" id="temp-value">0°C</div>
          <div class="label">TEMPERATURE</div>
        </div>
        
        <div class="card humidity">
          <i class="fas fa-water"></i>
          <div class="value" id="hum-value">0%</div>
          <div class="label">AIR HUMIDITY</div>
        </div>
        
        <div class="card moisture">
          <i class="fas fa-seedling"></i>
          <div class="value" id="moist-value">0%</div>
          <div class="label">SOIL MOISTURE</div>
        </div>
        
        <div class="card">
          <h2>Moisture Level</h2>
          <div class="progress-container">
            <div class="progress-bar" id="moisture-bar"></div>
          </div>
          <div class="moisture-level-info">
            <div style="display: flex; justify-content: space-between; margin-top: 10px; color: rgba(255,255,255,0.7);">
              <span>Dry</span>
              <span>Optimal</span>
              <span>Wet</span>
            </div>
          </div>
        </div>
        
        <div class="control-panel card">
          <h2><i class="fas fa-sliders-h"></i> CONTROL PANEL</h2>
          <div class="status-grid">
            <div class="status-card">
              <div class="label">PUMP STATUS</div>
              <div class="status-value pump-off" id="pump-status">OFF</div>
            </div>
            <div class="status-card">
              <div class="label">SYSTEM MODE</div>
              <div class="status-value mode-auto" id="mode-status">AUTO</div>
            </div>
          </div>
          
          <div class="btn-container">
            <button id="btn-pump" class="btn btn-on" onclick="togglePump()">
              <i class="fas fa-power-off"></i> TURN ON
            </button>
            <button id="btn-mode" class="btn btn-auto" onclick="toggleMode()">
              <i class="fas fa-robot"></i> AUTO MODE
            </button>
          </div>
        </div>
      </div>
      
      <footer>
        <div class="footer-links">
          <a href="/terms"><i class="fas fa-file-contract"></i> Terms of Service</a>
          <a href="/privacy"><i class="fas fa-user-shield"></i> Privacy Policy</a>
          <a href="https://github.com/smart-irrigation" target="_blank"><i class="fab fa-github"></i> GitHub</a>
        </div>
        <div class="copyright">
          &copy; 2025 Automated Smart Irrigation Solutions | MIT License
        </div>
        <div class="system-info">
          <i class="fas fa-microchip"></i> Firmware v2.1 | <i class="fas fa-cog"></i> Hardware Rev 3.0
        </div>
      </footer>
    </div>
  </body>
  </html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

void handleData() {
  String json = "{";
  json += "\"temperature\":" + String(temperature) + ",";
  json += "\"humidity\":" + String(humidity) + ",";
  json += "\"moisture\":" + String(moisturePercent) + ",";
  json += "\"pumpStatus\":" + String(pumpStatus ? "true" : "false") + ",";
  json += "\"autoMode\":" + String(autoMode ? "true" : "false");
  json += "}";
  
  server.send(200, "application/json", json);
}

void handleControl() {
  if (server.hasArg("pump")) {
    if (server.arg("pump") == "toggle") {
      pumpStatus = !pumpStatus;
      digitalWrite(PUMP_PIN, pumpStatus ? HIGH : LOW);
    }
  }
  
  if (server.hasArg("mode")) {
    if (server.arg("mode") == "toggle") {
      autoMode = !autoMode;
      if (!autoMode) {
        pumpStatus = false;
        digitalWrite(PUMP_PIN, LOW);
      }
    }
  }
  
  server.send(200, "text/plain", "OK");
}

void handleTerms() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <title>Terms of Service</title>
    <style>
      body {
        font-family: Arial, sans-serif;
        line-height: 1.6;
        max-width: 800px;
        margin: 0 auto;
        padding: 20px;
        background: linear-gradient(135deg, #1a2a3a, #2a4a6a);
        color: #fff;
        min-height: 100vh;
      }
      .container {
        background: rgba(255,255,255,0.12);
        padding: 30px;
        border-radius: 15px;
        box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        backdrop-filter: blur(10px);
        border: 1px solid rgba(255,255,255,0.1);
      }
      h1 {
        color: #fff;
        border-bottom: 2px solid #3498db;
        padding-bottom: 10px;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      .back-btn {
        display: inline-flex;
        align-items: center;
        margin: 20px 0;
        padding: 10px 20px;
        background: #3498db;
        color: white;
        text-decoration: none;
        border-radius: 50px;
        gap: 8px;
        box-shadow: 0 4px 10px rgba(0,0,0,0.2);
      }
      .back-btn:hover {
        background: #2980b9;
      }
      h2 {
        color: #8bc6fc;
        margin-top: 20px;
      }
      p, li {
        color: rgba(255,255,255,0.85);
      }
      ul {
        padding-left: 20px;
        margin: 15px 0;
      }
      li {
        margin-bottom: 8px;
      }
    </style>
  </head>
  <body>
    <div class="container">
      <a href="/" class="back-btn"><i class="fas fa-arrow-left"></i> Back to Dashboard</a>
      <h1>Terms of Service</h1>
      <p><strong>Last Updated: August 6, 2025</strong></p>
      
      <h2>1. Acceptance of Terms</h2>
      <p>By accessing and using the Automated Smart Irrigation System, you accept and agree to be bound by these Terms of Service.</p>
      
      <h2>2. System Usage</h2>
      <p>The irrigation system is intended for agricultural and gardening purposes. You agree not to use the system for any illegal purposes.</p>
      
      <h2>3. Data Collection</h2>
      <p>Our system collects environmental data (temperature, humidity, soil moisture) for operational purposes. This data is stored locally and not shared externally.</p>
      
      <h2>4. Limitation of Liability</h2>
      <p>Automated Smart Irrigation Solutions shall not be liable for any crop damage, water overflow, or system malfunctions resulting from the use of this system.</p>
      
      <h2>5. Modifications</h2>
      <p>We reserve the right to modify these terms at any time. Continued use of the system constitutes acceptance of the modified terms.</p>
    </div>
  </body>
  </html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}

void handlePrivacy() {
  String html = R"rawliteral(
  <!DOCTYPE html>
  <html>
  <head>
    <title>Privacy Policy</title>
    <style>
      body {
        font-family: Arial, sans-serif;
        line-height: 1.6;
        max-width: 800px;
        margin: 0 auto;
        padding: 20px;
        background: linear-gradient(135deg, #1a2a3a, #2a4a6a);
        color: #fff;
        min-height: 100vh;
      }
      .container {
        background: rgba(255,255,255,0.12);
        padding: 30px;
        border-radius: 15px;
        box-shadow: 0 10px 30px rgba(0,0,0,0.2);
        backdrop-filter: blur(10px);
        border: 1px solid rgba(255,255,255,0.1);
      }
      h1 {
        color: #fff;
        border-bottom: 2px solid #3498db;
        padding-bottom: 10px;
        text-shadow: 0 2px 4px rgba(0,0,0,0.3);
      }
      .back-btn {
        display: inline-flex;
        align-items: center;
        margin: 20px 0;
        padding: 10px 20px;
        background: #3498db;
        color: white;
        text-decoration: none;
        border-radius: 50px;
        gap: 8px;
        box-shadow: 0 4px 10px rgba(0,0,0,0.2);
      }
      .back-btn:hover {
        background: #2980b9;
      }
      h2 {
        color: #8bc6fc;
        margin-top: 20px;
      }
      p, li {
        color: rgba(255,255,255,0.85);
      }
      ul {
        padding-left: 20px;
        margin: 15px 0;
      }
      li {
        margin-bottom: 8px;
      }
    </style>
  </head>
  <body>
    <div class="container">
      <a href="/" class="back-btn"><i class="fas fa-arrow-left"></i> Back to Dashboard</a>
      <h1>Privacy Policy</h1>
      <p><strong>Last Updated: August 6, 2025</strong></p>
      
      <h2>1. Data Collection</h2>
      <p>We collect the following environmental data:</p>
      <ul>
        <li>Temperature readings</li>
        <li>Humidity measurements</li>
        <li>Soil moisture levels</li>
        <li>Pump operation status</li>
      </ul>
      
      <h2>2. Data Usage</h2>
      <p>The collected data is used exclusively for:</p>
      <ul>
        <li>System operation and automation</li>
        <li>Providing real-time monitoring</li>
        <li>Historical performance analysis</li>
      </ul>
      
      <h2>3. Data Storage</h2>
      <p>All sensor data is stored locally on the device. No environmental data is transmitted to external servers or cloud services.</p>
      
      <h2>4. Security</h2>
      <p>We implement physical security measures to protect your device and data. Regular firmware updates are provided to address security vulnerabilities.</p>
      
      <h2>5. Your Rights</h2>
      <p>You have the right to:</p>
      <ul>
        <li>Access your system's data at any time</li>
        <li>Reset all stored data through the hardware interface</li>
        <li>Disconnect the system from networks</li>
      </ul>
    </div>
  </body>
  </html>
  )rawliteral";
  
  server.send(200, "text/html", html);
}