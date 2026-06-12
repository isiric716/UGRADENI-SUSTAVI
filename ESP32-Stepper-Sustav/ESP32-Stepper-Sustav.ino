#include <WiFi.h>
#include <WebServer.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <Stepper.h>

const char* ssid = "TVOJ_WIFI";
const char* password = "TVOJA_LOZINKA";

const int IN1 = 18;
const int IN2 = 19;
const int IN3 = 26;
const int IN4 = 27;

const int hallPin = 23;
const int buzzerPin = 25;

const int stepsPerRevolution = 2048;
Stepper myStepper(stepsPerRevolution, IN1, IN3, IN2, IN4);

LiquidCrystal_I2C lcd(0x27, 16, 2);

WebServer server(80);

long currentPosition = 0;
long targetPosition = 0;
bool homed = false;
String statusText = "Pokretanje";

const long maxHomeSearchSteps = 5000;


void beepShort() {
  tone(buzzerPin, 2000);
  delay(100);
  noTone(buzzerPin);
}

void beepDone() {
  tone(buzzerPin, 2000);
  delay(100);
  noTone(buzzerPin);
  delay(100);
  tone(buzzerPin, 2500);
  delay(100);
  noTone(buzzerPin);
}

void beepError() {
  tone(buzzerPin, 900);
  delay(500);
  noTone(buzzerPin);
}


void updateLCD(String line1, String line2) {
  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(line1.substring(0, 16));
  lcd.setCursor(0, 1);
  lcd.print(line2.substring(0, 16));
}



bool hallDetected() {
  // Ako Hall radi obrnuto, promijeni LOW u HIGH
  return digitalRead(hallPin) == LOW;
}


void moveOneStep(int dir) {
  myStepper.step(dir);
  currentPosition += dir;
}

bool findHome() {
  statusText = "Trazi HOME";
  updateLCD("Trazi HOME...", "");

  Serial.println("Trazenje HOME pozicije...");

  if (hallDetected()) {
    for (int i = 0; i < 80; i++) {
      moveOneStep(-1);
    }
    delay(100);
  }

  for (long i = 0; i < maxHomeSearchSteps; i++) {
    moveOneStep(1);

    if (hallDetected()) {
      currentPosition = 0;
      targetPosition = 0;
      homed = true;
      statusText = "HOME pronaden";

      Serial.println("HOME pronaden!");
      updateLCD("HOME pronaden", "Pos: 0");
      beepDone();
      return true;
    }

    if (i % 200 == 0) {
      lcd.setCursor(0, 1);
      lcd.print("Korak:");
      lcd.print(i);
      lcd.print("   ");
    }
  }

  homed = false;
  statusText = "HOME greska";
  Serial.println("HOME nije pronaden!");
  updateLCD("HOME greska", "Provjeri magnet");
  beepError();
  return false;
}

void moveRelative(long stepsToMove) {
  if (!homed) {
    if (!findHome()) return;
  }

  statusText = "Pomicanje";
  targetPosition = currentPosition + stepsToMove;

  updateLCD("Pomicanje...", "Cilj:" + String(targetPosition));

  long totalSteps = abs(stepsToMove);
  int dir = stepsToMove >= 0 ? 1 : -1;

  for (long i = 0; i < totalSteps; i++) {
    moveOneStep(dir);

    if (i % 100 == 0) {
      lcd.setCursor(0, 1);
      lcd.print("Pos:");
      lcd.print(currentPosition);
      lcd.print("    ");
    }
  }

  statusText = "Gotovo";
  updateLCD("Gotovo", "Pos:" + String(currentPosition));
  beepDone();
}

void goToAbsolute(long target) {
  long delta = target - currentPosition;
  targetPosition = target;
  moveRelative(delta);
}


String webPage() {
  String html = "";

  html += "<!DOCTYPE html><html><head>";
  html += "<meta name='viewport' content='width=device-width, initial-scale=1'>";
  html += "<meta charset='UTF-8'>";
  html += "<title>Stepper kontrola</title>";
  html += "<style>";
  html += "body{font-family:Arial;text-align:center;background:#f3f3f3;padding:20px;}";
  html += ".card{background:white;padding:20px;border-radius:15px;max-width:420px;margin:auto;box-shadow:0 0 10px #aaa;}";
  html += "input{font-size:20px;padding:10px;width:80%;margin:10px;}";
  html += "button{font-size:18px;padding:12px 20px;margin:8px;border:none;border-radius:10px;background:#1976d2;color:white;}";
  html += ".red{background:#d32f2f;}";
  html += ".green{background:#388e3c;}";
  html += "</style>";
  html += "</head><body>";
  html += "<div class='card'>";
  html += "<h2>ESP32 Stepper Sustav</h2>";

  html += "<p><b>Status:</b> " + statusText + "</p>";
  html += "<p><b>Trenutna pozicija:</b> " + String(currentPosition) + "</p>";
  html += "<p><b>Zadana pozicija:</b> " + String(targetPosition) + "</p>";
  html += "<p><b>HOME:</b> ";
  html += homed ? "DA" : "NE";
  html += "</p>";

  html += "<form action='/goto' method='GET'>";
  html += "<input type='number' name='pos' placeholder='Unesi poziciju'>";
  html += "<br><button class='green' type='submit'>Idi na poziciju</button>";
  html += "</form>";

  html += "<form action='/move' method='GET'>";
  html += "<input type='number' name='steps' placeholder='Relativni pomak'>";
  html += "<br><button type='submit'>Pomakni</button>";
  html += "</form>";

  html += "<a href='/home'><button>HOME</button></a>";
  html += "<a href='/zero'><button>ZERO</button></a>";
  html += "<a href='/'><button class='red'>Osvjezi</button></a>";

  html += "</div></body></html>";

  return html;
}

void handleRoot() {
  server.send(200, "text/html", webPage());
}

void handleHome() {
  findHome();
  server.sendHeader("Location", "/");
  server.send(303);
}

void handleZero() {
  currentPosition = 0;
  targetPosition = 0;
  homed = true;
  statusText = "Zero reset";
  updateLCD("Zero reset", "Pos:0");
  beepShort();

  server.sendHeader("Location", "/");
  server.send(303);
}

void handleGoto() {
  if (server.hasArg("pos")) {
    long pos = server.arg("pos").toInt();
    goToAbsolute(pos);
  }

  server.sendHeader("Location", "/");
  server.send(303);
}

void handleMove() {
  if (server.hasArg("steps")) {
    long steps = server.arg("steps").toInt();
    moveRelative(steps);
  }

  server.sendHeader("Location", "/");
  server.send(303);
}


void setup() {
  Serial.begin(115200);

  pinMode(hallPin, INPUT_PULLUP);

  myStepper.setSpeed(10);

  Wire.begin(21, 22);
  lcd.init();
  lcd.backlight();

  updateLCD("Pokretanje...", "ESP32 sustav");
  beepShort();

  WiFi.begin(ssid, password);
  updateLCD("Spajanje WiFi", "");

  Serial.print("Spajanje na WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println();
  Serial.print("IP adresa: ");
  Serial.println(WiFi.localIP());

  updateLCD("WiFi spojen", WiFi.localIP().toString());

  server.on("/", handleRoot);
  server.on("/home", handleHome);
  server.on("/zero", handleZero);
  server.on("/goto", handleGoto);
  server.on("/move", handleMove);

  server.begin();

  delay(1500);

  findHome();
}


void loop() {
  server.handleClient();
}
