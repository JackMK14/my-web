#include <WiFi.h>
#include <WebServer.h>

// WiFi credentials - Replace with your hotspot SSID and password
const char* ssid = "Your_Hotspot_SSID";
const char* password = "Your_Hotspot_Password";

// Web server on port 80
WebServer server(80);

// Serial communication pins for 3D printer (adjust if needed)
#define PRINTER_TX 17  // GPIO 17 for TX
#define PRINTER_RX 16  // GPIO 16 for RX
HardwareSerial PrinterSerial(2);  // Use Serial2

// HTML for the web interface (embedded)
const char* htmlPage = R"rawliteral(
<!DOCTYPE html>
<html lang="en">
<head>
    <meta charset="UTF-8">
    <meta name="viewport" content="width=device-width, initial-scale=1.0">
    <title>3D Printer Control</title>
    <style>
        body { font-family: Arial, sans-serif; margin: 20px; background-color: #f4f4f4; }
        .container { max-width: 600px; margin: auto; background: white; padding: 20px; border-radius: 8px; box-shadow: 0 0 10px rgba(0,0,0,0.1); }
        h1 { text-align: center; color: #333; }
        .status { margin: 20px 0; padding: 10px; background: #e9ecef; border-radius: 4px; }
        button { padding: 10px 20px; margin: 5px; border: none; border-radius: 4px; cursor: pointer; background: #007bff; color: white; }
        button:hover { background: #0056b3; }
        .mobile { display: block; }
        @media (min-width: 768px) { .mobile { display: flex; justify-content: space-around; } }
    </style>
</head>
<body>
    <div class="container">
        <h1>3D Printer Control</h1>
        <div class="status" id="status">Status: Connected</div>
        <div class="mobile">
            <button onclick="sendCommand('G28')">Home</button>
            <button onclick="sendCommand('M104 S200')">Preheat Nozzle</button>
            <button onclick="sendCommand('M140 S60')">Preheat Bed</button>
            <button onclick="sendCommand('M106 S255')">Fan On</button>
            <button onclick="sendCommand('M107')">Fan Off</button>
            <button onclick="sendCommand('M84')">Disable Motors</button>
        </div>
        <div class="mobile">
            <button onclick="sendCommand('G1 X0 Y0 Z0')">Move to Origin</button>
            <button onclick="sendCommand('G92 X0 Y0 Z0')">Set Origin</button>
            <button onclick="sendCommand('M117')">Get Temp</button>
            <button onclick="sendCommand('M114')">Get Position</button>
        </div>
        <input type="text" id="customCommand" placeholder="Custom G-code" style="width: 100%; padding: 10px; margin: 10px 0;">
        <button onclick="sendCustomCommand()">Send Custom</button>
    </div>
    <script>
        function sendCommand(cmd) {
            fetch('/command', {
                method: 'POST',
                headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
                body: 'cmd=' + encodeURIComponent(cmd)
            }).then(response => response.text()).then(data => {
                document.getElementById('status').innerText = 'Status: ' + data;
            });
        }
        function sendCustomCommand() {
            const cmd = document.getElementById('customCommand').value;
            if (cmd) sendCommand(cmd);
        }
    </script>
</body>
</html>
)rawliteral";

void setup() {
    Serial.begin(115200);
    PrinterSerial.begin(115200, SERIAL_8N1, PRINTER_RX, PRINTER_TX);

    // Connect to WiFi
    WiFi.begin(ssid, password);
    while (WiFi.status() != WL_CONNECTED) {
        delay(1000);
    }
    Serial.println("Connected to WiFi");
    Serial.println(WiFi.localIP());

    // Setup server routes
    server.on("/", HTTP_GET, []() {
        server.send(200, "text/html", htmlPage);
    });

    server.on("/command", HTTP_POST, []() {
        String cmd = server.arg("cmd");
        PrinterSerial.println(cmd);
        server.send(200, "text/plain", "Command sent: " + cmd);
    });

    server.begin();
    Serial.println("HTTP server started");
}

void loop() {
    server.handleClient();
    // Optionally, read responses from printer and log them
    if (PrinterSerial.available()) {
        String response = PrinterSerial.readStringUntil('\n');
        Serial.println("Printer: " + response);
    }
}
