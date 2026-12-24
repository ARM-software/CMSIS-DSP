#include "FIRQ15.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 59

#define ABS_ERROR_Q15 ((q15_t)2)

#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
static __ALIGNED(8) q15_t coeffArray[32];
#endif 

/* The adaptive algorithms update their coefficients in place.
   The coefficient patterns may be read-only, so the algorithms
   are initialized with writable static buffers.
*/
static __ALIGNED(8) q15_t lmsCoefBuf[8];
static __ALIGNED(8) q15_t nlmsCoefBuf[8];
static __ALIGNED(8) q15_t lmsStateBuf[16];
static __ALIGNED(8) q15_t nlmsStateBuf[16];

#define LMS_MU_Q15 (0x0CCD)
#define LMS_POSTSHIFT_Q15 (0)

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


    void FIRQ15::test_lms_q15()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const q15_t *orgcoefsp = lmsCoefs.ptr();
        const q15_t *inputp = lmsInputs.ptr();
        const q15_t *refp = lmsRefs.ptr();

        q15_t *outp = lmsOutput.ptr();
        q15_t *errp = lmsErr.ptr();

        unsigned long i;
        int blockSize;
        int numTaps;

        for(i=0; i < lmsConfigs.nbSamples(); i += 2)
        {
           blockSize = configp[0];
           numTaps = configp[1];

           for(int j=0; j < numTaps; j++)
           {
              lmsCoefBuf[j] = orgcoefsp[j];
           }

           arm_lms_init_q15(&instLms,numTaps,lmsCoefBuf,lmsStateBuf,LMS_MU_Q15,blockSize,LMS_POSTSHIFT_Q15);

           arm_lms_q15(&instLms,inputp,(q15_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_q15(&instLms,inputp + blockSize,(q15_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        ASSERT_SNR(lmsOutput,refLmsOut,(q15_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsOutput,refLmsOut,ABS_ERROR_Q15);

        ASSERT_SNR(lmsErr,refLmsErr,(q15_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsErr,refLmsErr,ABS_ERROR_Q15);
    } 


    void FIRQ15::test_lms_norm_q15()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const q15_t *orgcoefsp = lmsCoefs.ptr();
        const q15_t *inputp = lmsInputs.ptr();
        const q15_t *refp = lmsRefs.ptr();

        q15_t *outp = lmsOutput.ptr();
        q15_t *errp = lmsErr.ptr();

        unsigned long i;
        int blockSize;
        int numTaps;

        for(i=0; i < lmsConfigs.nbSamples(); i += 2)
        {
           blockSize = configp[0];
           numTaps = configp[1];

           for(int j=0; j < numTaps; j++)
           {
              nlmsCoefBuf[j] = orgcoefsp[j];
           }

           arm_lms_norm_init_q15(&instLmsNorm,numTaps,nlmsCoefBuf,nlmsStateBuf,LMS_MU_Q15,blockSize,LMS_POSTSHIFT_Q15);

           arm_lms_norm_q15(&instLmsNorm,inputp,(q15_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_norm_q15(&instLmsNorm,inputp + blockSize,(q15_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        ASSERT_SNR(lmsOutput,refNlmsOut,(q15_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsOutput,refNlmsOut,ABS_ERROR_Q15);

        ASSERT_SNR(lmsErr,refNlmsErr,(q15_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsErr,refNlmsErr,ABS_ERROR_Q15);
    } 

 
    void FIRQ15::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;
       switch(id)
       {
        case FIRQ15::TEST_FIR_Q15_1:
          
        break;

        case FIRQ15::TEST_LMS_Q15_2:
        case FIRQ15::TEST_LMS_NORM_Q15_3:
           lmsInputs.reload(FIRQ15::LMSINPUTS_Q15_ID,mgr);
           lmsRefs.reload(FIRQ15::LMSREFS_Q15_ID,mgr);
           lmsCoefs.reload(FIRQ15::LMSCOEFS_Q15_ID,mgr);
           lmsConfigs.reload(FIRQ15::LMSCONFIGS_S16_ID,mgr);

           refLmsOut.reload(FIRQ15::REF_LMSOUT_Q15_ID,mgr);
           refLmsErr.reload(FIRQ15::REF_LMSERR_Q15_ID,mgr);
           refNlmsOut.reload(FIRQ15::REF_NLMSOUT_Q15_ID,mgr);
           refNlmsErr.reload(FIRQ15::REF_NLMSERR_Q15_ID,mgr);

           lmsOutput.create(refLmsOut.nbSamples(),FIRQ15::OUT_Q15_ID,mgr);
           lmsErr.create(refLmsErr.nbSamples(),FIRQ15::ERR_Q15_ID,mgr);
        break;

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
        output.dump(mgr);

        switch(id)
        {
        case FIRQ15::TEST_LMS_Q15_2:
        case FIRQ15::TEST_LMS_NORM_Q15_3:
           lmsOutput.dump(mgr);
           lmsErr.dump(mgr);
        break;
        }
    }
