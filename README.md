🚀 Sky Fighter - Arduino Game

Welcome to the Sky Fighter project! This is a fun, retro space shooter arcade game that you can build yourself using an Arduino. Fight through levels, defeat giant bosses, collect coins, and unlock cool new spaceships!

---

## 🎮 What Makes This Game Fun?

- 20 Exciting Levels: Blast your way through waves of space enemies.
- Epic Boss Fights: Every 5 levels, a giant boss appears! Defeat them to fully heal your ship.
- Unlockable Spaceships: Collect coins to unlock 8 different planes in the in-game store.
- Power-ups: Grab floating items for Double Shots, Shields, and Health repairs.
- Real Lights and Sounds: Three glowing LEDs show your exact health, and a buzzer plays sound effects!

---

## 🛠️ What You Need (Hardware)

To build this game, grab these parts:

- 1x Arduino Uno (your game's brain)
- 1x 0.96 inch OLED Display (the small screen where the game plays)
- 5x Push Buttons (for your controls)
- 3x LEDs (Red, Yellow, Green - to show your health)
- 3x Resistors (270 ohm or 330 ohm - to protect your LEDs)
- 1x Buzzer (for sound effects)
- Breadboard and Jumper Wires (to connect everything)

---

## 🔌 How to Connect Everything (Wiring Guide)

Don't worry, it's easy if you follow this step-by-step!

### 1. The Screen (OLED Display)
Connect the 4 pins from the screen to your Arduino:
- VCC -> 5V
- GND -> GND
- SDA -> Pin A4
- SCL -> Pin A5

### 2. The Game Buttons
Connect one side of each button to the Arduino pin listed below, and the other side of the button to any GND pin on the Arduino.
- Move Left Button -> Pin D2
- Move Right Button -> Pin D3
- Move Up Button -> Pin D4
- Fire Weapon Button -> Pin D5
- Pause and Store Button -> Pin D6

### 3. Sound and Health Lights
- Buzzer Positive Pin -> Pin D8 (Connect the other buzzer pin to GND)
- Health Light 1 -> Pin D9 (Use a resistor here)
- Health Light 2 -> Pin D10 (Use a resistor here)
- Health Light 3 -> Pin D11 (Use a resistor here)

---

## 📲 Setting Up Your Computer

Before sending the code to your Arduino, make sure you have these two free tools installed in your Arduino IDE (go to Sketch -> Include Library -> Manage Libraries):
1. Adafruit GFX Library
2. Adafruit SSD1306

---

## 🕹️ How to Play the Game

- On the Title Screen: Press the Fire Button to start flying, or the Up Button to open the Ship Store.
- While Flying: Use Left, Right, and Up to steer your ship. Press Fire to shoot!
- Need a Break?: Press the Pause Button to stop the game or buy new planes.

Have fun building and playing your very own arcade game!

🤝 Community Support & Feedback
This is the first project I am uploading to this repository! As I continue to develop and share more work, I would love to hear from you. If you encounter any bugs, have questions, or spot areas for improvement, please reach out or let me know. I am eagerly waiting for your feedback and truly appreciate your support!
