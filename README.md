This repository contains the firmware for the Central Electronic Control Unit (ECU), which acts as the Master Node in this distributed Adaptive Front-lighting System (AFS).

The ECU is powered by an ESP32 microcontroller and is responsible for real-time sensor data fusion, user input processing, and system-wide coordination.

Key Features
  - Sensor Data Fusion: Continuously acquires and processes environmental and vehicle dynamics data from an MPU6050 (Gyro/Accelerometer), Time-of-Flight (ToF) distance sensor, Photodiode (ambient light), and a Humidity sensor.

  - User Input Management: Monitors manual push buttons and a high-precision Bourns potentiometer simulating the steering wheel angle.

  - Custom Communication Protocol: Packages and broadcasts synchronized control strings to the peripheral headlight modules (Slave Nodes) via a robust asynchronous UART (Serial) interface.

  - Intelligent Decision Making: Runs the core algorithms for automated low/high beam switching, fog light activation, and active leveling calculations.

Hardware Stack
  - Microcontroller: ESP32 (NodeMCU)

  - Dynamics Sensor: MPU6050 (6-DoF IMU via I2C)

  - Range Finder: VL53L0X / VL53L1X (Time-of-Flight via I2C)

  - Steering Input: Bourns Precision Potentiometer (Analog Input)

  - Environment Sensors: Photodiode & DHT22/Humidity Sensor

Note: This module works in tandem with the Left and Right Headlight Slave Units to form a complete, decentralized automotive lighting network.
