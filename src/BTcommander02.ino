//BTcommander.ino

#include <Arduino.h>
#include <Wire.h>
#include <U8g2lib.h>
#include <BluetoothSerial.h>

//------------------------------------------------------ O L E D
#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define LINE_HEIGHT 14
#define MAX_LINES (SCREEN_HEIGHT / LINE_HEIGHT)
#define UNICODE_FONT u8g2_font_unifont_t_greek
U8G2_SSD1306_128X64_NONAME_F_HW_I2C u8g2(U8G2_R0, U8X8_PIN_NONE);
//---------------------------------------------------------------

BluetoothSerial SerialBT;

String messages[MAX_LINES] = {"", "", ""}; // Πίνακας κειμενου γραμμών 
char currentChar; //                                 τρεχων χαρακτηρας
int currentLine = 0; //                      Δείκτης τρέχουσας γραμμής
String currentWord = ""; //                              Τρέχουσα λέξη

void setup() {   //---------------- S E T U P

    Serial.begin(115200);
    Wire.begin();
    u8g2.begin();
    SerialBT.begin("ESP32");

    u8g2.clearBuffer();
    u8g2.setFont(UNICODE_FONT);
    u8g2.drawUTF8(0, 14, "STARTING_v01");
    u8g2.sendBuffer();

    pinMode(2,OUTPUT);

}


#include <queue>

std::queue<String> wordQueue;
String scrollingText = "";
int xOffset = SCREEN_WIDTH;  
bool isScrolling = true;  // Δεν ξεκινά η κύλιση αν δεν υπάρχει κείμενο
unsigned long lastDataTime = 0;  
const unsigned long DATA_TIMEOUT = 1222000; // timeout για να θεωρήσουμε ότι δεν υπάρχουν δεδομένα
bool waitingForNewWords = false;  // Δείχνει αν περιμένουμε νέες λέξεις

void loop() {     
    if (SerialBT.available()) {  
        lastDataTime = millis();
        char currentChar = (char)SerialBT.read();

        if (currentChar == ' ' || currentChar == '\n') { 
            if (currentWord.length() > 0) {
                wordQueue.push(currentWord);
                wordQueue.push(" "); 

                checkCommand(currentWord);

                isScrolling = true;  // Ενεργοποιούμε την κυλιόμενη γραμμή όταν έχουμε δεδομένα

                currentWord = "";
            }

        } else {
            currentWord += currentChar;
        }
    }

    if (!waitingForNewWords) {
        updateDisplay();
    }

    // Ελέγχουμε αν έχει περάσει πολύς χρόνος χωρίς νέα δεδομένα, και κάνουμε επανεκκίνηση
    if (millis() - lastDataTime > DATA_TIMEOUT) {
        waitingForNewWords = true;  // Δεν περιμένουμε νέες λέξεις, σταματά η κυλιόμενη γραμμή
    }
}

void updateDisplay() {
    if (wordQueue.empty() && !waitingForNewWords) {
        // Αν δεν έχουμε δεδομένα και δεν περιμένουμε νέα, σταματάμε το scrolling
        return;
    }

    // Αν έχουμε λέξεις στην ουρά, τις εμφανίζουμε
    if (!wordQueue.empty()) {
        if (xOffset + u8g2.getUTF8Width(scrollingText.c_str()) <= SCREEN_WIDTH) {
            scrollingText += wordQueue.front();
            wordQueue.pop();
        }
    }

    u8g2.clearBuffer();
    u8g2.setFont(UNICODE_FONT);

    int textWidth = u8g2.getUTF8Width(scrollingText.c_str());

    if (textWidth <= SCREEN_WIDTH) {
        // Αν το κείμενο χωράει στην οθόνη, το κέντρο τοποθετείται
        xOffset = (SCREEN_WIDTH - textWidth) / 2;
    } else {
        u8g2.drawUTF8(xOffset, 14, scrollingText.c_str());
        if (xOffset + textWidth <= 0) {
            // Αν όλο το κείμενο φύγει από την αριστερή πλευρά, το διαγράφουμε
            int firstSpace = scrollingText.indexOf(' ');
            if (firstSpace != -1) {
                scrollingText = scrollingText.substring(firstSpace + 1);
                xOffset = SCREEN_WIDTH;
            }
        } else {
            xOffset -= 2;  // Σταθερή κίνηση του κειμένου προς τα αριστερά
        }
    }

    u8g2.sendBuffer();
}


