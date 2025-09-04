#include <WiFi.h>
#include <WebServer.h>
#include <ArduinoJson.h>

// Access Point credentials
const char* ap_ssid = "RC_Car_Controller_1";
const char* ap_password = "12345678";  // At least 8 characters, or leave empty for open network

// L298N Motor Driver pins (using only IN pins - no PWM needed)
const int motorA_pin1 = 2;   // IN1 - GPIO2
const int motorA_pin2 = 4;   // IN2 - GPIO4

const int motorB_pin1 = 18;  // IN3 - GPIO18
const int motorB_pin2 = 19;  // IN4 - GPIO19

// Note: Connect ENA and ENB to VCC (5V) for full speed operation

WebServer server(80);

void setup() {
  Serial.begin(115200);
  
  // Initialize motor pins
  pinMode(motorA_pin1, OUTPUT);
  pinMode(motorA_pin2, OUTPUT);
  pinMode(motorB_pin1, OUTPUT);
  pinMode(motorB_pin2, OUTPUT);
  
  // Stop motors initially
  stopMotors();
  
  // Create WiFi Access Point
  WiFi.mode(WIFI_AP);
  WiFi.softAP(ap_ssid, ap_password);
  
  IPAddress IP = WiFi.softAPIP();
  Serial.println();
  Serial.println("WiFi Access Point Started!");
  Serial.print("Network Name (SSID): ");
  Serial.println(ap_ssid);
  Serial.print("Password: ");
  Serial.println(ap_password);
  Serial.print("Access Point IP address: ");
  Serial.println(IP);
  Serial.println("Connect your phone to this network and go to: http://192.168.4.1");
  
  // Setup web server routes
  server.on("/", handleRoot);
  server.on("/control", HTTP_POST, handleControl);
  server.on("/stop", HTTP_POST, handleStop);
  
  server.begin();
  Serial.println("Web server started");
}

void loop() {
  server.handleClient();
}

void handleRoot() {
  String html = R"rawliteral(
<!DOCTYPE html>
<html>
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>RC Car Controller</title>
    <style>
        body {
            font-family: Arial, sans-serif;
            background: linear-gradient(135deg, #667eea 0%, #764ba2 100%);
            margin: 0;
            padding: 20px;
            display: flex;
            flex-direction: column;
            align-items: center;
            min-height: 100vh;
            color: white;
        }
        .container {
            background: rgba(255,255,255,0.1);
            border-radius: 20px;
            padding: 30px;
            box-shadow: 0 8px 32px 0 rgba(31, 38, 135, 0.37);
            backdrop-filter: blur(4px);
            border: 1px solid rgba(255,255,255,0.18);
            max-width: 400px;
            width: 100%;
        }
        h1 {
            text-align: center;
            margin-bottom: 30px;
            text-shadow: 2px 2px 4px rgba(0,0,0,0.3);
        }
        .control-pad {
            display: grid;
            grid-template-columns: 1fr 1fr 1fr;
            grid-template-rows: 1fr 1fr 1fr;
            gap: 15px;
            margin: 30px 0;
            aspect-ratio: 1;
        }
        .control-btn {
            background: rgba(255,255,255,0.2);
            border: none;
            border-radius: 15px;
            color: white;
            font-size: 18px;
            font-weight: bold;
            cursor: pointer;
            transition: all 0.3s ease;
            display: flex;
            align-items: center;
            justify-content: center;
            min-height: 60px;
            user-select: none;
            -webkit-tap-highlight-color: transparent;
        }
        .control-btn:active {
            background: rgba(255,255,255,0.4);
            transform: scale(0.95);
        }
        .forward { grid-column: 2; grid-row: 1; }
        .left { grid-column: 1; grid-row: 2; }
        .stop { 
            grid-column: 2; 
            grid-row: 2; 
            background: rgba(255,0,0,0.3);
            border: 2px solid rgba(255,255,255,0.3);
        }
        .right { grid-column: 3; grid-row: 2; }
        .backward { grid-column: 2; grid-row: 3; }
        
        .status {
            text-align: center;
            margin-top: 20px;
            padding: 15px;
            background: rgba(0,0,0,0.2);
            border-radius: 10px;
            font-size: 16px;
        }
        
        .info {
            text-align: center;
            margin-top: 15px;
            padding: 10px;
            background: rgba(0,255,0,0.2);
            border-radius: 8px;
            font-size: 14px;
        }
    </style>
</head>
<body>
    <div class="container">
        <h1>Droid Trooper 1</h1>
        
        <div class="control-pad">
            <button class="control-btn forward" onmousedown="sendCommand('forward')" onmouseup="sendCommand('stop')" ontouchstart="sendCommand('forward')" ontouchend="sendCommand('stop')">↑</button>
            <button class="control-btn left" onmousedown="sendCommand('left')" onmouseup="sendCommand('stop')" ontouchstart="sendCommand('left')" ontouchend="sendCommand('stop')">←</button>
            <button class="control-btn stop" onclick="sendCommand('stop')">STOP</button>
            <button class="control-btn right" onmousedown="sendCommand('right')" onmouseup="sendCommand('stop')" ontouchstart="sendCommand('right')" ontouchend="sendCommand('stop')">→</button>
            <button class="control-btn backward" onmousedown="sendCommand('backward')" onmouseup="sendCommand('stop')" ontouchstart="sendCommand('backward')" ontouchend="sendCommand('stop')">↓</button>
        </div>
        
        <div class="status" id="status">Connected to RC Car WiFi - Ready to Control!</div>
    </div>

    <script>
        const status = document.getElementById('status');
        
        function sendCommand(command) {
            const data = {
                command: command
            };
            
            status.textContent = `Command: ${command.toUpperCase()}`;
            
            fetch('/control', {
                method: 'POST',
                headers: {
                    'Content-Type': 'application/json',
                },
                body: JSON.stringify(data)
            })
            .then(response => response.text())
            .then(data => {
                console.log('Success:', data);
            })
            .catch((error) => {
                console.error('Error:', error);
                status.textContent = '⚠️ Connection Error - Check Droid Trooper!';
            });
        }
        
        // Prevent scrolling when using touch controls
        document.addEventListener('touchmove', function(e) {
            e.preventDefault();
        }, { passive: false });
    </script>
</body>
</html>
)rawliteral";
  server.send(200, "text/html", html);
}

