⚡ 32-Point FFT Acceleration on Zynq (PS vs PL using AXI DMA)

This project implements a 32-point Fast Fourier Transform (FFT) on a Zynq-7000 SoC, comparing:

🧠 Software FFT on ARM Cortex-A9 (Processing System - PS)

⚡ Hardware FFT on FPGA Fabric (Programmable Logic - PL)

🔁 Data transfer using AXI DMA

The objective is to evaluate performance gains achieved through hardware acceleration.

🏗 System Architecture
4
Architecture Overview

Input data is stored in DDR memory (PS side).

Software FFT is computed on ARM (C implementation).

For hardware execution:

Data is transferred from PS → PL via AXI DMA.

FFT is computed inside FPGA.

Results are transferred back via AXI DMA.

Execution times are measured using XTime.

🧮 Software FFT (Processing System)

Implemented fully in C using:

Bit-reversal permutation

5-stage radix-2 FFT

Precomputed twiddle factors

Complex arithmetic (<complex.h>)

Execution time measured using XTime_GetTime()

Key Functions

bitreverse() — Reorders input data

FFT_stages() — Performs 5 butterfly stages

Timing measured around full FFT execution

⚡ Hardware FFT (Programmable Logic)

Custom FFT IP implemented in FPGA

Connected via AXI-Stream

Data transfer handled by AXI DMA

Bidirectional DMA:

PS → PL (Input)

PL → PS (Output)

DMA Flow
XAxiDma_SimpleTransfer(... XAXIDMA_DMA_TO_DEVICE);
XAxiDma_SimpleTransfer(... XAXIDMA_DEVICE_TO_DMA);


Transfers are blocking until completion using:

while (XAxiDma_Busy(...));

📊 Result Verification

For each output sample:

Real and imaginary parts compared

Tolerance = 0.0001

Mismatch printed if deviation exceeds threshold

if (diff_real >= 0.0001 || diff_imag >= 0.0001)


Ensures correctness of hardware FFT against software reference.

⏱ Execution Time Comparison

Execution time calculated as:

time = (end - start) / (COUNTS_PER_SECOND / 1000000);

Implementation	Measured Time (µs)
PS (ARM)	Measured using XTime
PL (FPGA)	Measured using XTime
Expected Observation

Hardware FFT achieves significantly lower execution time compared to software implementation due to parallel computation in FPGA fabric.

🛠 Tools & Technologies

Vivado

Vitis SDK

Zynq-7000 SoC

AXI DMA IP

C (Embedded)

UART for output logging

📌 How to Run

Open Vivado project

Generate Bitstream

Export hardware to Vitis

Build and run main.c

Observe UART output for:

FFT results

Mismatch report

Execution time comparison

📈 Engineering Concepts Demonstrated

Hardware acceleration

AXI protocol usage

DMA-based data movement

PS–PL communication

Embedded performance benchmarking

Fixed-size radix-2 FFT implementation

Real-time result verification

👨‍💻 Author

Abinav Srivastav
B.Tech, IIIT-Delhi
Interested in Embedded Systems, FPGA Acceleration, and Hardware-Software Co-Design

If you'd like, I can now:

🔥 Rewrite this to sound more “Qualcomm internship level”

🧠 Help you add a “Key Learnings” section for interviews

🎯 Convert this into a strong resume bullet point
