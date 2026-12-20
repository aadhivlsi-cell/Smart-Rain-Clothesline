# Smart rain clothesline

**ESP32 · Blynk · BTS7960**

An ESP32 reads a rain sensor and commands a motor to retract a clothesline. The Blynk dashboard reports rain, position and automatic mode.

[Firmware](Smart_Clothesline_ESP32.ino) · [Project report](Complete_Project_Report.docx) · [Slides](Project_Presentation.pptx)

![Wiring overview](Wiring_Overview.png)

### Blynk dashboard

| Pin | Signal |
| --- | --- |
| V0 | Rain detected |
| V1 | Position state |
| V2 | Automatic mode |
| V3 | Raw rain sensor reading |
| V4 | Manual retract command |

## Setup checklist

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

## Try your own version

Record the dry and wet readings on V3 and document how you chose the threshold. Fork the repository to experiment and open an issue with your findings. If this guide helped you build the project, a star helps others find it.