void handleControl() {
  if (server.hasArg("plain")) {
    DynamicJsonDocument doc(1024);
    deserializeJson(doc, server.arg("plain"));
    
    String command = doc["command"];
    
    Serial.println("Command: " + command);
    
    if (command == "forward") {
      moveForward();
    } else if (command == "backward") {
      moveBackward();
    } else if (command == "left") {
      turnLeft();
    } else if (command == "right") {
      turnRight();
    } else if (command == "stop") {
      stopMotors();
    }
    
    server.send(200, "text/plain", "OK");
  } else {
    server.send(400, "text/plain", "Bad Request");
  }
}

void handleStop() {
  stopMotors();
  server.send(200, "text/plain", "Stopped");
}

// Motor control functions (simple digital control - full speed)
void moveForward() {
  digitalWrite(motorA_pin1, HIGH);
  digitalWrite(motorA_pin2, LOW);
  digitalWrite(motorB_pin1, HIGH);
  digitalWrite(motorB_pin2, LOW);
}

void moveBackward() {
  digitalWrite(motorA_pin1, LOW);
  digitalWrite(motorA_pin2, HIGH);
  digitalWrite(motorB_pin1, LOW);
  digitalWrite(motorB_pin2, HIGH);
}

void turnLeft() {
  digitalWrite(motorA_pin1, LOW);
  digitalWrite(motorA_pin2, HIGH);
  digitalWrite(motorB_pin1, HIGH);
  digitalWrite(motorB_pin2, LOW);
}

void turnRight() {
  digitalWrite(motorA_pin1, HIGH);
  digitalWrite(motorA_pin2, LOW);
  digitalWrite(motorB_pin1, LOW);
  digitalWrite(motorB_pin2, HIGH);
}

void stopMotors() {
  digitalWrite(motorA_pin1, LOW);
  digitalWrite(motorA_pin2, LOW);
  digitalWrite(motorB_pin1, LOW);
  digitalWrite(motorB_pin2, LOW);
}