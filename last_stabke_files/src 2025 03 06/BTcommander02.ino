#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <BluetoothSerial.h>
#include <ElectricUtils.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define LINE_HEIGHT 14
#define MAX_LINES ((SCREEN_HEIGHT / LINE_HEIGHT) - 1)
#define UNICODE_FONT u8g2_font_unifont_t_greek
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);

//AnalogFlashingOut blueLed(2, 0, 8); // Pin 2, PWM channel 0, 8-bit resolution

#include <Arduino.h>
#include "ElectricUtils.h"

// Δημιουργία αντικειμένου για την αναλαμπή
#if defined(ARDUINO_AVR_UNO) || defined(ARDUINO_AVR_NANO) || defined(ARDUINO_AVR_MEGA2560) || defined(ARDUINO_AVR_LEONARDO)
    AnalogFlashingOut blueLed(13);  // Χρησιμοποιούμε το pin 13 (ενσωματωμένο LED) για Arduino Uno, Nano, Mega, Leonardo
#elif defined(ARDUINO_ARCH_ESP32)
    AnalogFlashingOut blueLed(2,0,8);   // Χρησιμοποιούμε το pin 2 (ενσωματωμένο LED) για ESP32
#elif defined(ARDUINO_ARCH_ESP8266)
    AnalogFlashingOut blueLed(2);   // Χρησιμοποιούμε το pin 2 (ενσωματωμένο LED) για ESP8266 (NodeMCU)
#elif defined(ARDUINO_ARCH_RP2040)
    AnalogFlashingOut blueLed(25);  // Χρησιμοποιούμε το pin 25 (ενσωματωμένο LED) για Raspberry Pi Pico
#elif defined(ARDUINO_ARCH_STM32)
    AnalogFlashingOut blueLed(PC13); // Χρησιμοποιούμε το pin PC13 (ενσωματωμένο LED) για STM32 Blue Pill
#elif defined(TEENSYDUINO)
    AnalogFlashingOut blueLed(13);  // Χρησιμοποιούμε το pin 13 (ενσωματωμένο LED) για Teensy
#elif defined(ARDUINO_SAMD_ZERO)
    AnalogFlashingOut blueLed(13);  // Χρησιμοποιούμε το pin 13 (ενσωματωμένο LED) για Adafruit Feather M0
#elif defined(SEEED_XIAO_M0)
    AnalogFlashingOut blueLed(13);  // Χρησιμοποιούμε το pin 13 (ενσωματωμένο LED) για Seeeduino XIAO
#else
    #error "Unsupported board! Please define the built-in LED pin manually."
#endif


BluetoothSerial SerialBT;

String messages[MAX_LINES] = {"", "", ""}; // Πίνακας γραμμών
int currentLine = 0; // Δείκτης τρέχουσας γραμμής
bool pendingScroll = false; // Σημαία ενεργοποίησης κύλισης
unsigned long lastReceivedTime = millis(); // Χρονομέτρηση για καθυστέρηση
bool autoLine = false; // Σημαία για αλλαγή γραμμής

String currentWord = ""; // Τρέχουσα λέξη
String currentDisplayText = ""; // Κείμενο που εμφανίζεται στην οθόνη
unsigned long lastCharTime = 0; // Χρόνος τελευταίας εμφάνισης χαρακτήρα
const int charDelay = 100; // οριο χρονου ανάμεσα σε χαρακτήρες (σε χιλιοστά του δευτερολέπτου)

// Ορισμός της συνάρτησης για μετατροπή ελληνικών πεζών σε κεφαλαία
String toUpperCaseGreek(String text) {
    text.replace("α", "Α");
    text.replace("β", "Β");
    text.replace("γ", "Γ");
    text.replace("δ", "Δ");
    text.replace("ε", "Ε");
    text.replace("ζ", "Ζ");
    text.replace("η", "Η");
    text.replace("θ", "Θ");
    text.replace("ι", "Ι");
    text.replace("κ", "Κ");
    text.replace("λ", "Λ");
    text.replace("μ", "Μ");
    text.replace("ν", "Ν");
    text.replace("ξ", "Ξ");
    text.replace("ο", "Ο");
    text.replace("π", "Π");
    text.replace("ρ", "Ρ");
    text.replace("σ", "Σ");
    text.replace("τ", "Τ");
    text.replace("υ", "Υ");
    text.replace("φ", "Φ");
    text.replace("χ", "Χ");
    text.replace("ψ", "Ψ");
    text.replace("ω", "Ω");
    text.replace("ά", "Α");
    text.replace("έ", "Ε");
    text.replace("ή", "Η");
    text.replace("ί", "Ι");
    text.replace("ό", "Ο");
    text.replace("ύ", "Υ");
    text.replace("ώ", "Ω");
    text.replace("ς", "Σ"); // Μετατροπή τελικού σίγμα σε κεφαλαίο Σ
    return text;
}

// Συνάρτηση για αφαίρεση τόνων
String removeTones(String text) {
    text.replace("ά", "α");
    text.replace("έ", "ε");
    text.replace("ή", "η");
    text.replace("ί", "ι");
    text.replace("ό", "ο");
    text.replace("ύ", "υ");
    text.replace("ώ", "ω");
    text.replace("Ά", "Α");
    text.replace("Έ", "Ε");
    text.replace("Ή", "Η");
    text.replace("Ί", "Ι");
    text.replace("Ό", "Ο");
    text.replace("Ύ", "Υ");
    text.replace("Ώ", "Ω");
    return text;
}

