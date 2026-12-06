# Neural-Network-Assisted Adaptive PID Controller for DC Motor Speed Regulation

A hybrid AI and Embedded Systems project that uses a Multilayer Perceptron (MLP) neural network to estimate PID controller gains for DC motor speed regulation.

The project combines Python-based mathematical motor simulation, neural network training using PyTorch, and embedded C implementation on an STM32F103CB microcontroller using Keil µVision.

---

## Project Overview

Traditional PID controllers use fixed gain values (Kp, Ki, Kd). This project explores a neural-network-assisted adaptive PID approach in which a trained neural network predicts PID gains from control-related input features.

The project is divided into two main environments:

1. **Python Environment:** DC motor mathematical modeling, dataset generation, neural network training, and simulation-based evaluation.
2. **Embedded Environment:** Neural network inference and PID control implementation using STM32F103CB in Keil µVision.

The trained neural network parameters are exported into C header files and integrated into the embedded application.

## System Architecture

```text
       Python Development Environment
                    |
                    v
        DC Motor Mathematical Model
                    |
                    v
             Dataset Generation
              (60,000 Samples)
                    |
                    v
          Neural Network Training
                 (PyTorch)
                    |
                    v
          Model Evaluation
                    |
                    v
       Export Weights and Scalers
                    |
                    v
          C Header Files
        nn_weights.h / scaler.h
                    |
                    v
       STM32F103CB Embedded System
                    |
                    v
         Neural Network Inference
                    |
                    v
          Adaptive PID Control
                    |
          +---------+---------+
          |                   |
          v                   v
      TIM1 PWM             USART1
       (PA8)             Monitoring
          |
          v
     GPIOC (PC13)
   Digital Verification
```

## Technologies Used

| Category | Technologies |
|---|---|
| Programming Languages | Python, Embedded C |
| Machine Learning | PyTorch |
| Numerical Computing | NumPy |
| Data Visualization | Matplotlib |
| Microcontroller | STM32F103CB |
| Embedded IDE | Keil µVision |
| Compiler | ARM Compiler V6.24 |
| Development Environment | Google Colab |

## Neural Network Design

A Multilayer Perceptron (MLP) is used to predict the three PID controller gains.

**Network Architecture:**

```text
Input Layer: 5 Features
        |
        v
Hidden Layer 1: 64 Neurons
        |
       ReLU
        |
        v
Hidden Layer 2: 32 Neurons
        |
       ReLU
        |
        v
Output Layer: 3 Neurons
        |
        v
     Kp, Ki, Kd
```

**Input Features:**
- Current error
- Previous error
- Integral error
- Change in error
- Actual motor speed (RPM)

**Output Parameters:**
- Proportional gain (Kp)
- Integral gain (Ki)
- Derivative gain (Kd)

The training dataset contains 60,000 samples, divided into:

| Dataset | Samples |
|---|---:|
| Training | 42,000 |
| Validation | 9,000 |
| Testing | 9,000 |
| **Total** | **60,000** |

The target PID gains are generated using a heuristic teacher-gain strategy.

## DC Motor Mathematical Model

The motor is modeled in Python using electrical and mechanical parameters.

| Parameter | Value |
|---|---:|
| Supply Voltage | 12 V |
| Armature Resistance | 2 Ω |
| Armature Inductance | 0.5 H |
| Torque Constant | 0.05 |
| Back EMF Constant | 0.05 |
| Moment of Inertia | 0.0001 |
| Friction Coefficient | 0.00002 |
| Load Torque | 0.05 Nm |

**Simulation Configuration:**
- Target speed: 1500 RPM
- Simulation duration: 6 seconds
- Time step: 0.001 seconds

## Embedded System Implementation

The trained neural network parameters are integrated into an STM32F103CB embedded C application.

**Peripheral Configuration:**

| Peripheral | Configuration | Purpose |
|---|---|---|
| TIM1 | Channel 1, PA8 | PWM compare update |
| USART1 | PA9 (TX), PA10 (RX) | Serial communication |
| GPIOC | PC13 | Digital output verification |

The embedded application performs neural network inference, estimates PID gains, calculates the PID control output, and updates the PWM duty-cycle command.

