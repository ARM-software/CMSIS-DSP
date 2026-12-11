/* ----------------------------------------------------------------------
 * Project:      CMSIS DSP Library
 * Title:        arm_bartlett_f32.c
 * Description:  Floating-point (f32) Bartlett window
 *
 * $Date:        14 December 2022
 * $Revision:    v1.15.0
 *
 * Target Processor: Cortex-M and Cortex-A cores
 * -------------------------------------------------------------------- */

/*
 * Copyright (C) 2010-2022 ARM Limited or its affiliates. All rights reserved.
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


#include "dsp/window_functions.h"

/**
  @ingroup groupWindow
 */




/**
  @addtogroup WindowNormal
  @{
 */

/**
  @defgroup WindowBARTLETT Bartlett window function (26.5 dB)

 */

/**
  @ingroup WindowBARTLETT
 */

/**
  @brief         Bartlett window generating function (f32).
  @param[out]    pDst       points to the output generated window
  @param[in]     blockSize  number of samples in the window
 
  @par Parameters of the window
  
  | Parameter                             | Value              |
  | ------------------------------------: | -----------------: |
  | Peak sidelobe level                   |           26.5 dB  |
  | Normalized equivalent noise bandwidth |       1.3333 bins  |
  | 3 dB bandwidth                        |       1.2736 bins  |
  | Flatness                              |        -1.8242 dB  |
  | Recommended overlap                   |            50.0 %  |

 */



ARM_DSP_ATTRIBUTE void arm_bartlett_f32(
        float32_t * pDst,
        uint32_t blockSize)
{
   float32_t k = 2.0f / ((float32_t) blockSize);

#if defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE)
   int32_t   blkCnt;
   f32x4_t   vecIdx = {0.0f, 1.0f, 2.0f, 3.0f};
   f32x4_t   vtwo   = vdupq_n_f32(2.0f);

   blkCnt = (int32_t)blockSize;

   do {
      mve_pred16_t p0 = vctp32q(blkCnt);
      f32x4_t vw = vmulq_n_f32(vecIdx, k);
      mve_pred16_t p1 = vcmpgtq_n_f32(vw, 1.0f);
      vw = vsubq_m_f32(vw, vtwo, vw, p1);
      vstrwq_p_f32(pDst, vw, p0);

      pDst += 4;
      vecIdx = vaddq_n_f32(vecIdx, 4.0f);
      blkCnt -= 4;
   } while (blkCnt > 0);
#else
   float32_t w;

   for(uint32_t i=0;i<blockSize;i++)
   {
     w = i * k ;
     if (i * k > 1.0f)
     {
       w = 2.0f - w;
     }
     pDst[i] = w;
   }
#endif /* defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE) */
}

/**
  @} end of WindowNormal group
 */

