#include "FIRF32.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 120

/* 

Reference patterns are generated with
a double precision computation.

*/
#define REL_ERROR (3.0e-5)

#if defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE)
static __ALIGNED(8) float32_t coeffArray[32];
#endif 

/* The adaptive algorithms update their coefficients in place.
   The coefficient patterns may be read-only, so the algorithms
   are initialized with writable static buffers.
*/
static __ALIGNED(8) float32_t lmsCoefBuf[8];
static __ALIGNED(8) float32_t nlmsCoefBuf[8];
static __ALIGNED(8) float32_t lmsStateBuf[16];
static __ALIGNED(8) float32_t nlmsStateBuf[16];

#define LMS_MU_F32 (0.1f)

static void checkInnerTail(float32_t *b)
{
    ASSERT_TRUE(b[0] == 0.0f);
    ASSERT_TRUE(b[1] == 0.0f);
    ASSERT_TRUE(b[2] == 0.0f);
    ASSERT_TRUE(b[3] == 0.0f);
}

// Coef must be padded to a multiple of 4
#define FIRCOEFPADDING 2

    void FIRF32::test_fir_f32()
    {
        

        const int16_t *configp = configs.ptr();
        float32_t *statep = state.ptr();
        const float32_t *orgcoefsp = coefs.ptr();
        
        const float32_t *coefsp;
        const float32_t *inputp = inputs.ptr();

        float32_t *outp = output.ptr();

        unsigned long i;
#if defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE)
        int j;
#endif
        int blockSize;
        int numTaps;
#if defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE)
        int round;
#endif


        /*

        Python script is generating different tests with
        different blockSize and numTaps.

        We loop on those configs.

        */
        for(i=0; i < configs.nbSamples() ; i += 2)
        {
           blockSize = configp[0];
           numTaps = configp[1];

#if defined(ARM_MATH_MVEF) && !defined(ARM_MATH_AUTOVECTORIZE)
           /* Copy coefficients and pad to zero 
           */
           memset(coeffArray,127,32*sizeof(float32_t));
           round = numTaps >> FIRCOEFPADDING;
           if ((round << FIRCOEFPADDING) < numTaps)
           {
             round ++;
           }
           round = round<<FIRCOEFPADDING;
           memset(coeffArray,0,round*sizeof(float32_t));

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
           arm_fir_init_f32(&this->S,numTaps,coefsp,statep,blockSize);

           /*

           Input pointer is reset since the same input pattern is used

           */
           inputp = inputs.ptr();

          
           /*
           
           Python script is filtering a 2*blockSize number of samples.
           We do the same filtering in two pass to check (indirectly that
           the state management of the fir is working.)

           */

           
           arm_fir_f32(&this->S,inputp,outp,blockSize);
           
           outp += blockSize;
           checkInnerTail(outp);
           
           inputp += blockSize;
           arm_fir_f32(&this->S,inputp,outp,blockSize);
           outp += blockSize;
           checkInnerTail(outp);

           configp += 2;
           orgcoefsp += numTaps;

        }


        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,ref,(float32_t)SNR_THRESHOLD);

        ASSERT_REL_ERROR(output,ref,REL_ERROR);

    } 


    void FIRF32::test_lms_f32()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const float32_t *orgcoefsp = lmsCoefs.ptr();
        const float32_t *inputp = lmsInputs.ptr();
        const float32_t *refp = lmsRefs.ptr();

        float32_t *outp = lmsOutput.ptr();
        float32_t *errp = lmsErr.ptr();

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

           arm_lms_init_f32(&instLms,numTaps,lmsCoefBuf,lmsStateBuf,LMS_MU_F32,blockSize);

           arm_lms_f32(&instLms,inputp,(float32_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_f32(&instLms,inputp + blockSize,(float32_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        /* The first outputs of each configuration are zero (zero initial
           coefficients), so no relative error assertion is done.
        */
        ASSERT_SNR(lmsOutput,refLmsOut,(float32_t)SNR_THRESHOLD);
        ASSERT_SNR(lmsErr,refLmsErr,(float32_t)SNR_THRESHOLD);
    } 


    void FIRF32::test_lms_norm_f32()
    {
        const int16_t *configp = lmsConfigs.ptr();
        const float32_t *orgcoefsp = lmsCoefs.ptr();
        const float32_t *inputp = lmsInputs.ptr();
        const float32_t *refp = lmsRefs.ptr();

        float32_t *outp = lmsOutput.ptr();
        float32_t *errp = lmsErr.ptr();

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

           arm_lms_norm_init_f32(&instLmsNorm,numTaps,nlmsCoefBuf,nlmsStateBuf,LMS_MU_F32,blockSize);

           arm_lms_norm_f32(&instLmsNorm,inputp,(float32_t*)refp,outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           arm_lms_norm_f32(&instLmsNorm,inputp + blockSize,(float32_t*)(refp + blockSize),outp,errp,blockSize);
           outp += blockSize;
           errp += blockSize;

           configp += 2;
           orgcoefsp += numTaps;
        }

        ASSERT_EMPTY_TAIL(lmsOutput);
        ASSERT_EMPTY_TAIL(lmsErr);

        /* The first outputs of each configuration are zero (zero initial
           coefficients), so no relative error assertion is done.
        */
        ASSERT_SNR(lmsOutput,refNlmsOut,(float32_t)SNR_THRESHOLD);
        ASSERT_SNR(lmsErr,refNlmsErr,(float32_t)SNR_THRESHOLD);
    } 

 
    void FIRF32::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;
       
       switch(id)
       {
        case FIRF32::TEST_FIR_F32_1:
        break;

        case FIRF32::TEST_LMS_F32_2:
        case FIRF32::TEST_LMS_NORM_F32_3:
           lmsInputs.reload(FIRF32::LMSINPUTS_F32_ID,mgr);
           lmsRefs.reload(FIRF32::LMSREFS_F32_ID,mgr);
           lmsCoefs.reload(FIRF32::LMSCOEFS_F32_ID,mgr);
           lmsConfigs.reload(FIRF32::LMSCONFIGS_S16_ID,mgr);

           refLmsOut.reload(FIRF32::REF_LMSOUT_F32_ID,mgr);
           refLmsErr.reload(FIRF32::REF_LMSERR_F32_ID,mgr);
           refNlmsOut.reload(FIRF32::REF_NLMSOUT_F32_ID,mgr);
           refNlmsErr.reload(FIRF32::REF_NLMSERR_F32_ID,mgr);

           lmsOutput.create(refLmsOut.nbSamples(),FIRF32::OUT_F32_ID,mgr);
           lmsErr.create(refLmsErr.nbSamples(),FIRF32::ERR_F32_ID,mgr);
        break;

       }
      

       inputs.reload(FIRF32::FIRINPUTS_F32_ID,mgr);
       coefs.reload(FIRF32::FIRCOEFS_F32_ID,mgr);
       configs.reload(FIRF32::FIRCONFIGS_S16_ID,mgr);
       ref.reload(FIRF32::FIRREFS_F32_ID,mgr);

       output.create(ref.nbSamples(),FIRF32::OUT_F32_ID,mgr);
       /* Max 2*blockSize + numTaps - 1 as generated by Python script 
          A temp buffer blockSize is used by Helium implementation.
          It is at beginning of state buffer and is NOT the state
          of the FIR which is in the following part.
       */
       state.create(47+47,FIRF32::OUT_F32_ID,mgr);



    }

    void FIRF32::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        output.dump(mgr);

        switch(id)
        {
        case FIRF32::TEST_LMS_F32_2:
        case FIRF32::TEST_LMS_NORM_F32_3:
           lmsOutput.dump(mgr);
           lmsErr.dump(mgr);
        break;
        }
    }
