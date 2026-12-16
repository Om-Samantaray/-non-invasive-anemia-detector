HemoSense: Arduino-Based Non-Invasive Anemia Screening Detector

A compact, low-cost biomedical hardware prototype that acquires fingertip photoplethysmography (PPG) signals using a MAX30102 optical sensor, processes red and infrared light attenuation on an Arduino Uno, and displays pulse rate (BPM) alongside a preliminary hemoglobin (Hb) screening category on an SSD1306 OLED display.
Disclaimer: This is an educational and preliminary screening prototype developed for Design Thinking and Methodology (21DCS201P) at SRM Institute of Science and Technology. Hemoglobin estimates must be clinically calibrated and validated against standard laboratory Complete Blood Count (CBC) tests before any medical use.

🔬 Working Principle & System Architecture

1. Optical Sensing (PPG): The MAX30102 emits Red and Infrared (IR) light into the fingertip and measures reflected light containing a baseline DC component and a pulsatile AC component synchronized with cardiac beats.
2. Adaptive Beat Detection: A 32-sample rolling buffer (HISTORY_SIZE = 32) dynamically tracks the signal baseline, peak, and valley to detect valid cardiac pulses (40–200 BPM) and reject motion artifacts or empty-sensor noise.
3. Preliminary Hb Estimation: Computes the Red-to-IR attenuation ratio smoothed via an exponential moving average (hbSmooth) to classify readings into three screening categories:
	• Normal (≥ 12.0 g/dL)
	• At Risk (10.0 - 11.9 g/dL)
	• Possible Anemia (< 10.0 g/dL)

🛠️ Hardware Components & Wiring


Component	Purpose	Key Specifications
Arduino Uno
	Main Microcontroller	ATmega328P; I²C via A4 (SDA), A5 (SCL)
MAX30102 Module
	Red/IR Optical PPG Sensor	I²C Address: 0x57 (3.3V logic/supply)
SSD1306 OLED
	Real-time UI & Readings	128×64 px; I²C Address: 0x3C


I²C Pin Connections

• MAX30102 & OLED SDA → Arduino A4
• MAX30102 & OLED SCL → Arduino A5
• MAX30102 & OLED VCC → 3.3V (regulated breakout supply)
• MAX30102 & OLED GND → GND (Common ground)

📂 Repository Structure

• firmware/HemoSense.ino — Complete Arduino C++ source code (FIFO acquisition, adaptive beat detection, EMA smoothing, and OLED UI).
• docs/HemoSense_Project_Report.pdf — Full technical documentation, hardware/software block diagrams, and prototype testing photos.

⚙️ Libraries Required (Arduino IDE)

Install these libraries via the Arduino Library Manager before compiling:
1. SparkFun MAX3010x Pulse and Proximity Sensor Library (MAX30105.h)
2. Adafruit GFX Library (Adafruit_GFX.h)
3. Adafruit SSD1306 (Adafruit_SSD1306.h)

👥 Team & Credits

• Om Samantaray (Lead Developer) — Department of Biomedical Engineering, SRMIST Kattankulathur
• Team Members: Siddhi, Guru Sravan, Pranim, Lhab
• Faculty Guide: Dr. P. Muthu
