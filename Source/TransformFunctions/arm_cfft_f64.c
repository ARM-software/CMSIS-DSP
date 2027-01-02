/* ----------------------------------------------------------------------
 * Project:      CMSIS DSP Library
 * Title:        arm_cfft_f64.c
 * Description:  Combined Radix Decimation in Frequency CFFT Double Precision Floating point processing function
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
#include "arm_common_tables.h"


extern void arm_radix4_butterfly_f64(
        float64_t * pSrc,
        uint16_t fftLen,
  const float64_t * pCoef,
        uint16_t twidCoefModifier);

extern void arm_bitreversal_64(
        uint64_t * pSrc,
  const uint16_t   bitRevLen,
  const uint16_t * pBitRevTable);

/* ----------------------------------------------------------------------
 * Internal helper function used by the FFTs
 * ---------------------------------------------------------------------- */

/*
* @brief  Core function for the Double Precision floating-point CFFT butterfly process.
* @param[in, out] *pSrc            points to the in-place buffer of F64 data type.
* @param[in]      fftLen           length of the FFT.
* @param[in]      *pCoef           points to the twiddle coefficient buffer.
* @param[in]      twidCoefModifier twiddle coefficient modifier that supports different size FFTs with the same twiddle factor table.
*/

#if defined(__STDC_VERSION__) && (__STDC_VERSION__ >= 199901L)
#define CMSIS_FFT_RESTRICT restrict
#else
#define CMSIS_FFT_RESTRICT
#endif

static void arm_radix4_bf4_f64(float64_t * p)
{
   float64_t xa = p[0], ya = p[1];
   float64_t xb = p[2], yb = p[3];
   float64_t xc = p[4], yc = p[5];
   float64_t xd = p[6], yd = p[7];

   float64_t r1 = xa + xc;
   float64_t r2 = xa - xc;
   float64_t s1 = ya + yc;
   float64_t s2 = ya - yc;
   float64_t t1 = xb + xd;
   float64_t t2 = yb + yd;

   p[0] = r1 + t1;
   p[1] = s1 + t2;
   p[2] = r1 - t1;
   p[3] = s1 - t2;

   t1 = yb - yd;
   t2 = xb - xd;
   p[4] = r2 + t1;
   p[5] = s2 - t2;
   p[6] = r2 - t1;
   p[7] = s2 + t2;
}

static void arm_radix4_stage_block_f64(
        float64_t * CMSIS_FFT_RESTRICT p0,
        float64_t * CMSIS_FFT_RESTRICT p1,
        float64_t * CMSIS_FFT_RESTRICT p2,
        float64_t * CMSIS_FFT_RESTRICT p3,
        uint32_t n2,
  const float64_t * CMSIS_FFT_RESTRICT pCoef,
        uint32_t twidCoefModifier)
{
   uint32_t j, ia1, ia2, ia3;

   /* j == 0: twiddle factors are (1.0, 0.0) */
   {
      float64_t xa = p0[0], ya = p0[1];
      float64_t xb = p1[0], yb = p1[1];
      float64_t xc = p2[0], yc = p2[1];
      float64_t xd = p3[0], yd = p3[1];

      float64_t r1 = xa + xc;
      float64_t r2 = xa - xc;
      float64_t s1 = ya + yc;
      float64_t s2 = ya - yc;
      float64_t t1 = xb + xd;
      float64_t t2 = yb + yd;

      p0[0] = r1 + t1;
      p0[1] = s1 + t2;
      p1[0] = r1 - t1;
      p1[1] = s1 - t2;

      t1 = yb - yd;
      t2 = xb - xd;
      p2[0] = r2 + t1;
      p2[1] = s2 - t2;
      p3[0] = r2 - t1;
      p3[1] = s2 + t2;
   }

   ia1 = twidCoefModifier;
   for (j = 1U; j < n2; j++)
   {
      float64_t xa = p0[2U * j], ya = p0[2U * j + 1U];
      float64_t xb = p1[2U * j], yb = p1[2U * j + 1U];
      float64_t xc = p2[2U * j], yc = p2[2U * j + 1U];
      float64_t xd = p3[2U * j], yd = p3[2U * j + 1U];

      float64_t r1 = xa + xc;
      float64_t r2 = xa - xc;
      float64_t s1 = ya + yc;
      float64_t s2 = ya - yc;
      float64_t t1 = xb + xd;
      float64_t t2 = yb + yd;

      float64_t co1 = pCoef[2U * ia1];
      float64_t si1 = pCoef[2U * ia1 + 1U];
      ia2 = ia1 + ia1;
      float64_t co2 = pCoef[2U * ia2];
      float64_t si2 = pCoef[2U * ia2 + 1U];
      ia3 = ia2 + ia1;
      float64_t co3 = pCoef[2U * ia3];
      float64_t si3 = pCoef[2U * ia3 + 1U];
      ia1 += twidCoefModifier;

      p0[2U * j]      = r1 + t1;
      p0[2U * j + 1U] = s1 + t2;

      r1 = r1 - t1;
      s1 = s1 - t2;
      p1[2U * j]      = (r1 * co2) + (s1 * si2);
      p1[2U * j + 1U] = (s1 * co2) - (r1 * si2);

      t1 = yb - yd;
      t2 = xb - xd;
      r1 = r2 + t1;
      r2 = r2 - t1;
      s1 = s2 - t2;
      s2 = s2 + t2;

      p2[2U * j]      = (r1 * co1) + (s1 * si1);
      p2[2U * j + 1U] = (s1 * co1) - (r1 * si1);
      p3[2U * j]      = (r2 * co3) + (s2 * si3);
      p3[2U * j + 1U] = (s2 * co3) - (r2 * si3);
   }
}

