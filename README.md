# Line_following_robot
An autonomous Line Following Robot built using NodeMCU ESP8266, IR sensors, and an L298N motor driver. It detects and follows a predefined black path on a white surface using real-time sensor feedback. The system enables automatic navigation, accurate path tracking, and obstacle-free movement with minimal human intervention.


1. Project Overview
The Line Following Robot is an autonomous robotic vehicle designed to follow a predefined path, usually a black line on a white surface, without human intervention. It uses IR (Infrared) sensors to detect the line and an ESP8266 NodeMCU microcontroller to process sensor signals and control the movement of DC motors through an L298N motor driver.

The robot continuously monitors the path and automatically adjusts its direction based on sensor feedback. It demonstrates the practical application of embedded systems, robotics, automation, and sensor-based navigation.
2. Components Used
Component	Purpose
NodeMCU ESP8266	Main microcontroller
IR Sensors	Detect black and white surfaces
L298N Motor Driver	Controls DC motor movement
DC Gear Motors	Provide movement
Robot Chassis	Mechanical body
Wheels	Enable movement
Battery	Supplies power
Jumper Wires	Electrical connections

3. Working Principle
The robot works on the principle of infrared light reflection.
- IR sensors emit infrared light toward the surface.
- White surfaces reflect more infrared light.
- Black surfaces absorb more infrared light.
- Sensors detect the difference and send digital signals to the NodeMCU.
- The NodeMCU processes the sensor readings and controls the motors through the L298N motor driver.
Sensor logic in your project:
- LOW = Black surface detected.
- HIGH = White surface detected.
Based on sensor readings, the robot performs the following movements:
Left Sensor	Right Sensor	Robot Action
LOW	LOW	Move forward
HIGH	LOW	Turn left
LOW	HIGH	Turn right
HIGH	HIGH	Stop / gap detection

Note: This is the basic two-sensor control logic; actual behaviour depends on your programmed conditions.
4. Hardware Connections
Your project uses the following configuration:
Component	NodeMCU Connection
Left IR Sensor	GPIO 35*
Right IR Sensor	GPIO 34*
L298N Motor Driver	Configured GPIO pins
Motor A	L298N Output A
Motor B	L298N Output B

Important: GPIO 34 and GPIO 35 belong to the ESP32, not the ESP8266 NodeMCU. If your actual board is ESP8266, these pin numbers need to be corrected.
5. Special Features
1. Automatic Navigation: Follows a predefined path without manual control.
2. IR-Based Detection: Identifies black and white surfaces using infrared sensors.
3. Real-Time Control: Adjusts motor movement based on continuous sensor feedback.
4. Gap Detection: Detects interruptions in the path and stops temporarily.
5. Wireless Web Interface: Provides a web-based interface through the NodeMCU access point.
6. Autonomous Operation: Reduces the need for human intervention.
6. Applications
- Automated material transportation.
- Industrial automation systems.
- Smart warehouses.
- Educational robotics projects.
- Automated guided vehicles (AGVs).
- Robotics and embedded systems research.
7. Advantages
- Low-cost implementation.
- Simple hardware architecture.
- Easy to operate and maintain.
- Real-time path detection.
- Reduces manual operation.
- Can be extended with additional sensors and features.
