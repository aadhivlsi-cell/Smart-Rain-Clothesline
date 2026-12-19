SMART RAIN DETECTION & AUTOMATIC CLOTHES PROTECTION SYSTEM
Files:
1. Complete_Project_Report.docx — report, wiring overview, budget, testing, viva and demo script.
2. Project_Presentation.pptx — 10-slide presentation.
3. Smart_Clothesline_ESP32.ino — ESP32 firmware starter.
4. Wiring_Overview.png — functional wiring overview.

IMPORTANT BEFORE POWER-UP
- Calibrate rain sensor ADC thresholds in the sketch.
- Confirm motor direction and limit-switch operation with motor unloaded.
- Use a fused motor supply sized for motor stall current.
- Join ESP32 and BTS7960 grounds; never apply 12 V to ESP32 pins.
- Install Blynk library and fill in the template ID, auth token and Wi-Fi credentials.
- The sketch uses ESP32 Arduino core 3.x LEDC functions.
- Verify the exact BTS7960 terminal labels and switch wiring on your hardware.