static void arm_radix4_butterfly_core_f64(
        float64_t * pSrc,
        uint32_t len,
  const float64_t * pCoef,
        uint32_t mod)
{
   uint32_t n1, n2, g;

   n2 = len;

#if defined (ARM_MATH_LOOPUNROLL)
   /* Stages with n2 >= 16: group-outer, contiguous j-inner */
   while (n2 > 16U)
   {
      n1 = n2;
      n2 >>= 2U;
      for (g = 0U; g < len; g += n1)
      {
         float64_t *p0 = pSrc + 2U * g;
         arm_radix4_stage_block_f64(p0, p0 + 2U * n2, p0 + 4U * n2, p0 + 6U * n2,
                                    n2, pCoef, mod);
      }
      mod <<= 2U;
   }

   /* Fused final two stages (n1 = 16 followed by twiddle-free n1 = 4) per 16-complex block */
   if (n2 == 16U)
   {
      uint32_t ia1_1 = mod,      ia2_1 = 2U * mod, ia3_1 = 3U * mod;
      uint32_t ia1_2 = 2U * mod, ia2_2 = 4U * mod, ia3_2 = 6U * mod;
      uint32_t ia1_3 = 3U * mod, ia2_3 = 6U * mod, ia3_3 = 9U * mod;

      float64_t c1_1 = pCoef[2U * ia1_1], s1_1 = pCoef[2U * ia1_1 + 1U];
      float64_t c2_1 = pCoef[2U * ia2_1], s2_1 = pCoef[2U * ia2_1 + 1U];
      float64_t c3_1 = pCoef[2U * ia3_1], s3_1 = pCoef[2U * ia3_1 + 1U];

      float64_t c1_2 = pCoef[2U * ia1_2], s1_2 = pCoef[2U * ia1_2 + 1U];
      float64_t c2_2 = pCoef[2U * ia2_2], s2_2 = pCoef[2U * ia2_2 + 1U];
      float64_t c3_2 = pCoef[2U * ia3_2], s3_2 = pCoef[2U * ia3_2 + 1U];

      float64_t c1_3 = pCoef[2U * ia1_3], s1_3 = pCoef[2U * ia1_3 + 1U];
      float64_t c2_3 = pCoef[2U * ia2_3], s2_3 = pCoef[2U * ia2_3 + 1U];
      float64_t c3_3 = pCoef[2U * ia3_3], s3_3 = pCoef[2U * ia3_3 + 1U];

      for (g = 0U; g < len; g += 16U)
      {
         float64_t *p = pSrc + 2U * g;
         float64_t xa, ya, xb, yb, xc, yc, xd, yd, r1, r2, s1, s2, t1, t2;

         /* j = 0: twiddle factors are (1.0, 0.0) */
         xa = p[0];  ya = p[1];  xb = p[8];  yb = p[9];
         xc = p[16]; yc = p[17]; xd = p[24]; yd = p[25];
         r1 = xa + xc; r2 = xa - xc; s1 = ya + yc; s2 = ya - yc;
         t1 = xb + xd; t2 = yb + yd;
         p[0]  = r1 + t1; p[1]  = s1 + t2;
         p[8]  = r1 - t1; p[9]  = s1 - t2;
         t1 = yb - yd; t2 = xb - xd;
         p[16] = r2 + t1; p[17] = s2 - t2;
         p[24] = r2 - t1; p[25] = s2 + t2;

         /* j = 1 */
         xa = p[2];  ya = p[3];  xb = p[10]; yb = p[11];
         xc = p[18]; yc = p[19]; xd = p[26]; yd = p[27];
         r1 = xa + xc; r2 = xa - xc; s1 = ya + yc; s2 = ya - yc;
         t1 = xb + xd; t2 = yb + yd;
         p[2]  = r1 + t1; p[3]  = s1 + t2;
         r1 -= t1; s1 -= t2;
         p[10] = (r1 * c2_1) + (s1 * s2_1); p[11] = (s1 * c2_1) - (r1 * s2_1);
         t1 = yb - yd; t2 = xb - xd;
         r1 = r2 + t1; r2 = r2 - t1; s1 = s2 - t2; s2 = s2 + t2;
         p[18] = (r1 * c1_1) + (s1 * s1_1); p[19] = (s1 * c1_1) - (r1 * s1_1);
         p[26] = (r2 * c3_1) + (s2 * s3_1); p[27] = (s2 * c3_1) - (r2 * s3_1);

         /* j = 2 */
         xa = p[4];  ya = p[5];  xb = p[12]; yb = p[13];
         xc = p[20]; yc = p[21]; xd = p[28]; yd = p[29];
         r1 = xa + xc; r2 = xa - xc; s1 = ya + yc; s2 = ya - yc;
         t1 = xb + xd; t2 = yb + yd;
         p[4]  = r1 + t1; p[5]  = s1 + t2;
         r1 -= t1; s1 -= t2;
         p[12] = (r1 * c2_2) + (s1 * s2_2); p[13] = (s1 * c2_2) - (r1 * s2_2);
         t1 = yb - yd; t2 = xb - xd;
         r1 = r2 + t1; r2 = r2 - t1; s1 = s2 - t2; s2 = s2 + t2;
         p[20] = (r1 * c1_2) + (s1 * s1_2); p[21] = (s1 * c1_2) - (r1 * s1_2);
         p[28] = (r2 * c3_2) + (s2 * s3_2); p[29] = (s2 * c3_2) - (r2 * s3_2);

         /* j = 3 */
         xa = p[6];  ya = p[7];  xb = p[14]; yb = p[15];
         xc = p[22]; yc = p[23]; xd = p[30]; yd = p[31];
         r1 = xa + xc; r2 = xa - xc; s1 = ya + yc; s2 = ya - yc;
         t1 = xb + xd; t2 = yb + yd;
         p[6]  = r1 + t1; p[7]  = s1 + t2;
         r1 -= t1; s1 -= t2;
         p[14] = (r1 * c2_3) + (s1 * s2_3); p[15] = (s1 * c2_3) - (r1 * s2_3);
         t1 = yb - yd; t2 = xb - xd;
         r1 = r2 + t1; r2 = r2 - t1; s1 = s2 - t2; s2 = s2 + t2;
         p[22] = (r1 * c1_3) + (s1 * s1_3); p[23] = (s1 * c1_3) - (r1 * s1_3);
         p[30] = (r2 * c3_3) + (s2 * s3_3); p[31] = (s2 * c3_3) - (r2 * s3_3);

         /* Last stage (n1 = 4, n2 = 1): four twiddle-free radix-4 butterflies */
         arm_radix4_bf4_f64(p);
         arm_radix4_bf4_f64(p + 8U);
         arm_radix4_bf4_f64(p + 16U);
         arm_radix4_bf4_f64(p + 24U);
      }
      return;
   }

   /* Last stage only when len == 4 */
   if (n2 == 4U)
   {
      arm_radix4_bf4_f64(pSrc);
   }
#else
   while (n2 > 4U)
   {
      n1 = n2;
      n2 >>= 2U;
      for (g = 0U; g < len; g += n1)
      {
         float64_t *p0 = pSrc + 2U * g;
         arm_radix4_stage_block_f64(p0, p0 + 2U * n2, p0 + 4U * n2, p0 + 6U * n2,
                                    n2, pCoef, mod);
      }
      mod <<= 2U;
   }

   /* Last stage (n1 = 4, n2 = 1): twiddle-free radix-4 butterflies */
   if (n2 == 4U)
   {
      float64_t *p = pSrc;
      float64_t *pEnd = pSrc + 2U * len;
      while (p < pEnd)
      {
         arm_radix4_bf4_f64(p);
         p += 8U;
      }
   }
#endif /* #if defined (ARM_MATH_LOOPUNROLL) */
}

