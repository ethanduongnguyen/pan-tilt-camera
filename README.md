# Pan-Tilt Camera

 This project showcases the development of a pan-tilt camera module using an ESP32-CAM and a dual-axis servo actuator. It uses OpenCV and MediaPipe Tasks API to track a human body in real-time, sending that information to an ESP32 to calculate servo adjustments to keep the target centered.

 ## Materials
 - ESP32-CAM
 - MG90D servos (2x)
 - ESP32
 - LM2596 buck converter
 - 3s 12V LiPo battery
 - Jumper wires

## Roadmap
- [X] Design and 3D print servo housing and brackets
- [X] Assemble hardware prototype
- [X] Assemble electronics using breadboard
- [X] Develop computer-vision pipeline in Python
- [X] Establish communication between Python script and ESP32/ESP32-CAM
- [X] Write software for calculating servo adjustments
- [ ] Develop custom PCB for electronics
- [ ] Design and 3D print new housing, inspired by the Star Wards BD-1 droid

## Goal
Develop a smooth, human-tracking camera module. This project is phase one of a larger wheel-legged robot project inspired by Mondo Robotics' Beni robot.
