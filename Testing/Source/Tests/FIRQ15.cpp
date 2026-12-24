#include "FIRQ15.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 59

#define ABS_ERROR_Q15 ((q15_t)2)

/* Normalized LMS configuration */
#define NLMS_TAPS 8
#define NLMS_BLOCKSIZE 32
#define NLMS_BLOCKS 64
#define ABS_ERROR_NLMS_Q15 ((q15_t)64)

#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
static __ALIGNED(8) q15_t coeffArray[32];
#endif 

static void checkInnerTail(q15_t *b)
{
    ASSERT_TRUE(b[0] == 0);
    ASSERT_TRUE(b[1] == 0);
    ASSERT_TRUE(b[2] == 0);
    ASSERT_TRUE(b[3] == 0);
}

// Coef must be padded to a multiple of 8
#define FIRCOEFPADDING 3

    void FIRQ15::test_fir_q15()
    {
        

        const int16_t *configp = configs.ptr();
        q15_t *statep = state.ptr();
        const q15_t *orgcoefsp = coefs.ptr();

        const q15_t *coefsp;
        const q15_t *inputp = inputs.ptr();
        q15_t *outp = output.ptr();

        unsigned long i;
#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
        int j;
        int round;
#endif
        int blockSize;
        int numTaps;

        /*

        Python script is generating different tests with
        different blockSize and numTaps.

        We loop on those configs.

        */
        for(i=0; i < configs.nbSamples(); i += 2)
        {
           blockSize = configp[0];
           numTaps = configp[1];

#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
            /* Copy coefficients and pad to zero 
           */
           memset(coeffArray,127,32*sizeof(q15_t));
           round = numTaps >> FIRCOEFPADDING;
           if ((round << FIRCOEFPADDING) < numTaps)
           {
             round ++;
           }
           round = round<<FIRCOEFPADDING;
           memset(coeffArray,0,round*sizeof(q15_t));

           //printf("blockSize=%d, numTaps=%d, round=%d (%d)\n",blockSize,numTaps,round,round - numTaps);

           for(j=0;j < numTaps; j++)
           {
              coeffArray[j] = orgcoefsp[j];
           }
   
           coefsp = coeffArray;
#else
           coefsp = orgcoefsp;
#endif


           /*

           The filter is initialized with the coefs, blockSize and numTaps.

           */
           arm_fir_init_q15(&this->S,numTaps,coefsp,statep,blockSize);

           /*

           Input pointer is reset since the same input pattern is used

           */
           inputp = inputs.ptr();

       
           /*
           
           Python script is filtering a 2*blockSize number of samples.
           We do the same filtering in two pass to check (indirectly that
           the state management of the fir is working.)

           */
           arm_fir_q15(&this->S,inputp,outp,blockSize);
           outp += blockSize;
           checkInnerTail(outp);

           inputp += blockSize;
           arm_fir_q15(&this->S,inputp,outp,blockSize);
           outp += blockSize;
           checkInnerTail(outp);

           configp += 2;
           orgcoefsp += numTaps;


        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,ref,(q15_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,ref,ABS_ERROR_Q15);

    } 

 
    /*

    Identify a known filter with the normalized LMS.
    With the input used by this test, the energy in the filter is greater than 1
    and the filter must still converge.

    */
    void FIRQ15::test_lms_norm_q15()
    {
        /* The filter to identify. The sum of the absolute values is lower than 1 */
        const q15_t h[NLMS_TAPS] = {0x1000, -0x0800, 0x0C00, 0x0400, -0x1400, 0x0800, 0x0200, -0x0600};
        q15_t nlmsCoefs[NLMS_TAPS];
        q15_t in[NLMS_BLOCKSIZE];
        q15_t desired[NLMS_BLOCKSIZE];
        q15_t err[NLMS_BLOCKSIZE];
        q15_t history[NLMS_TAPS];
        q15_t *outp = output.ptr();
        arm_lms_norm_instance_q15 nlms;
        uint32_t seed = 1;

        memset(nlmsCoefs,0,sizeof(nlmsCoefs));
        memset(history,0,sizeof(history));

        arm_lms_norm_init_q15(&nlms,NLMS_TAPS,nlmsCoefs,state.ptr(),0x4000,NLMS_BLOCKSIZE,0);

        for(int block=0; block < NLMS_BLOCKS; block++)
        {
            for(int i=0; i < NLMS_BLOCKSIZE; i++)
            {
                q63_t acc = 0;

                /* White noise with an amplitude of 0.75 */
                seed = seed * 1664525U + 1013904223U;
                in[i] = (q15_t)(((q31_t)(q15_t)(seed >> 16) * 0x6000) >> 15);

                memmove(history + 1,history,sizeof(history) - sizeof(q15_t));
                history[0] = in[i];
                for(int k=0; k < NLMS_TAPS; k++)
                {
                    acc += (q31_t)h[k] * history[k];
                }
                desired[i] = (q15_t)(acc >> 15);
            }

            arm_lms_norm_q15(&nlms,in,desired,outp,err,NLMS_BLOCKSIZE);
            checkInnerTail(outp + NLMS_BLOCKSIZE);
        }

        /* The coefficients are stored in time reversed order */
        for(int k=0; k < NLMS_TAPS; k++)
        {
            ASSERT_NEAR_EQ(nlmsCoefs[NLMS_TAPS - 1 - k],h[k],ABS_ERROR_NLMS_Q15);
        }
    }

    void FIRQ15::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;
       switch(id)
       {
        case FIRQ15::TEST_FIR_Q15_1:
          
        break;

        case FIRQ15::TEST_LMS_NORM_Q15_2:
          output.create(NLMS_BLOCKSIZE,FIRQ15::OUT_Q15_ID,mgr);
          state.create(NLMS_TAPS + NLMS_BLOCKSIZE - 1,FIRQ15::OUT_Q15_ID,mgr);
        return;

       }
      

       inputs.reload(FIRQ15::FIRINPUTS_Q15_ID,mgr);
       coefs.reload(FIRQ15::FIRCOEFS_Q15_ID,mgr);
       configs.reload(FIRQ15::FIRCONFIGS_S16_ID,mgr);
       ref.reload(FIRQ15::FIRREFS_Q15_ID,mgr);

       output.create(ref.nbSamples(),FIRQ15::OUT_Q15_ID,mgr);
       /* > Max blockSize + numTaps as generated by Python script 
          numTaps may be increased by 1 by Python script to force it to even values
          */
       state.create(3 * 41,FIRQ15::OUT_Q15_ID,mgr);
    }

    void FIRQ15::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        output.dump(mgr);
    }
