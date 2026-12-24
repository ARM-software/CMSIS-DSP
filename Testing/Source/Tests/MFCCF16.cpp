#include "MFCCF16.h"
#include <stdio.h>
#include "Error.h"

#include "mfccdata_f16.h"

#define SNR_THRESHOLD 45

/* 

Reference patterns are generated with
a double precision computation.

*/
#define REL_ERROR (2.0e-2)
#define ABS_ERROR (2.0e-2)

#define NYQUIST_FFT_LEN 256


    void MFCCF16::test_mfcc_f16()
    {
        const float16_t *inp1=input1.ptr(); 
        float16_t *tmpinp=tmpin.ptr(); 
        float16_t *outp=output.ptr();
        float16_t *tmpp=tmp.ptr();
        


        memcpy((void*)tmpinp,(void*)inp1,sizeof(float16_t)*this->fftLen);
        #if defined(ARM_MATH_NEON_FLOAT16) && defined(ARM_FLOAT16_SUPPORTED)
        float16_t *tmp2p=tmp2.ptr();
        arm_mfcc_f16(&mfcc,tmpinp,outp,tmpp,tmp2p);
        #else
        arm_mfcc_f16(&mfcc,tmpinp,outp,tmpp);
        #endif 

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,ref,(float32_t)SNR_THRESHOLD);

        ASSERT_CLOSE_ERROR(output,ref,ABS_ERROR,REL_ERROR);

    } 

   
    void MFCCF16::test_mfcc_nyquist_f16()
    {
        /* One MEL filter and one output : the log of the magnitude of the last bin */
        const uint32_t filterPos[1] = {NYQUIST_FFT_LEN / 2};
        const uint32_t filterLen[1] = {1};
        const float16_t one[1] = {1.0f16};
        float16_t *tmpinp=tmpin.ptr(); 
        float16_t *tmpp=tmp.ptr();
        float16_t *outp=output.ptr();
        float16_t *windowp=window.ptr();

        /* Tone at the Nyquist frequency. All its energy is in the last bin */
        for(int i=0; i < NYQUIST_FFT_LEN; i++)
        {
            windowp[i] = 1.0f16;
            tmpinp[i] = ((i & 1) != 0) ? -0.5f16 : 0.5f16;
        }

        ASSERT_TRUE(arm_mfcc_init_f16(&mfcc,NYQUIST_FFT_LEN,1,1,one,
                    filterPos,filterLen,one,windowp) == ARM_MATH_SUCCESS);

        #if defined(ARM_MATH_NEON_FLOAT16) && defined(ARM_FLOAT16_SUPPORTED)
        arm_mfcc_f16(&mfcc,tmpinp,outp,tmpp,tmp2.ptr());
        #else
        arm_mfcc_f16(&mfcc,tmpinp,outp,tmpp);
        #endif

        /* tmp has the size given in the documentation */
        ASSERT_EMPTY_TAIL(tmp);
        ASSERT_EMPTY_TAIL(output);

        /* log(0.5 * NYQUIST_FFT_LEN) */
        ASSERT_NEAR_EQ(outp[0],(float16_t)4.852030f16,(float16_t)1.0e-2f16);
    }

    void MFCCF16::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;

       Testing::nbSamples_t nb=MAX_NB_SAMPLES; 

       
       switch(id)
       {
        case MFCCF16::TEST_MFCC_NYQUIST_F16_7:
#if defined(ARM_MFCC_USE_CFFT)
            tmp.create(2*NYQUIST_FFT_LEN,MFCCF16::TMP_MFCC_F16_ID,mgr);
#else
            tmp.create(NYQUIST_FFT_LEN,MFCCF16::TMP_MFCC_F16_ID,mgr);
#endif
            tmp2.create(NYQUIST_FFT_LEN,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(NYQUIST_FFT_LEN,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
            window.create(NYQUIST_FFT_LEN,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
            output.create(1,MFCCF16::OUTPUT_MFCC_F16_ID,mgr);
        return;

        case MFCCF16::TEST_MFCC_F16_1:
        {  
            nb = 256;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_NOISE_256_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_NOISE_256_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                    nb,20,13,mfcc_dct_coefs_config1_f16,
                    mfcc_filter_pos_config3_f16,mfcc_filter_len_config3_f16,
                    mfcc_filter_coefs_config3_f16,
                    mfcc_window_coefs_config3_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
          }
          break;

        case MFCCF16::TEST_MFCC_F16_2:
          {
            nb = 512;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_NOISE_512_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_NOISE_512_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f16,
                      mfcc_filter_pos_config2_f16,mfcc_filter_len_config2_f16,
                      mfcc_filter_coefs_config2_f16,
                      mfcc_window_coefs_config2_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
          }
          break;
        case MFCCF16::TEST_MFCC_F16_3:
          {
            nb = 1024;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_NOISE_1024_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_NOISE_1024_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f16,
                      mfcc_filter_pos_config1_f16,mfcc_filter_len_config1_f16,
                      mfcc_filter_coefs_config1_f16,
                      mfcc_window_coefs_config1_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);

          }
          break;

        case MFCCF16::TEST_MFCC_F16_4:
        {  
            nb = 256;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_SINE_256_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_SINE_256_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                    nb,20,13,mfcc_dct_coefs_config1_f16,
                    mfcc_filter_pos_config3_f16,mfcc_filter_len_config3_f16,
                    mfcc_filter_coefs_config3_f16,
                    mfcc_window_coefs_config3_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
          }
          break;

        case MFCCF16::TEST_MFCC_F16_5:
          {
            nb = 512;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_SINE_512_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_SINE_512_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f16,
                      mfcc_filter_pos_config2_f16,mfcc_filter_len_config2_f16,
                      mfcc_filter_coefs_config2_f16,
                      mfcc_window_coefs_config2_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);
          }
          break;
        case MFCCF16::TEST_MFCC_F16_6:
          {
            nb = 1024;
            this->fftLen = nb;
            ref.reload(MFCCF16::REF_MFCC_SINE_1024_F16_ID,mgr,nb);
            input1.reload(MFCCF16::INPUTS_MFCC_SINE_1024_F16_ID,mgr,nb);
            arm_mfcc_init_f16(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f16,
                      mfcc_filter_pos_config1_f16,mfcc_filter_len_config1_f16,
                      mfcc_filter_coefs_config1_f16,
                      mfcc_window_coefs_config1_f16);
            tmp.create(2*nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmp2.create(nb,MFCCF16::TMP_MFCC_F16_ID,mgr);
            tmpin.create(nb,MFCCF16::TMPIN_MFCC_F16_ID,mgr);

          }
          break;

       }
      

       output.create(ref.nbSamples(),MFCCF16::OUTPUT_MFCC_F16_ID,mgr);

    }

    void MFCCF16::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        (void)mgr;
        //output.dump(mgr);
    }