ARM_DSP_ATTRIBUTE void arm_radix4_butterfly_f64(
        float64_t * pSrc,
        uint16_t fftLen,
  const float64_t * pCoef,
        uint16_t twidCoefModifier)
{
   uint32_t len = (uint32_t)fftLen;
   uint32_t mod = (uint32_t)twidCoefModifier;

   /* Keep sub-transforms inside L1D for large lengths (e.g. 4096 -> 4 x 1024 = 16 KB each) */
   if (len >= 2048U)
   {
      uint32_t q = len >> 2U;
      uint32_t nextMod = mod << 2U;
      uint32_t qIdx;
      arm_radix4_stage_block_f64(pSrc, pSrc + 2U * q, pSrc + 4U * q, pSrc + 6U * q,
                                 q, pCoef, mod);
      for (qIdx = 0U; qIdx < 4U; qIdx++)
      {
         arm_radix4_butterfly_core_f64(pSrc + qIdx * (2U * q), q, pCoef, nextMod);
      }
      return;
   }

   arm_radix4_butterfly_core_f64(pSrc, len, pCoef, mod);
}

/*
* @brief  Core function for the Double Precision floating-point CFFT butterfly process.
* @param[in, out] *pSrc            points to the in-place buffer of F64 data type.
* @param[in]      fftLen           length of the FFT.
* @param[in]      *pCoef           points to the twiddle coefficient buffer.
* @param[in]      twidCoefModifier twiddle coefficient modifier that supports different size FFTs with the same twiddle factor table.
*/

