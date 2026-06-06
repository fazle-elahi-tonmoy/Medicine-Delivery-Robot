# Medicine Delivery Robot

An autonomous hospital medicine and organ delivery system designed to transport critical supplies between a central pharmacy and multiple hospital destinations without human intervention.

The system combines an autonomous line-following vehicle, an automated pharmacy dispensing station, multiple hospital delivery stations, a password-protected delivery terminal, environmental monitoring, and an ESP-NOW based communication network.

Unlike conventional delivery robots that only transport items, this system manages the entire workflow:

- Medicine Request
- Autonomous Pickup
- Medicine Dispensing
- Secure Transportation
- Destination Verification
- Contactless Delivery
- Environmental Monitoring
- Delivery Authentication

The architecture is fully modular and can be migrated from ESP-NOW to WiFi, LoRa, MQTT, Cellular, or cloud-based communication systems in the future.

---

# Project Demonstration

![Medicine Delivery Robot](images/Medicine_Delivery_Robot.jpeg)

The complete system consists of:

### Autonomous Delivery Vehicle

Responsible for:

- Navigation
- Medicine Transportation
- Organ Transportation
- Environmental Monitoring
- Security Enforcement

---

### Smart Pharmacy Station

Responsible for:

- Automatic Medicine Dispensing
- Vehicle Detection
- Delivery Job Handling

---

### Hospital Destination Stations

Responsible for:

- Vehicle Detection
- Location Identification
- Arrival Confirmation

---

### Secure Keypad Terminal

Responsible for:

- Delivery Requests
- Password Authentication
- Telemetry Display
- Delivery Authorization

---

# Why This Project?

Hospitals regularly face challenges when transporting:

- Emergency Medicine
- Prescription Drugs
- Blood Samples
- Organs
- Laboratory Materials

Traditional delivery methods require:

- Nurses
- Attendants
- Dedicated Transport Personnel

This results in:

- Delayed Delivery
- Human Error
- High Operating Cost
- Security Risks

This project was developed to demonstrate how autonomous robotics can improve hospital logistics.

---

# Key Features

## Autonomous Navigation

The robot follows a predefined line path using multiple IR sensors.

The vehicle can autonomously travel between:

```text
Pharmacy
Hospital 1
Hospital 2
```

without requiring human assistance.

---

## Automatic Medicine Pickup

When the vehicle reaches the pharmacy:

```text
Pharmacy Detects Vehicle
```

↓

```text
Medicine Dispensing Starts
```

↓

```text
Medicine Loaded
```

↓

```text
Vehicle Continues Delivery
```

---

## Password Protected Delivery

Before medicine can be collected:

```text
Authorized Personnel
```

must enter a valid password.

Without authentication:

```text
Medicine Compartment Remains Locked
```

---

## Contactless Delivery System

The delivery compartment opens automatically after successful authentication.

No physical contact with the robot is required.

---

## Organ Transport Cooling System

The robot continuously monitors:

- Temperature
- Humidity

during transportation.

A dedicated cooling relay can be activated to preserve sensitive medical materials.

---

## Real-Time Telemetry

Environmental data is transmitted through ESP-NOW.

Parameters include:

- Temperature
- Humidity
- Current Position
- Delivery Status

---

## Multi-Destination Support

The system currently supports:

```text
Pharmacy
Hospital 1
Hospital 2
```

but can easily be expanded to dozens of destinations.

---

# System Architecture

```text
                      Keypad Terminal
                             │
                             │
                             ▼

                     ESP-NOW Network

                             │

        ┌────────────────────┼────────────────────┐
        │                    │                    │

        ▼                    ▼                    ▼

   Pharmacy           Delivery Vehicle      Hospital Nodes

        │                    │                    │

        ▼                    ▼                    ▼

Medicine Load      Navigation & Security    Delivery Point
```

---

# Network Architecture

The project uses:

```cpp
ESP-NOW
```

for all communication.

Each node has its own MAC address.

---

## Vehicle Node

Responsible for:

- Navigation
- State Management
- Environmental Monitoring
- Door Control

---

## Pharmacy Node

Responsible for:

- Medicine Dispensing
- Vehicle Detection

---

## Hospital Nodes

Responsible for:

- Position Identification
- Arrival Notification

---

