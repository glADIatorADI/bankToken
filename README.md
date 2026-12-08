# Offline Edge-AI Facial Recognition Bank Token Kiosk

An edge-AI biometric token management system running fully offline on an STM32F446RET6 microcontroller to automate banking queue issuance without cloud dependencies.

## Impact & Highlights
* **100% Offline Inference:** Executes an INT8-quantized Convolutional Neural Network (CNN) directly on bare-metal hardware for low-latency, privacy-preserving biometric verification.
* **Automated Queue Management:** Streamlines customer check-in and token dispensing by replacing manual slip entry with local facial authentication.
* **HAL-Driven Architecture:** Built using structured STM32 HAL firmware for deterministic peripheral control and system-level interface management.

## Technology Stack
* **Hardware:** STM32F446RET6 Microcontroller
* **Firmware & Tools:** Embedded C, STM32CubeMX, STM32CubeIDE, STM32 HAL
* **Edge AI:** INT8-Quantized CNN

## License
Copyright © 2026 Manthan Jain. All Rights Reserved.
