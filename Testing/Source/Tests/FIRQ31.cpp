#include "FIRQ31.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 100

#define ABS_ERROR_Q31 ((q31_t)2)

#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
static __ALIGNED(8) q31_t coeffArray[32];
#endif

/* The adaptive algorithms update their coefficients in place.
   The coefficient patterns may be read-only, so the algorithms
   are initialized with writable static buffers.
*/
static __ALIGNED(8) q31_t lmsCoefBuf[8];
static __ALIGNED(8) q31_t nlmsCoefBuf[8];
static __ALIGNED(8) q31_t lmsStateBuf[16];
static __ALIGNED(8) q31_t nlmsStateBuf[16];

#define LMS_MU_Q31 (0x0CCCCCCD)
#define LMS_POSTSHIFT_Q31 (0)

static void checkInnerTail(q31_t *b)
{
    ASSERT_TRUE(b[0] == 0);
    ASSERT_TRUE(b[1] == 0);
    ASSERT_TRUE(b[2] == 0);
    ASSERT_TRUE(b[3] == 0);
}

// Coef must be padded to a multiple of 4
#define FIRCOEFPADDING 2

    void FIRQ31::test_fir_q31()
    {
        

        const int16_t *configp = configs.ptr();
        q31_t *statep = state.ptr();
        const q31_t *orgcoefsp = coefs.ptr();

        const q31_t *coefsp;
        const q31_t *inputp = inputs.ptr();
        q31_t *outp = output.ptr();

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
        for(i=0; i < configs.nbSamples() ; i += 2)
        {
           blockSize = configp[0];
           numTaps = configp[1];

#if defined(ARM_MATH_MVEI) && !defined(ARM_MATH_AUTOVECTORIZE)
           /* Copy coefficients and pad to zero 
           */
           memset(coeffArray,127,32*sizeof(q31_t));
           round = numTaps >> FIRCOEFPADDING;
           if ((round << FIRCOEFPADDING) < numTaps)
           {
             round ++;
           }
           round = round<<FIRCOEFPADDING;
           memset(coeffArray,0,round*sizeof(q31_t));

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
           arm_fir_init_q31(&this->S,numTaps,coefsp,statep,blockSize);

           /*

           Input pointer is reset since the same input pattern is used

           */
           inputp = inputs.ptr();

           /*
           
           Python script is filtering a 2*blockSize number of samples.
           We do the same filtering in two pass to check (indirectly that
           the state management of the fir is working.)

           */
           arm_fir_q31(&this->S,inputp,outp,blockSize);
           outp += blockSize;
           checkInnerTail(outp);

           inputp += blockSize;
           arm_fir_q31(&this->S,inputp,outp,blockSize);
           outp += blockSize;
           checkInnerTail(outp);

           configp += 2;
           orgcoefsp += numTaps;



        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,ref,(q31_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,ref,ABS_ERROR_Q31);

    } 


    void FIRQ31::test_lms_q31()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const q31_t *orgcoefsp = lmsCoefs.ptr();
        const q31_t *inputp = lmsInputs.ptr();
        const q31_t *refp = lmsRefs.ptr();

        q31_t *outp = lmsOutput.ptr();
        q31_t *errp = lmsErr.ptr();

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

           arm_lms_init_q31(&instLms,numTaps,lmsCoefBuf,lmsStateBuf,LMS_MU_Q31,blockSize,LMS_POSTSHIFT_Q31);

           arm_lms_q31(&instLms,inputp,(q31_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_q31(&instLms,inputp + blockSize,(q31_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        ASSERT_SNR(lmsOutput,refLmsOut,(q31_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsOutput,refLmsOut,ABS_ERROR_Q31);

        ASSERT_SNR(lmsErr,refLmsErr,(q31_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsErr,refLmsErr,ABS_ERROR_Q31);
    } 


    void FIRQ31::test_lms_norm_q31()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const q31_t *orgcoefsp = lmsCoefs.ptr();
        const q31_t *inputp = lmsInputs.ptr();
        const q31_t *refp = lmsRefs.ptr();

        q31_t *outp = lmsOutput.ptr();
        q31_t *errp = lmsErr.ptr();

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

           arm_lms_norm_init_q31(&instLmsNorm,numTaps,nlmsCoefBuf,nlmsStateBuf,LMS_MU_Q31,blockSize,LMS_POSTSHIFT_Q31);

           arm_lms_norm_q31(&instLmsNorm,inputp,(q31_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_norm_q31(&instLmsNorm,inputp + blockSize,(q31_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        ASSERT_SNR(lmsOutput,refNlmsOut,(q31_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsOutput,refNlmsOut,ABS_ERROR_Q31);

        ASSERT_SNR(lmsErr,refNlmsErr,(q31_t)SNR_THRESHOLD);
        ASSERT_NEAR_EQ(lmsErr,refNlmsErr,ABS_ERROR_Q31);
    } 

 
    void FIRQ31::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;
       switch(id)
       {
        case FIRQ31::TEST_FIR_Q31_1:
          
        break;

        case FIRQ31::TEST_LMS_Q31_2:
        case FIRQ31::TEST_LMS_NORM_Q31_3:
           lmsInputs.reload(FIRQ31::LMSINPUTS_Q31_ID,mgr);
           lmsRefs.reload(FIRQ31::LMSREFS_Q31_ID,mgr);
           lmsCoefs.reload(FIRQ31::LMSCOEFS_Q31_ID,mgr);
           lmsConfigs.reload(FIRQ31::LMSCONFIGS_S16_ID,mgr);

           refLmsOut.reload(FIRQ31::REF_LMSOUT_Q31_ID,mgr);
           refLmsErr.reload(FIRQ31::REF_LMSERR_Q31_ID,mgr);
           refNlmsOut.reload(FIRQ31::REF_NLMSOUT_Q31_ID,mgr);
           refNlmsErr.reload(FIRQ31::REF_NLMSERR_Q31_ID,mgr);

           lmsOutput.create(refLmsOut.nbSamples(),FIRQ31::OUT_Q31_ID,mgr);
           lmsErr.create(refLmsErr.nbSamples(),FIRQ31::ERR_Q31_ID,mgr);
        break;

       }
      

       inputs.reload(FIRQ31::FIRINPUTS_Q31_ID,mgr);
       coefs.reload(FIRQ31::FIRCOEFS_Q31_ID,mgr);
       configs.reload(FIRQ31::FIRCONFIGS_S16_ID,mgr);
       ref.reload(FIRQ31::FIRREFS_Q31_ID,mgr);

       output.create(ref.nbSamples(),FIRQ31::OUT_Q31_ID,mgr);
       /* > Max blockSize + numTaps - 1 as generated by Python script */
       state.create(47 + 47+47,FIRQ31::OUT_Q31_ID,mgr);
    }

    void FIRQ31::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        output.dump(mgr);

        switch(id)
        {
        case FIRQ31::TEST_LMS_Q31_2:
        case FIRQ31::TEST_LMS_NORM_Q31_3:
           lmsOutput.dump(mgr);
           lmsErr.dump(mgr);
        break;
        }
    }
