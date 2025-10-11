#include <WiFi.h>
#include <WebServer.h>
#include <LiquidCrystal_I2C.h>
#include <Keypad.h>
LiquidCrystal_I2C lcd(0x27, 16, 2);
const byte ROWS = 4;
const byte COLS = 4;
char keys[ROWS][COLS] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};
byte rowpins[ROWS] = {13, 12, 14, 27};
byte colpins[COLS] = {26, 25, 33, 32};
Keypad keypad = Keypad(makeKeymap(keys),rowpins,colpins,ROWS,COLS);
// Wi-Fi
const char* ssid = "EscapeBox";
const char* password = "12345678";

WebServer server(80);

String storedcode = "";
bool codeentered = false;
String riddle = "I speak without a mouth and hear without ears. What am I?";
String answer = "echo";
int playercount = 0;
String playerIPs[4];
int currentplayer = 0;
bool gameover = false;
const int ledpin = 2;

// Function to check if IP is already a player
bool isPlayer(String ip) {
  for (int i = 0; i < playercount; i++) {
    if (playerIPs[i] == ip) return true;
  }
  return false;
}
int getPlayerIndex(String ip) {
  for (int i = 0; i < playercount; i++) {
    if (playerIPs[i] == ip) return i;
  }
  return -1;
}

void handleRoot() {
  String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Escape Box</title></head><body>";

  if (!codeentered) {
    html += "<h3>Code not yet set by player</h3>";
  } else if (gameover) {
    html += "<h3>Game Over</h3>";
  } else {
    html += "<form method='POST' action='/submit'>";
    html += "Enter Code: <input name='code'><input type='submit' value='Submit'>";
    html += "</form>";
  }

  html += "</body></html>";
  server.send(200, "text/html", html);
}

void handleSubmit() {
  if (!codeentered) {
    server.send(200, "text/html", "<h3>Code not yet set</h3>");
    return;
  }

  String ip = server.client().remoteIP().toString();
  String inputcode = server.arg("code");

  if (inputcode == storedcode) {
    if (!isPlayer(ip) && playercount < 4) {
      playerIPs[playercount++] = ip;
    }

    int myindex = getPlayerIndex(ip);

    String html = "<!DOCTYPE html><html><head><meta charset='UTF-8'><title>Riddle</title></head><body>";

    if (playercount < 2) {
      html += "<h3>Need at least 2 players to start</h3>";
    } 
    else {
      if (currentplayer == myindex) {
        html += "<h3>" + riddle + "</h3>";
        html += "<form method='POST' action='/answer'>";
        html += "<input name='ans'><input type='hidden' name='id' value='" + ip + "'>";
        html += "<input type='submit' value='Answer'>";
        html += "</form>";
      } 
      else {
        html += "<h3>Wait for your turn</h3>";
      }
    }

    html += "</body></html>";
    server.send(200, "text/html", html);
  } else {
    server.send(200, "text/html", "<h3>Wrong code. Try again.</h3><a href='/'>Back</a>");
  }
}

void handleAnswer() {
  if (gameover) {
    server.send(200, "text/html", "<h3>Game already over</h3>");
    return;
  }

  String ans = server.arg("ans");
  String ip = server.arg("id");
  int myindex = getPlayerIndex(ip);

  if (myindex != currentplayer) {
    server.send(200, "text/html", "<h3>Not your turn</h3>");
    return;
  }

  if (ans.equalsIgnoreCase(answer)) {
    digitalWrite(ledpin, HIGH);

    // Send "OPEN" to Arduino via Serial2
    Serial2.println("OPEN");

    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Player ");
    lcd.print(currentplayer + 1);
    lcd.setCursor(0, 1);
    lcd.print("is Winner!");
    server.send(200, "text/html", "<h3>Correct! You Win!</h3>");
    gameover = true;
  } else {
    currentplayer++;
    if (currentplayer >= playercount) currentplayer = 0;
    server.send(200, "text/html", "<h3>Wrong answer! Next player's turn.</h3><a href='/'>Back</a>");
  }
}

void setup() {
  Serial.begin(115200);
  Serial2.begin(9600); // TX2=17, RX2=16 default on ESP32
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Enter Code:");

  pinMode(ledpin, OUTPUT);
  digitalWrite(ledpin, LOW);

  WiFi.softAP(ssid, password);
  Serial.println("AP Started");
  Serial.println(WiFi.softAPIP());

  server.on("/", handleRoot);
  server.on("/submit", HTTP_POST, handleSubmit);
  server.on("/answer", HTTP_POST, handleAnswer);
  server.begin();
}

void loop() {
  server.handleClient();

  if (!codeentered) {
    char key = keypad.getKey();
    static String input = "";

    if (key) {
      if (key == '#') {
        storedcode = input;
        input = "";
        codeentered = true;
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Code Set");
        delay(1000);
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Players Join");
      } else if (key == '*') {
        input = "";
        lcd.clear();
        lcd.setCursor(0, 0);
        lcd.print("Enter Code:");
      } else {
        if (input.length() < 6) {
          input += key;
          lcd.setCursor(input.length() - 1, 1);
          lcd.print("*");
        }
      }
    }
  }
}
