/* ----------------------------------------------------------------------
 * Project:      CMSIS DSP Library
 * Title:        arm_rfft_fast_f64.c
 * Description:  RFFT & RIFFT Double precision Floating point process function
 *
 * $Date:        23 April 2021
 * $Revision:    V1.9.0
 *
 * Target Processor: Cortex-M and Cortex-A cores
 * -------------------------------------------------------------------- */

/*
 * Copyright (C) 2010-2021 ARM Limited or its affiliates. All rights reserved.
 *
 * SPDX-License-Identifier: Apache-2.0
 *
 * Licensed under the Apache License, Version 2.0 (the License); you may
 * not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an AS IS BASIS, WITHOUT
 * WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#include "arm_compiler_specific.h"


#include "dsp/transform_functions.h"

static void stage_rfft_f64(
  const arm_rfft_fast_instance_f64 * S,
  const float64_t * p,
        float64_t * pOut)
{
        uint32_t  k;                                /* Loop Counter */
        uint32_t  half;                             /* Symmetric pair counter */
        float64_t twR, twI;                         /* RFFT Twiddle coefficients */
  const float64_t * pCoeff = S->pTwiddleRFFT;       /* Points to RFFT Twiddle factors */
  const float64_t * pA = p;                         /* increasing pointer */
  const float64_t * pB;                             /* decreasing pointer */
        float64_t * pOutLo = pOut;                  /* increasing output pointer */
        float64_t * pOutHi;                         /* decreasing output pointer */
        float64_t xAR, xAI, xBR, xBI;               /* temporary variables */
        float64_t sumR, t1a, t1b;                   /* temporary variables */
        float64_t p0, p1, p2, p3;                   /* temporary variables */

   k = (S->Sint).fftLen - 1U;

   /* Pack first and last sample of the frequency domain together */
   xAR = pA[0];
   xAI = pA[1];

   // U1 = XA(1) + XB(1); % It is real
   t1a = xAR + xAR;

   // U2 = XB(1) - XA(1); % It is imaginary
   t1b = xAI + xAI;

   pOutLo[0] = 0.5 * (t1a + t1b);
   pOutLo[1] = 0.5 * (t1a - t1b);

   pCoeff += 2U;
   pA += 2U;
   pB = p + 2U * k;
   pOutLo += 2U;
   pOutHi = pOut + 2U * k;

   /* Fold symmetric bin pairs (m, M - m) using tw[M - m] = (twR, -twI) across twiddleCoefF64_rfft_* */
   half = ((S->Sint).fftLen >> 1U) - 1U;
   while (half > 0U)
   {
      xAR = pA[0];
      xAI = pA[1];
      xBR = pB[0];
      xBI = pB[1];

      twR = pCoeff[0];
      twI = pCoeff[1];

      sumR = xAR + xBR;
      t1a = xBR - xAR;
      t1b = xBI + xAI;

      // real(tw * (xB - xA)) = twR * (xBR - xAR) - twI * (xBI - xAI);
      // imag(tw * (xB - xA)) = twI * (xBR - xAR) + twR * (xBI - xAI);
      p0 = twR * t1a;
      p1 = twI * t1a;
      p2 = twR * t1b;
      p3 = twI * t1b;

      pOutLo[0] = 0.5 * ((sumR + p0) + p3);
      pOutLo[1] = 0.5 * (((xAI - xBI) + p1) - p2);

      pOutHi[0] = 0.5 * ((sumR - p0) - p3);
      pOutHi[1] = 0.5 * (((xBI - xAI) + p1) - p2);

      pA += 2U;
      pB -= 2U;
      pCoeff += 2U;
      pOutLo += 2U;
      pOutHi -= 2U;
      half--;
   }

   /* Midpoint bin m = M / 2 where pA == pB and tw = (1.0, 0.0) */
   pOutLo[0] = pA[0];
   pOutLo[1] = 0.0 - pA[1];
}

