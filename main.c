//
/*
* Copyright (C) 2009 - 2014 Xilinx, Inc.  All rights reserved.
*
* Permission is hereby granted, free of charge, to any person obtaining a copy
* of this software and associated documentation files (the "Software"), to deal
* in the Software without restriction, including without limitation the rights
* to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
* copies of the Software, and to permit persons to whom the Software is
* furnished to do so, subject to the following conditions:
*
* The above copyright notice and this permission notice shall be included in
* all copies or substantial portions of the Software.
*
*******************************************************************************/

#include <stdio.h>
#include <complex.h>
#include <stdlib.h>
#include "platform.h"
#include "xil_printf.h"
#include <xtime_l.h>
#include "xparameters.h"
#include "xaxidma.h"
#include "dma_init.h"

#define N 32 // Size of FFT

// Lookup tables
const int rev32[N] = {
    0, 16, 8, 24, 4, 20, 12, 28, 2, 18, 10, 26, 6, 22, 14, 30,
    1, 17, 9, 25, 5, 21, 13, 29, 3, 19, 11, 27, 7, 23, 15, 31
};
const float complex W[N / 2] = {
    1-0*I,  0.9807852804032304-0.19509032201612825*I, 0.9238795325112867-0.3826834323650898*I,
    0.8314696123025452-0.5555702330196022*I,  0.7071067811865476-0.7071067811865475*I,
    0.5555702330196023-0.8314696123025452*I,  0.38268343236508984-0.9238795325112867*I,
    0.19509032201612833-0.9807852804032304*I, 0.0-1*I, -0.1950903220161282-0.9807852804032304*I,
    -0.3826834323650897-0.9238795325112867*I, -0.555570233019602-0.8314696123025455*I,
    -0.7071067811865475-0.7071067811865476*I, -0.8314696123025453-0.5555702330196022*I,
    -0.9238795325112867-0.3826834323650899*I, -0.9807852804032304-0.1950903220161286*I
};

// Bit reversal function
void bitreverse(float complex dataIn[N], float complex dataOut[N]) {
    for (int i = 0; i < N; i++) {
        dataOut[i] = dataIn[rev32[i]];
    }
}

// FFT computation stages
void FFT_stages(float complex FFT_input[N], float complex FFT_output[N]) {
    float complex temp1[N], temp2[N];

    // Stage 1
    for (int i = 0; i < N; i += 2) {
        temp1[i] = FFT_input[i] + FFT_input[i + 1];
        temp1[i + 1] = FFT_input[i] - FFT_input[i + 1];
    }

    // Stage 2
    for (int i = 0; i < N; i += 4) {
        for (int j = 0; j < 2; ++j) {
            temp2[i + j] = temp1[i + j] + W[2 * j] * temp1[i + j + 2];
            temp2[i + 2 + j] = temp1[i + j] - W[2 * j] * temp1[i + j + 2];
        }
    }

    // Stage 3
    for (int i = 0; i < N; i += 8) {
        for (int j = 0; j < 4; ++j) {
            temp1[i + j] = temp2[i + j] + W[j] * temp2[i + j + 4];
            temp1[i + 4 + j] = temp2[i + j] - W[j] * temp2[i + j + 4];
        }
    }

    // Stage 4
    for (int i = 0; i < N; i += 16) {
        for (int j = 0; j < 8; ++j) {
            temp2[i + j] = temp1[i + j] + W[j] * temp1[i + j + 8];
            temp2[i + 8 + j] = temp1[i + j] - W[j] * temp1[i + j + 8];
        }
    }

    // Stage 5
    for (int i = 0; i < N / 2; i++) {
        FFT_output[i] = temp2[i] + W[i] * temp2[i + 16];
        FFT_output[i + 16] = temp2[i] - W[i] * temp2[i + 16];
    }
}