## Keypad Node

Responsible for:

- Password Verification
- Delivery Authorization
- User Commands

---

# Message Protocol

The system uses a custom packet structure.

```cpp
typedef struct {
  uint8_t type;
  float temp;
  float hum;
  char pos;
  char dest;
  char cmd;
  uint8_t passResult;
  uint32_t param;
} msg_t;
```

---

## Supported Message Types

| Type | Purpose |
|--------|----------|
| MSG_TELEMETRY | Sensor Data |
| MSG_CMD | Delivery Commands |
| MSG_POSITION | Location Detection |
| MSG_REQUEST | Medicine Request |
| MSG_JOB_DONE | Dispensing Completed |
| MSG_PASS_REQ | Password Request |
| MSG_PASS_RESP | Password Result |

---

# Vehicle State Machine

One of the most advanced parts of the project is the vehicle state machine.

From the firmware:

```cpp
enum VehicleState
```

The robot transitions through multiple delivery stages.

---

## Idle State

```cpp
VS_IDLE
```

Waiting for delivery assignment.

---

## Moving To Pharmacy

```cpp
VS_MOVING_TO_START
```

Robot navigates toward pharmacy.

---

## Pharmacy Loading Sequence

```cpp
VS_AT_START_OPEN_SEQUENCE
```

Vehicle prepares for loading.

---

## Waiting For Medicine

```cpp
VS_WAITING_FOR_JOB
```

Robot waits until dispensing completes.

---

## Preparing For Delivery

```cpp
VS_CLOSE_AND_PREPARE_DROP
```

Compartment secured.

---

## Moving To Destination

```cpp
VS_MOVING_TO_DROP
```

Vehicle navigates toward target hospital.

---

## Destination Authentication

```cpp
VS_ARRIVED_AT_DROP_WAIT_PASS
```

Password verification required.

---

## Contactless Delivery

```cpp
VS_WAIT_FOR_IR_AND_OPEN
```

Authorized recipient detected.

---

## Delivery Active

```cpp
VS_DOORS_OPEN_ACTIVE
```

Medicine available for collection.

---

# Pharmacy Automation System

The pharmacy node uses:

```cpp
Ultrasonic Detection
```

to detect the arriving vehicle.

---

## Vehicle Detection

```cpp
detectDistance = 20cm
```

When detected:

```cpp
m.type = MSG_POSITION;
m.pos = 'F';
```

is sent.

---

# Medicine Dispensing Mechanism

The pharmacy contains:

```cpp
RELAY_PIN
```

which activates the dispensing system.

From the firmware:

```cpp
relayDuration = 3000 ms
```

The dispenser remains active for:

```text
3 Seconds
```

to release medicine into the vehicle compartment.

---

# Pharmacy Workflow

```text
Vehicle Arrives
        │
        ▼

Pharmacy Detects Vehicle
        │
        ▼

Vehicle Requests Medicine
        │
        ▼

Dispensing Relay Activates
        │
        ▼

Medicine Released
        │
        ▼

JOB_DONE Sent
        │
        ▼

Vehicle Continues
```

---

# Hospital Detection System

Each hospital station uses:

```cpp
Ultrasonic Sensor
```

to detect the robot.

---

## Hospital 1

```cpp
MY_POS = 'H'
```

---

## Hospital 2

```cpp
MY_POS = 'h'
```

---

Upon detection:

```cpp
MSG_POSITION
```

is transmitted back to the robot.

This allows precise location identification without relying on GPS.

---

# Security System

One of the most important features of the project.

---

## Password Protected Delivery

When the robot reaches destination:

```cpp
sendPassRequestToKeypad();
```

The keypad receives:

```cpp
MSG_PASS_REQ
```

and requests authentication.

---

# Password Verification

From the keypad firmware:

```cpp
const String CORRECT_PASSWORD = "135116";
```

Only authorized personnel can access delivered medicine.

---

# Authentication Workflow

```text
Robot Arrives
       │
       ▼

Password Requested
       │
       ▼

User Enters Password
       │
       ▼

Verification
       │
       ▼

PASS_RESP
       │
       ▼

Door Unlock
```

---

# Contactless Delivery System

After successful authentication:

```text
Medicine Compartment Opens
```

using servo-controlled doors.

