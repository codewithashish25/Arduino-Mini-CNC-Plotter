# Arduino Mini CNC Plotter

A small-scale, Arduino-based CNC plotter prototype developed to demonstrate computer numerical control, stepper-motor actuation, and automated pen plotting.

## Project overview

This project explores how a digital design can be translated into physical pen movement. The prototype uses an Arduino Uno and stepper motors to move a pen mechanism along the X and Y axes, with a third motor mechanism for pen lift/lower control on the Z axis.

The project presentation describes a workflow based on preparing a design, generating G-code, sending the instructions to the controller, and moving the plotter mechanism.

## Prototype photographs

### Overall prototype
![Overall prototype](Images/prototype-overview.webp)

### Arduino and wiring
![Arduino and wiring](Images/arduino-and-wiring.webp)

### Stepper-motor assembly
![Stepper-motor assembly](Images/stepper-motor-assembly.webp)

### Project workspace
![Project workspace](Images/project-workspace.webp)

## Hardware

The project presentation lists the following components:

| Component | Role |
|---|---|
| Arduino Uno | Main controller |
| 28BYJ-48 stepper motors | Mechanical axis movement |
| ULN2003 motor-driver boards | Interface for driving the stepper motors |
| 3D-printed frame | Mechanical structure |
| Jumper wires | Electrical connections |
| 9V power supply | Shown in the presentation's circuit diagram |

The presentation's circuit diagram shows three motor-driver channels for the three motor axes. Confirm the exact wiring and power requirements against the actual hardware before rebuilding the circuit.

## Software and design tools

The project presentation lists:
- Arduino IDE
- JSCut
- Universal G-code Sender (UGS)
- Inkscape
- GrabCAD

## Working concept

1. Prepare a 2D design.
2. Convert the design into toolpaths / G-code using the listed design workflow.
3. Send the G-code to the controller using the sender software.
4. The Arduino-based control system coordinates the stepper motors.
5. The pen mechanism moves over the paper to reproduce the design.

## Repository contents

```text
Arduino-Mini-CNC-Plotter/
├── README.md
├── Images/
│   ├── prototype-overview.webp
│   ├── arduino-and-wiring.webp
│   ├── stepper-motor-assembly.webp
│   └── project-workspace.webp
├── Hardware/
│   └── components.md
└── Documentation/
    └── CNC-PLOTTER-Presentation.pptx
```

## Current documentation status

This repository documents the physical prototype and the information available in the original project presentation and photographs.

**The original Arduino firmware/source code was not available when this repository was prepared, so no `.ino` file is included.** The repository does not claim to contain verified firmware or a complete reproducible build guide.

## Limitations noted in the project presentation

- Limited working area.
- Relatively low operating speed.
- Precision depends on motor quality and frame stability.
- Intended for plotting rather than heavy machining.

## Contributors

- Ashish Jaison
- Kanishk M
- Mohammad Saad
- Melvin S Jacob

## Project domain

Embedded Systems · Robotics · CNC Automation · Arduino
"# Arduino-Mini-CNC-Plotter" 