Runtime information is transmitted through USART1 for monitoring.

**Important:** The embedded demonstration uses software-generated RPM feedback. It does not use a physical motor, encoder, or speed sensor.

## Simulation Results

The Python-based mathematical simulation was evaluated with a reference speed of 1500 RPM.

| Metric | Adaptive PID |
|---|---:|
| Target Speed | 1500 RPM |
| Maximum Speed | 1756.85 RPM |
| Final Speed | Approximately 1500.01 RPM |
| Overshoot | 17.12% |
| Settling Time | 1.405 s |

### Neural Network Evaluation

| Output | Test MAE |
|---|---:|
| Kp | 0.00001043 |
| Ki | 0.00001568 |
| Kd | 0.00000617 |

### Controller Comparison

The conventional PID controller achieved better transient performance in the conducted simulation:

| Metric | Adaptive PID | Conventional PID |
|---|---:|---:|
| Overshoot | 17.12% | 15.85% |
| Settling Time | 1.405 s | 0.635 s |

This comparison shows that neural-network-assisted gain prediction does not automatically guarantee better control performance.

## Keil Build and Verification

The embedded application was compiled using ARM Compiler V6.24.

| Build Information | Result |
|---|---:|
| Errors | 0 |
| Warnings | 0 |
| Code Size | 4668 bytes |
| RO-data | 10652 bytes |
| RW-data | 4 bytes |
| ZI-data | 1648 bytes |

The following were checked in the Keil simulation environment:

- Successful compilation
- UART serial output
- Runtime variables through the Watch Window
- GPIOC PC13 output state
- Peripheral register configuration

**Note:** The TIM1 PWM waveform was not successfully verified in the Keil Logic Analyzer. USART1 transmission was observed; USART1 reception was not separately tested.

## Repository Structure

```text
Adaptive-PID-DC-Motor/
│
├── Code/
│   ├── main.c
│   ├── nn_weights.h
│   └── scaler.h
│
├── notebooks/
│   └── training_notebook.ipynb
│
├── Figures/
│   ├── RPM_Graph.png
│   ├── PWM_Graph.png
│   ├── 01_Build_Success.png
│   ├── 02_UART_Output.png
│   ├── 03_Watch_Window.png
│   ├── 04_Peripheral_Registers.png
│   └── 05_GPIOC_PC13_Verification.png
│
├── Report/
│   └── Adaptive_PID_Project_Report.pdf
│
└── README.md
```

*The notebook and report filenames above are suggested organization names. Add the actual files to the repository.*

## Limitations

The current implementation has several limitations:

1. No physical DC motor testing was performed.
2. The embedded application uses software-generated RPM feedback.
3. The neural network training targets are based on a heuristic teacher strategy.
4. Python mathematical simulation and embedded software feedback are separate experiments.
5. PWM waveform generation was not successfully verified through the Keil Logic Analyzer.
6. ADC, DMA, and encoder-based speed measurement are not implemented.

## Future Work

Possible improvements include:

- Integrating a physical DC motor and motor driver.
- Implementing real-time RPM measurement using an encoder.
- Verifying PWM output using hardware measurement tools.
- Improving neural network training and PID gain optimization.
- Comparing adaptive PID with other advanced control strategies.
- Evaluating embedded execution time and memory usage.
- Integrating ADC, DMA, and additional STM32 peripherals.


## Course Information

- **University:** Zhengzhou University
- **School:** School of Computer Science and Artificial Intelligence
- **Course:** Introduction to Embedded Systems
- **Course Code:** 244066
- **Semester:** Fall 2026
- **Group:** 04

## Learning Outcomes

Through this project, we explored:

- Neural network development and training using PyTorch.
- Mathematical modeling of DC motor systems.
- PID control principles and adaptive gain prediction.
- Exporting trained neural network parameters for embedded inference.
- STM32 peripheral configuration and embedded C programming.
- Simulation-based evaluation and embedded software debugging.

## Acknowledgment

This project was developed as part of the Introduction to Embedded Systems course at Zhengzhou University.

**Project Title:** Neural-Network-Assisted Adaptive PID Controller for DC Motor Speed Regulation.
