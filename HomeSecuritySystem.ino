#include <Wire.h>
#include <ESP32Servo.h>             // Servo Motor library for ESP32
#include <LiquidCrystal_I2C.h>      // LCD I2C (16x2) library
#include <Keypad.h>                 // Keypad library
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <UniversalTelegramBot.h>   // Telegram bot library for send notifycation
#include <ArduinoJson.h>            // Arduino Json for telegram ESP32
 

const char* ssid = "*****";   // Wifi ID use
const char* password = "*******";  // Password Wifi ID use

// Initialize Telegram BOT
#define BOTtoken "***********************************"  // Lansoya_Bot Token Get from Botfather
#define CHAT_ID "**************"    // Chat ID get from IDBot

WiFiClientSecure client;
UniversalTelegramBot bot(BOTtoken, client);

#define SERVO_PIN 14       // define servo motor pin which is 14
#define SWITCH_PIN1 12     // define switch 1 pin which is 12
#define SWITCH_PIN2 13     // define switch 2 pin which is 13
Servo myservo;

String pad;
const byte numRows = 4;      // number of rows for keypad
const byte numCols = 4;      // number of colums for keypad
String passwordLock = "4321A";  // set the password
char keypressed;              // keypad pressed
bool enterPassword = true;    // boolean for enter password
bool doorLocked = true;       // boolean for doorlocked
 
char keys[numRows][numCols] = {
  {'1','2','3','A'},
  {'4','5','6','B'},
  {'7','8','9','C'},
  {'*','0','#','D'}
};

byte rowPins[numRows] = {19, 18, 5, 17};   // pin row for keypad
byte colPins[numCols] = {16, 4, 2, 15};    // pin column for keypad

Keypad keypad = Keypad(makeKeymap(keys), rowPins, colPins, numRows, numCols);

LiquidCrystal_I2C lcd(0x27, 16, 2);  // LCD I2C (16x2)

const int motionSensor = 27;   // pin for PIR sensor
const int ledPin = 26;         // pin for LED
bool motionDetected = false;   // booelan if PIR sensor detect motion
bool securityOn = false;       // boolean for button2 to on the security which are LED and PIR sensor

int lastButtonState = HIGH; // the previous reading from the input pin

void IRAM_ATTR detectsMovement() {
  if(securityOn) {      
    motionDetected = true;
  }
}

void setup() {
  Serial.begin(115200);

  // PIR Motion Sensor mode INPUT_PULLUP
  pinMode(motionSensor, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(motionSensor), detectsMovement, RISING);

  // Set the switch and LED as input and output respectively
  pinMode(SWITCH_PIN2, INPUT_PULLUP);
  pinMode(ledPin, OUTPUT);

  myservo.attach(SERVO_PIN);
  myservo.write(0);

  // Initialize the LCD I2C display
  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);   // set to display on top on LCD
  lcd.print("Welcome");  // display welcome at the beginning of LCD
  lcd.setCursor(0, 1);   // set to display below on LCD
  lcd.print("Enter Password");  // display Enter Password below Welcome
  delay(5000); // Display the welcome message for 5 seconds

  lcd.clear();    // lear the LCD after display messages
  lcd.setCursor(0, 0);
  lcd.print("Enter Password");   // ask user again to enter password

  pinMode(SWITCH_PIN1, INPUT_PULLUP); // Set the switch pin as input

  // Attempt to connect to Wifi network:
  Serial.print("Connecting Wifi: ");
  Serial.println(ssid);  

  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);   // wifi name and wifi password
  client.setCACert(TELEGRAM_CERTIFICATE_ROOT); // Add root certificate for api.telegram.org
  
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  // connect to wifi
  Serial.println("");
  Serial.println("WiFi connected");
  Serial.print("IP address: ");
  Serial.println(WiFi.localIP());

  bot.sendMessage(CHAT_ID, "Bot started up", "");   // Lansoya bot display when code upload to board
}

void loop() {
  char key = keypad.getKey();  // read the key press by user on keypad

  if (key) {
    if (key == '*') {         // user press '*' on keypad
      enterPassword = true;   // to enter the password again
      pad = "";
      lcd.clear();     // LCD clear 
      lcd.setCursor(0, 0);
      lcd.print("Enter Password");  // ask user to enter password again
    } else if (key == '#' && enterPassword) {    //user press '#' on keypad to verify password
      lcd.clear();   // LCD clear
      lcd.setCursor(0, 0);
      if (pad == passwordLock) {     // if user enter correct password
        lcd.print("Access Granted");   // lcd display
        myservo.write(90);      // servo motor open the door
        delay(5000);            // wait for 5 seconds
        myservo.write(0);       // servo motor close the door
        doorLocked = true;      // door is locked
      } else {
        lcd.print("Access Denied");  // if password incorrect, LCD display message
      }
      pad = "";
      enterPassword = false;
    } else if (key != '#' && enterPassword) {   // if user not press '#' on keypad, it's not verify the password
      pad += key;
      lcd.setCursor(0, 1);
      lcd.print("        ");
      lcd.setCursor(0, 1);
      lcd.print(pad);
    }
  }
  
  // manual open and close the door
  // Check if the switch is pressed
  if (digitalRead(SWITCH_PIN1) == LOW) {  // switch1 press
    if (doorLocked) {       // if door condition is locked
      myservo.write(90);    // servo motor open door
      doorLocked = false;   // door is open
    } else {
      myservo.write(0);     // servo motor not open the door
      doorLocked = true;    // door condition stay locked
    }
    delay(500); // Debounce delay   // set delay for open and close the door
  }

  // Read the state of the button
  int buttonState = digitalRead(SWITCH_PIN2);

  // Check if the button has been pressed
  if (buttonState == LOW && lastButtonState == HIGH) {
    securityOn = !securityOn; // Toggle the security system
    digitalWrite(ledPin, securityOn ? HIGH : LOW); // Turn on/off the LED
  }
  lastButtonState = buttonState;

  if (motionDetected && securityOn) {   // check if motion detect and at the same time time, switch2 is press
    bot.sendMessage(CHAT_ID, "Motion detected!!", "");    // send notification alert on telegram display messages
    Serial.println("Motion Detected");    // print motion detect
    motionDetected = false;

    // Blink the LED
    for(int i = 0; i < 5; i++) {    // loop for led if motion detect to blink
      digitalWrite(ledPin, LOW);    // led off
      delay(100);                   // wait 100 miliseconds
      digitalWrite(ledPin, HIGH);   // led on
      delay(100);                   // wait 100 miliseconds
    }
    // Keep the LED on after blinking
    digitalWrite(ledPin, HIGH);
  }
}