// Main function
int main() {
    init_platform();

    // Initialize Timer instances
    XTime PL_start_time, PL_end_time;
    XTime PS_start_time, PS_end_time;

    // Initialize FFT input and output buffers
    const float complex FFT_input[N] = {
        11+23*I, 32+10*I, 91+94*I, 15+69*I, 47+96*I, 44+12*I, 96+17*I, 49+58*I,
        11+23*I, 32+10*I, 91+94*I, 15+69*I, 47+96*I, 44+12*I, 96+17*I, 49+58*I,
        11+23*I, 32+10*I, 91+94*I, 15+69*I, 47+96*I, 44+12*I, 96+17*I, 49+58*I,
        11+23*I, 32+10*I, 91+94*I, 15+69*I, 47+96*I, 44+12*I, 96+17*I, 49+58*I
    };
    float complex FFT_output_sw[N], FFT_output_hw[N];
    float complex FFT_rev_sw[N];

    // ----------- Software FFT Execution -----------
    XTime_SetTime(0);
    XTime_GetTime(&PS_start_time); // Start time
    bitreverse(FFT_input, FFT_rev_sw);
    FFT_stages(FFT_rev_sw, FFT_output_sw);
    XTime_GetTime(&PS_end_time); // End time

    // ----------- Hardware FFT Execution -----------
    int status;
    XAxiDma AxiDMA;
    status = DMA_Init(&AxiDMA, XPAR_AXI_DMA_0_DEVICE_ID);
    if (status != XST_SUCCESS) {
        xil_printf("DMA Initialization failed!\n\r");
        return XST_FAILURE;
    }

    XTime_GetTime(&PL_start_time); // Start time
    // Start DMA Transfer: From PS to PL (Input)
    status = XAxiDma_SimpleTransfer(&AxiDMA, (UINTPTR)FFT_input, sizeof(float complex) * N, XAXIDMA_DMA_TO_DEVICE);
    if (status != XST_SUCCESS) {
        xil_printf("DMA Transfer to FFT failed!\n\r");
        return XST_FAILURE;
    }

    // Start DMA Transfer: From PL to PS (Output)
    status = XAxiDma_SimpleTransfer(&AxiDMA, (UINTPTR)FFT_output_hw, sizeof(float complex) * N, XAXIDMA_DEVICE_TO_DMA);
    if (status != XST_SUCCESS) {
        xil_printf("DMA Transfer from FFT failed!\n\r");
        return XST_FAILURE;
    }

    // Wait for the transfers to complete
    while (XAxiDma_Busy(&AxiDMA, XAXIDMA_DMA_TO_DEVICE));
    while (XAxiDma_Busy(&AxiDMA, XAXIDMA_DEVICE_TO_DMA));

    XTime_GetTime(&PL_end_time); // End time

    // ----------- Verifying Results -----------
    for (int i = 0; i < N; i++) {
        printf("\n\rPS Output - %f+%fI, PL Output - %f+%fI", crealf(FFT_output_sw[i]), cimagf(FFT_output_sw[i]),
               crealf(FFT_output_hw[i]), cimagf(FFT_output_hw[i]));

        float diff_real = fabs(crealf(FFT_output_sw[i]) - crealf(FFT_output_hw[i]));
        float diff_imag = fabs(cimagf(FFT_output_sw[i]) - cimagf(FFT_output_hw[i]));

        if (diff_real >= 0.0001 || diff_imag >= 0.0001) {
            printf("\n\rData Mismatch found at index %d!", i);
        } else {
            printf("\n\rIndex %d: DMA Transfer Successful!", i);
        }
    }

    // ----------- Execution Time Comparison -----------
    printf("\n\r------- Execution Time Comparison --------");
    float time_ps = (float)(PS_end_time - PS_start_time) / (COUNTS_PER_SECOND / 1000000);
    printf("\n\rExecution time for PS in Microseconds: %f", time_ps);

    float time_pl = (float)(PL_end_time - PL_start_time) / (COUNTS_PER_SECOND / 1000000);
    printf("\n\rExecution time for PL in Microseconds: %f", time_pl);

    cleanup_platform();
    return 0;
}
