#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET    -1
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, OLED_RESET);

// === UNCOMMENT ONE OF THESE LINES FOR EACH ARDUINO ===
#define LEFT_PLAYER 
// #define RIGHT_PLAYER 
// =====================================================

// Game Variables
int paddleY = 32;
const int paddleWidth = 3;
const int paddleHeight = 16;
const int potPin = A0; 

// Ball Variables
float ballX = 64;
float ballY = 32;
float ballVX = 3.0; 
float ballVY = 2.0; 
const int ballSize = 3;

#ifdef LEFT_PLAYER
  bool hasBall = true;  
#else
  bool hasBall = false; 
#endif

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(10); 

  if(!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    for(;;); 
  }
  
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
}

void loop() {
  // 1. Read Paddle Position
  int potValue = analogRead(potPin);
  paddleY = map(potValue, 0, 1023, 0, SCREEN_HEIGHT - paddleHeight);

  // 2. Check for Incoming Serial Data
  if (Serial.available() > 0) {
    if (Serial.read() == '<') {
      // Check if the incoming packet is a "WIN" signal
      if (Serial.peek() == 'W') {
        Serial.readStringUntil('>'); // Clear the rest of the message
        triggerWin();                // Run the Win VFX!
      } 
      // Otherwise, it's just normal ball data
      else {
        ballY = Serial.parseFloat();
        ballVX = Serial.parseFloat();
        ballVY = Serial.parseFloat();
        
        hasBall = true; 
        
        #ifdef LEFT_PLAYER
          ballX = SCREEN_WIDTH - ballSize; 
        #else
          ballX = 0;                       
        #endif
      }
    }
  }

  // 3. Update Ball Physics
  if (hasBall) {
    ballX += ballVX;
    ballY += ballVY;

    if (ballY <= 0 || ballY >= SCREEN_HEIGHT - ballSize) {
      ballVY = -ballVY; 
    }

    // --- LEFT PLAYER LOGIC ---
    #ifdef LEFT_PLAYER
      if (ballX <= paddleWidth && ballY + ballSize >= paddleY && ballY <= paddleY + paddleHeight) {
        ballX = paddleWidth; 
        ballVX = -ballVX;    
      }
      else if (ballX > SCREEN_WIDTH) {
        sendBall(ballY, ballVX, ballVY);
        hasBall = false;
      }
      // Left Player Missed!
      else if (ballX < 0) {
        Serial.println("<W>"); // Tell Right Player they won!
        triggerLose();
      }
    #endif

    // --- RIGHT PLAYER LOGIC ---
    #ifdef RIGHT_PLAYER
      if (ballX >= SCREEN_WIDTH - paddleWidth - ballSize && ballY + ballSize >= paddleY && ballY <= paddleY + paddleHeight) {
        ballX = SCREEN_WIDTH - paddleWidth - ballSize; 
        ballVX = -ballVX; 
      }
      else if (ballX < 0) {
        sendBall(ballY, ballVX, ballVY);
        hasBall = false;
      }
      // Right Player Missed!
      else if (ballX > SCREEN_WIDTH) {
        Serial.println("<W>"); // Tell Left Player they won!
        triggerLose();
      }
    #endif
  }

  // 4. Draw Everything
  display.clearDisplay();

  #ifdef LEFT_PLAYER
    display.fillRect(0, paddleY, paddleWidth, paddleHeight, SSD1306_WHITE);
    drawDottedLine(SCREEN_WIDTH - 1);
  #else
    display.fillRect(SCREEN_WIDTH - paddleWidth, paddleY, paddleWidth, paddleHeight, SSD1306_WHITE);
    drawDottedLine(0);
  #endif

  if (hasBall) {
    display.fillRect((int)ballX, (int)ballY, ballSize, ballSize, SSD1306_WHITE);
  }

  display.display();
}

// --- COMMUNICATION & VFX FUNCTIONS ---

void sendBall(float y, float vx, float vy) {
  Serial.print("<");
  Serial.print(y);
  Serial.print(",");
  Serial.print(vx);
  Serial.print(",");
  Serial.print(vy);
  Serial.println(">");
}

void triggerWin() {
  // JUICE: Screen Flash Effect
  display.invertDisplay(true);
  delay(100);
  display.invertDisplay(false);

  // Big Text
  display.clearDisplay();
  display.setTextSize(2);
  display.setCursor(15, 25);
  display.print("YOU WIN!");
  display.display();

  delay(2000); // Bask in glory for 2 seconds

  // Winner gets to serve the ball
  hasBall = true;
  ballX = SCREEN_WIDTH / 2;
  ballY = SCREEN_HEIGHT / 2;
  #ifdef LEFT_PLAYER
    ballVX = 3.0; // Serve right
  #else
    ballVX = -3.0; // Serve left
  #endif
}

void triggerLose() {
  hasBall = false; // Wait for winner to serve

  // JUICE: Screen Shake Effect
  for (int i = 0; i < 15; i++) {
    display.clearDisplay();
    display.setTextSize(2);
    // Draw the text at randomized coordinates to simulate shaking
    display.setCursor(10 + random(-3, 4), 25 + random(-3, 4));
    display.print("YOU LOSE");
    display.display();
    delay(30);
  }
  
  // Settle the text in the center for the rest of the pause
  display.clearDisplay();
  display.setCursor(10, 25);
  display.print("YOU LOSE");
  display.display();
  delay(1550); 
}

void drawDottedLine(int x) {
  for (int i = 0; i < SCREEN_HEIGHT; i += 4) {
    display.drawPixel(x, i, SSD1306_WHITE);
  }
}