static void arm_cfft_radix4by2_f64(
    float64_t * pSrc,
    uint32_t fftLen,
    const float64_t * pCoef)
{
    uint32_t i, l;
    uint32_t n2, ia;
    float64_t xt, yt, cosVal, sinVal;
    float64_t p0, p1,p2,p3,a0,a1;

    n2 = fftLen >> 1;
    ia = 0;
    for (i = 0; i < n2; i++)
    {
        cosVal = pCoef[2*ia];
        sinVal = pCoef[2*ia + 1];
        ia++;

        l = i + n2;

        /*  Butterfly implementation */
        a0 = pSrc[2 * i] + pSrc[2 * l];
        xt = pSrc[2 * i] - pSrc[2 * l];

        yt = pSrc[2 * i + 1] - pSrc[2 * l + 1];
        a1 = pSrc[2 * l + 1] + pSrc[2 * i + 1];

        p0 = xt * cosVal;
        p1 = yt * sinVal;
        p2 = yt * cosVal;
        p3 = xt * sinVal;

        pSrc[2 * i]     = a0;
        pSrc[2 * i + 1] = a1;

        pSrc[2 * l]     = p0 + p1;
        pSrc[2 * l + 1] = p2 - p3;

    }

    // first col
    arm_radix4_butterfly_f64( pSrc, n2, (float64_t*)pCoef, 2U);
    // second col
    arm_radix4_butterfly_f64( pSrc + fftLen, n2, (float64_t*)pCoef, 2U);

}

/**
  @addtogroup ComplexFFTF64
  @{
 */

/**
  @brief         Processing function for the Double Precision floating-point complex FFT.
  @param[in]     S              points to an instance of the Double Precision floating-point CFFT structure
  @param[in,out] p1             points to the complex data buffer. Processing occurs in-place
  @param[in]     ifftFlag       flag that selects transform direction
                   - value = 0: forward transform
                   - value = 1: inverse transform
  @param[in]     bitReverseFlag flag that enables / disables bit reversal of output
                   - value = 0: disables bit reversal of output
                   - value = 1: enables bit reversal of output

  @par Size of buffers according to the target architecture and datatype:
       They are described on the page \ref transformbuffers "transform buffers".
 */

ARM_DSP_ATTRIBUTE void arm_cfft_f64(
  const arm_cfft_instance_f64 * S,
        float64_t * p1,
        uint8_t ifftFlag,
        uint8_t bitReverseFlag)
{
    uint32_t  L = S->fftLen, l;
    float64_t invL, * pSrc;

    if (ifftFlag == 1U)
    {
        /*  Conjugate input data  */
        pSrc = p1 + 1;
        for(l=0; l<L; l++)
        {
            *pSrc = -*pSrc;
            pSrc += 2;
        }
    }

    switch (L)
    {
        case 16:
        case 64:
        case 256:
        case 1024:
        case 4096:
        arm_radix4_butterfly_f64  (p1, L, (float64_t*)S->pTwiddle, 1U);
        break;

        case 32:
        case 128:
        case 512:
        case 2048:
        arm_cfft_radix4by2_f64  ( p1, L, (float64_t*)S->pTwiddle);
        break;

    }

    if ( bitReverseFlag )
        arm_bitreversal_64((uint64_t*)p1, S->bitRevLength,S->pBitRevTable);

    if (ifftFlag == 1U)
    {
        invL = 1.0 / (float64_t)L;
        /*  Conjugate and scale output data */
        pSrc = p1;
        for(l=0; l<L; l++)
        {
            *pSrc++ *=   invL ;
            *pSrc  = -(*pSrc) * invL;
            pSrc++;
        }
    }
}

/**
  @} end of ComplexFFTF64 group
 */