The recipient can collect the medicine without touching any control interface.

---

# Servo Controlled Doors

The vehicle uses two independent servo motors.

---

## Door 1

```cpp
DOOR1_PIN = 18
```

---

## Door 2

```cpp
DOOR2_PIN = 19
```

---

# Automatic Door Closing

From the firmware:

```cpp
DOOR_AUTO_CLOSE_MS = 10000
```

The doors automatically close after:

```text
10 Seconds
```

preventing accidental exposure of medicines.

---

# Environmental Monitoring

The vehicle continuously monitors:

```cpp
DHT11
```

sensor readings.

Parameters:

- Temperature
- Humidity

---

# Telemetry Transmission

Every:

```cpp
TELEMETRY_INTERVAL = 2000
```

milliseconds,

the vehicle sends:

```text
Temperature
Humidity
Current Position
Delivery Status
```

to the keypad terminal.

---

# Organ Transportation Support

The vehicle contains a dedicated cooling relay.

```cpp
RELAY_COOLING
```

This allows future integration of:

- Thermoelectric Coolers
- Refrigeration Systems
- Medical Storage Compartments

for transporting:

- Blood Samples
- Vaccines
- Organs
- Temperature Sensitive Medicines

---

# Line Following Navigation

The robot uses:

```cpp
6 IR Sensors
```

for navigation.

From the firmware:

```cpp
int sensor_pin[6] =
{
36,39,34,35,32,33
};
```

The vehicle continuously calculates line position and adjusts motor outputs accordingly.

---

# Why Line Following?

Compared to GPS navigation:

- Works indoors
- More reliable in hospitals
- Lower cost
- Higher precision
- Easier maintenance

---

# Delivery Workflow

```text
Delivery Request
        │
        ▼

Vehicle Assigned
        │
        ▼

Navigate To Pharmacy
        │
        ▼

Medicine Loaded
        │
        ▼

Navigate To Hospital
        │
        ▼

Password Verification
        │
        ▼

Contactless Door Opening
        │
        ▼

Medicine Collected
        │
        ▼

Doors Close
        │
        ▼

Delivery Complete
```

---

# Scalability

Although the current implementation uses:

```text
ESP-NOW
```

the architecture is intentionally modular.

Communication can be migrated to:

- WiFi
- MQTT
- LoRa
- GSM
- LTE
- Private Hospital Network
- Cloud Server Infrastructure

without changing the overall workflow.

---

# Applications

- Smart Hospitals
- Medicine Delivery
- Organ Transportation
- Laboratory Sample Transportation
- Healthcare Automation
- Contactless Logistics
- Industrial Material Delivery
- Warehouse Robotics

---

# Repository Structure

```text
Medicine Delivery Robot/

├── Vehicle_With_LFR_Telem/
│   ├── Vehicle_With_LFR_Telem.ino
│   ├── lfr.ino
│   ├── motor.ino
│   ├── servo.ino
│   ├── telem.ino
│   ├── pharma.ino
│   ├── pass.ino
│   ├── parsing.ino
│   ├── peer.ino
│   └── callback.ino
│
├── Pharmacy/
│   ├── Pharmacy.ino
│   └── callback.ino
│
├── hospital/
│   └── hospital.ino
│
├── Keypad/
│   ├── Keypad.ino
│   └── callback.ino
│
├── images/
│
└── README.md
```

---

# Future Improvements

Potential future upgrades include:

- RFID Staff Authentication
- Fingerprint Verification
- QR Code Delivery Validation
- GPS Assisted Outdoor Navigation
- SLAM Based Navigation
- Cloud Dashboard
- Central Hospital Monitoring Server
- Fleet Management
- Battery Monitoring
- Autonomous Charging Station
- AI Route Optimization

---

# Developer

**Developed by:**  
Fazle Elahi Tonmoy

Robotics Engineer  
Founder, Robodemy

Specializing in:

- Healthcare Robotics
- Autonomous Systems
- Embedded Systems
- Industrial IoT
- Smart Logistics

---

# License
This project is released for educational, research, and healthcare automation demonstration purposes.
You are welcome to study, modify, and adapt the project for learning, research, and non-commercial applications.
Attribution is appreciated when using this project as a reference for robotics, logistics automation, and healthcare technology development.