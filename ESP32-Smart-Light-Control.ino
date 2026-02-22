#include <WiFi.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

const char* ssid = "YOUR_WIFI";
const char* password = "YOUR_PASSWORD";

WiFiServer server(80);

#define RELAY_PIN 26
#define BUTTON_PIN 14

LiquidCrystal_I2C lcd(0x27, 16, 2);

bool relayState = false;
bool lastButtonState = HIGH;

void setup() {
  Serial.begin(115200);

  pinMode(RELAY_PIN, OUTPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP);
  digitalWrite(RELAY_PIN, LOW);

  lcd.init();
  lcd.backlight();

  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
  }

  Serial.println(WiFi.localIP());
  server.begin();
}

void loop() {

  // ===== Physical Button =====
  bool buttonState = digitalRead(BUTTON_PIN);
  if (buttonState == LOW && lastButtonState == HIGH) {
    relayState = !relayState;
    digitalWrite(RELAY_PIN, relayState);
    delay(200);
  }
  lastButtonState = buttonState;

  // ===== LCD UPDATE (ALWAYS WORKS) =====
  lcd.setCursor(0, 0);
  lcd.print("Smart Light     ");

  lcd.setCursor(0, 1);
  if (relayState)
    lcd.print("Status: ON  ");
  else
    lcd.print("Status: OFF ");

  // ===== WEB SERVER =====
  WiFiClient client = server.available();
  if (client) {

    String request = "";

    while (client.connected()) {
      if (client.available()) {
        char c = client.read();
        request += c;
        if (c == '\n') break;
      }
    }

    // TOGGLE
    if (request.indexOf("GET /toggle") >= 0) {
      relayState = !relayState;
      digitalWrite(RELAY_PIN, relayState);

      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/plain");
      client.println("Connection: close");
      client.println();
      client.println("OK");

      client.stop();
      return;
    }

    // STATUS
    if (request.indexOf("GET /status") >= 0) {
      client.println("HTTP/1.1 200 OK");
      client.println("Content-Type: text/plain");
      client.println("Connection: close");
      client.println();
      if (relayState)
        client.println("ON");
      else
        client.println("OFF");

      client.stop();
      return;
    }

    // MAIN PAGE
    client.println("HTTP/1.1 200 OK");
    client.println("Content-Type: text/html");
    client.println("Connection: close");
    client.println();

    client.println("<!DOCTYPE html><html>");
    client.println("<head>");
    client.println("<meta name='viewport' content='width=device-width, initial-scale=1'>");
    client.println("<title>Smart Light</title>");
    client.println("<script>");
    client.println("function toggleRelay(){ fetch('/toggle'); }");
    client.println("function updateStatus(){");
    client.println("fetch('/status').then(r=>r.text()).then(data=>{");
    client.println("document.getElementById('status').innerHTML=data;");
    client.println("if(data.trim()=='ON'){");
    client.println("document.getElementById('status').style.color='green';");
    client.println("}else{");
    client.println("document.getElementById('status').style.color='red';");
    client.println("}");
    client.println("});");
    client.println("}");
    client.println("window.onload=function(){updateStatus(); setInterval(updateStatus,1000);};");
    client.println("</script>");
    client.println("</head>");
    client.println("<body style='text-align:center;font-family:Arial;background-color: #7fffd4;'>");
    client.println("<h2>ESP32 Smart Light</h2>");
    client.println("<h1 id='status'>Loading...</h1>");
    client.println("<button onclick='toggleRelay()' style='width:200px;height:80px;font-size:24px;'>Toggle</button>");
    client.println("</body></html>");

    client.stop();
  }


  // ===== LCD Update =====
  lcd.setCursor(0, 0);
  lcd.print("Smart Light     ");
  lcd.setCursor(0, 1);
  if (relayState)
    lcd.print("Status: ON  ");
  else
    lcd.print("Status: OFF ");
}