void checkCommand(String word) {  //----------------------------------------------------------
    String processedWord = removeTones(toUpperCaseGreek(word)); // απαλειφή τονισμου και κεφαλαία
    Serial.print("Επεξεργασμένη λέξη: "); Serial.print(processedWord);Serial.println("");
    if (processedWord == "ΦΩΣ")      digitalWrite(2,1);
    if (processedWord == "MAKE")      digitalWrite(2,1);
    if (processedWord == "ΣΚΟΤΑΔΙ")  digitalWrite(2,0);
    if (processedWord == "BREAK")  digitalWrite(2,0);
    if (processedWord == "ΑΝΟΙΞΕ")   digitalWrite(2,1);
    if (processedWord == "OPEN")   digitalWrite(2,1);
    if (processedWord == "ΚΛΕΙΣΕ")   digitalWrite(2,0);
    if (processedWord == "CLOSE")   digitalWrite(2,0);
    if (processedWord == "ΑΝΑΨΕ")    digitalWrite(2,1);
    if (processedWord == "TRUE")    digitalWrite(2,1);
    if (processedWord == "ΣΒΗΣΕ")    digitalWrite(2,0);
    if (processedWord == "FALSE")    digitalWrite(2,0);
    if (processedWord == "ΞΕΚΙΝΑ")   digitalWrite(2,1);
    if (processedWord == "START")   digitalWrite(2,1);
    if (processedWord == "ΣΤΑΜΑΤΑ")  digitalWrite(2,0);
    if (processedWord == "STOP")  digitalWrite(2,0);
    if (processedWord == "ΕΝΤΟΣ")    digitalWrite(2,1);
    if (processedWord == "ON")    digitalWrite(2,1);
    if (processedWord == "ΕΚΤΟΣ")    digitalWrite(2,0);
    if (processedWord == "OFF")    digitalWrite(2,0); 

    if (processedWord == "10")    digitalWrite(2,1);
    if (processedWord == "30")    digitalWrite(2,1);
    if (processedWord == "60")    digitalWrite(2,0);
    if (processedWord == "100")    digitalWrite(2,0);
    if (processedWord == "200")    digitalWrite(2,1);
    if (processedWord == "300")    digitalWrite(2,1);
    if (processedWord == "1000")    digitalWrite(2,0);
    if (processedWord == "2")    digitalWrite(2,0);
    if (processedWord == "3")    digitalWrite(2,1);
    if (processedWord == "4")    digitalWrite(2,1);
    if (processedWord == "5")    digitalWrite(2,0);
    if (processedWord == "6")    digitalWrite(2,0);
    if (processedWord == "7")    digitalWrite(2,1);
    if (processedWord == "8")    digitalWrite(2,1);
    if (processedWord == "0")    digitalWrite(2,0);
    if (processedWord == "1")    digitalWrite(2,1);


}

bool containsSpecialChar(const String &word) {
    const char specialChars[] = {' ', '\b', '\n', '\r', '\t', '!', '@', '#', '$', '%', '^', '&', '*', '(', ')', '{', '}', '[', ']', ':', ';', '"', '\'', '<', '>', ',', '.', '?', '/', '\\', '|', '`', '~'};
    for (unsigned int i = 0; i < word.length(); i++) {
        for (char c : specialChars) {
            if (word[i] == c) return true;
        }
    }
    return false;
}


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
    text.replace("ς", "Σ");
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