/* Prepares data for inverse cfft */
static void merge_rfft_f64(
  const arm_rfft_fast_instance_f64 * S,
  const float64_t * p,
        float64_t * pOut)
{
        uint32_t  k;                                /* Loop Counter */
        uint32_t  half;                             /* Symmetric pair counter */
        float64_t twR, twI;                         /* RFFT Twiddle coefficients */
  const float64_t * pCoeff = S->pTwiddleRFFT;       /* Points to RFFT Twiddle factors */
  const float64_t * pA = p;                         /* increasing pointer */
  const float64_t * pB;                             /* decreasing pointer */
        float64_t * pOutLo = pOut;                  /* increasing output pointer */
        float64_t * pOutHi;                         /* decreasing output pointer */
        float64_t xAR, xAI, xBR, xBI;               /* temporary variables */
        float64_t sumR, t1a, t1b, r, s, t, u;       /* temporary variables */

   k = (S->Sint).fftLen - 1U;

   xAR = pA[0];
   xAI = pA[1];

   pOutLo[0] = 0.5 * (xAR + xAI);
   pOutLo[1] = 0.5 * (xAR - xAI);

   pCoeff += 2U;
   pA += 2U;
   pB = p + 2U * k;
   pOutLo += 2U;
   pOutHi = pOut + 2U * k;

   /* Fold symmetric bin pairs (m, M - m) using tw[M - m] = (twR, -twI) across twiddleCoefF64_rfft_* */
   half = ((S->Sint).fftLen >> 1U) - 1U;
   while (half > 0U)
   {
      xAR = pA[0];
      xAI = pA[1];
      xBR = pB[0];
      xBI = pB[1];

      twR = pCoeff[0];
      twI = pCoeff[1];

      sumR = xAR + xBR;
      t1a = xAR - xBR;
      t1b = xAI + xBI;

      r = twR * t1a;
      s = twI * t1b;
      t = twI * t1a;
      u = twR * t1b;

      // real(tw * (xA - xB)) = twR * (xAR - xBR) - twI * (xAI - xBI);
      // imag(tw * (xA - xB)) = twI * (xAR - xBR) + twR * (xAI - xBI);
      pOutLo[0] = 0.5 * ((sumR - r) - s);
      pOutLo[1] = 0.5 * (((xAI - xBI) + t) - u);

      pOutHi[0] = 0.5 * ((sumR + r) + s);
      pOutHi[1] = 0.5 * (((xBI - xAI) + t) - u);

      pA += 2U;
      pB -= 2U;
      pCoeff += 2U;
      pOutLo += 2U;
      pOutHi -= 2U;
      half--;
   }

   /* Midpoint bin m = M / 2 where pA == pB and tw = (1.0, 0.0) */
   pOutLo[0] = pA[0];
   pOutLo[1] = 0.0 - pA[1];
}

/**
  @ingroup RealFFT
*/

/**
  @defgroup RealFFTF64 Real FFT F64 Functions
*/

/**
  @addtogroup RealFFTF64
  @{
*/

/**
  @brief         Processing function for the Double Precision floating-point real FFT.
  @param[in]     S         points to an arm_rfft_fast_instance_f64 structure
  @param[in]     p         points to input buffer (Source buffer is modified by this function.)
  @param[in]     pOut      points to output buffer
  @param[in]     ifftFlag
                   - value = 0: RFFT
                   - value = 1: RIFFT

  @par Size of buffers according to the target architecture and datatype:
       They are described on the page \ref transformbuffers "transform buffers".
*/

ARM_DSP_ATTRIBUTE void arm_rfft_fast_f64(
  arm_rfft_fast_instance_f64 * S,
  float64_t * p,
  float64_t * pOut,
  uint8_t ifftFlag)
{
   arm_cfft_instance_f64 * Sint = &(S->Sint);
   Sint->fftLen = S->fftLenRFFT / 2;

   /* Calculation of Real FFT */
   if (ifftFlag)
   {
      /*  Real FFT compression */
      merge_rfft_f64(S, p, pOut);

      /* Complex radix-4 IFFT process */
      arm_cfft_f64( Sint, pOut, ifftFlag, 1);
   }
   else
   {
      /* Calculation of RFFT of input */
      arm_cfft_f64( Sint, p, ifftFlag, 1);

      /*  Real FFT extraction */
      stage_rfft_f64(S, p, pOut);
   }
}

/**
* @} end of RealFFTF64 group
*/