void setup() {

    blueLed.start(222, 11, 999); delay(444);
    blueLed.start(22,  11, 999);

    Serial.begin(115200);
    Wire.begin();
    u8g2.begin();
    SerialBT.begin("ESP32");

    u8g2.clearBuffer();
    u8g2.setFont(UNICODE_FONT);
    u8g2.drawUTF8(2, 14, "  STARTING_v01");
    u8g2.sendBuffer();
    delay(999);
}

void loop() {

    
    #if !defined(ARDUINO_ARCH_ESP32) && !defined(ARDUINO_ARCH_ESP8266)
    // Έλεγχος διάρκειας για boards που δεν έχουν Ticker
    blueLed.checkDuration();
    #endif


    if (SerialBT.available()) {
        delay(11);
        char c = (char)SerialBT.read();
        processChar(c);
        lastReceivedTime = millis();
        autoLine = true; // Μόλις λάβουμε χαρακτήρα, προετοιμαζόμαστε για πιθανή αλλαγή γραμμής
    }

    // Αν περάσει αρκετός χρόνος από την τελευταία λήψη και περιμένουμε αλλαγή γραμμής
    if (autoLine && millis() - lastReceivedTime > 222) { 
        if (currentWord.length() > 0) {
            addWord(currentWord); // Προσθήκη της τελευταίας λέξης
            checkCommand(currentWord); // Έλεγχος αν η λέξη είναι εντολή
            currentWord = ""; // Εκκαθάριση της τρέχουσας λέξης
        }
        autoLine = false; // Επαναφορά της σημαίας
    }

    // Εμφάνιση χαρακτήρα προς χαρακτήρα
    if (millis() - lastCharTime >= charDelay && currentDisplayText.length() < messages[currentLine].length()) {
        currentDisplayText += messages[currentLine].charAt(currentDisplayText.length());
        drawScreen();
        lastCharTime = millis();
    }

    delay(22);
}

void processChar(char c) {
    if (c == ' ' || c == '\n') {
        // Αν βρεθεί κενός ή νέας γραμμής, επεξεργασία της τρέχουσας λέξης
        if (currentWord.length() > 0) {
            addWord(currentWord); // Προσθήκη της λέξης στον πίνακα μηνυμάτων
            checkCommand(currentWord); // Έλεγχος αν η λέξη είναι εντολή
            currentWord = ""; // Εκκαθάριση της τρέχουσας λέξης
        }
    } else {
        currentWord += c; // Προσθήκη του χαρακτήρα στην τρέχουσα λέξη
    }
}

void addWord(String word) {
    // Έλεγχος αν η λέξη χωράει στην τρέχουσα γραμμή
    if (u8g2.getUTF8Width(messages[currentLine].c_str()) + u8g2.getUTF8Width(word.c_str()) >= SCREEN_WIDTH+6) {
        // Αν δεν χωράει, μετακίνηση στην επόμενη γραμμή
        if (currentLine < MAX_LINES - 1) {
            currentLine++;
        } else {
            scrollMessages();
        }
        messages[currentLine] = ""; // Εκκαθάριση της νέας γραμμής
        currentDisplayText = ""; // Εκκαθάριση του κειμένου που εμφανίζεται
    }

    // Προσθήκη της λέξης στην τρέχουσα γραμμή
    messages[currentLine] += word + " ";
}

void checkCommand(String word) {
    // Μετατροπή σε κεφαλαία και αφαίρεση τόνων
    String processedWord = removeTones(toUpperCaseGreek(word));
    Serial.print("Επεξεργασμένη λέξη: ");
    Serial.println(processedWord);

    // Έλεγχος αν η λέξη είναι εντολή
    if (processedWord == "ΦΩΣ") {
        if (blueLed.isActive()) blueLed.stop(); else blueLed.start(222, 10, 333000);
        }
            
     else if (processedWord == "ΣΚΟΤΑΔΙ") {
        Serial.println("Εντολή: Σβήσιμο LED");
        blueLed.stop(); // Σβήσιμο blueLed
    }
}

void newLine() {
    if (currentLine < MAX_LINES - 1) {
        currentLine++;
    } else {
        scrollMessages();
    }
}

void scrollMessages() {
    for (int i = 0; i < MAX_LINES - 1; i++) {
        messages[i] = messages[i + 1];
    }
    messages[MAX_LINES - 1] = "";
    currentLine = MAX_LINES - 1;
    currentDisplayText = ""; // Εκκαθάριση του κειμένου που εμφανίζεται
}

void drawScreen() {
    u8g2.clearBuffer();
    u8g2.setFont(UNICODE_FONT);
    u8g2.drawUTF8(2, 14, "Ζεύξη Bluetooth");
    for (int i = 0; i < MAX_LINES; i++) {
        u8g2.drawUTF8(1, (i + 2) * LINE_HEIGHT, messages[i].c_str());
    }
    u8g2.sendBuffer();
}