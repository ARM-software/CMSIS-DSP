#include "MFCCF32.h"
#include <stdio.h>
#include "Error.h"

#include "mfccdata.h"

#define SNR_THRESHOLD 115

/* 

Reference patterns are generated with
a double precision computation.

*/
#define REL_ERROR (1.2e-3)
#define ABS_ERROR (1.0e-5)

#define NYQUIST_FFT_LEN 256


    void MFCCF32::test_mfcc_f32()
    {
        const float32_t *inp1=input1.ptr(); 
        float32_t *tmpinp=tmpin.ptr(); 
        float32_t *outp=output.ptr();
        float32_t *tmpp=tmp.ptr();


        memcpy((void*)tmpinp,(void*)inp1,sizeof(float32_t)*this->fftLen);
        #if defined(ARM_MATH_NEON)
        float32_t *tmp2p=tmp2.ptr();
        arm_mfcc_f32(&mfcc,tmpinp,outp,tmpp,tmp2p);
        #else
        arm_mfcc_f32(&mfcc,tmpinp,outp,tmpp);
        #endif

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,ref,(float32_t)SNR_THRESHOLD);

        ASSERT_CLOSE_ERROR(output,ref,ABS_ERROR,REL_ERROR);

    } 

   
    void MFCCF32::test_mfcc_nyquist_f32()
    {
        /* One MEL filter and one output : the log of the magnitude of the last bin */
        const uint32_t filterPos[1] = {NYQUIST_FFT_LEN / 2};
        const uint32_t filterLen[1] = {1};
        const float32_t one[1] = {1.0f};
        float32_t *tmpinp=tmpin.ptr(); 
        float32_t *tmpp=tmp.ptr();
        float32_t *outp=output.ptr();
        float32_t *windowp=window.ptr();

        /* Tone at the Nyquist frequency. All its energy is in the last bin */
        for(int i=0; i < NYQUIST_FFT_LEN; i++)
        {
            windowp[i] = 1.0f;
            tmpinp[i] = ((i & 1) != 0) ? -0.5f : 0.5f;
        }

        ASSERT_TRUE(arm_mfcc_init_f32(&mfcc,NYQUIST_FFT_LEN,1,1,one,
                    filterPos,filterLen,one,windowp) == ARM_MATH_SUCCESS);

        #if defined(ARM_MATH_NEON)
        arm_mfcc_f32(&mfcc,tmpinp,outp,tmpp,tmp2.ptr());
        #else
        arm_mfcc_f32(&mfcc,tmpinp,outp,tmpp);
        #endif

        /* tmp has the size given in the documentation */
        ASSERT_EMPTY_TAIL(tmp);
        ASSERT_EMPTY_TAIL(output);

        /* log(0.5 * NYQUIST_FFT_LEN) */
        ASSERT_NEAR_EQ(outp[0],(float32_t)4.852030f,(float32_t)1.0e-5f);
    }

    void MFCCF32::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
      
       (void)params;

       Testing::nbSamples_t nb=MAX_NB_SAMPLES; 

       
       switch(id)
       {
        case MFCCF32::TEST_MFCC_NYQUIST_F32_7:
#if defined(ARM_MFCC_USE_CFFT)
            tmp.create(2*NYQUIST_FFT_LEN,MFCCF32::TMP_MFCC_F32_ID,mgr);
#else
            tmp.create(NYQUIST_FFT_LEN,MFCCF32::TMP_MFCC_F32_ID,mgr);
#endif
            tmp2.create(NYQUIST_FFT_LEN,MFCCF32::TMP_MFCC_F32_ID,mgr);
            tmpin.create(NYQUIST_FFT_LEN,MFCCF32::TMPIN_MFCC_F32_ID,mgr);
            window.create(NYQUIST_FFT_LEN,MFCCF32::TMPIN_MFCC_F32_ID,mgr);
            output.create(1,MFCCF32::OUTPUT_MFCC_F32_ID,mgr);
        return;

        case MFCCF32::TEST_MFCC_F32_1:
        {  
            nb = 256;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_NOISE_256_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_NOISE_256_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                    nb,20,13,mfcc_dct_coefs_config1_f32,
                    mfcc_filter_pos_config3_f32,mfcc_filter_len_config3_f32,
                    mfcc_filter_coefs_config3_f32,
                    mfcc_window_coefs_config3_f32);
           
          }
          break;

        case MFCCF32::TEST_MFCC_F32_2:
          {
            nb = 512;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_NOISE_512_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_NOISE_512_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f32,
                      mfcc_filter_pos_config2_f32,mfcc_filter_len_config2_f32,
                      mfcc_filter_coefs_config2_f32,
                      mfcc_window_coefs_config2_f32);
            
          }
          break;
        case MFCCF32::TEST_MFCC_F32_3:
          {
            nb = 1024;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_NOISE_1024_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_NOISE_1024_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f32,
                      mfcc_filter_pos_config1_f32,mfcc_filter_len_config1_f32,
                      mfcc_filter_coefs_config1_f32,
                      mfcc_window_coefs_config1_f32);
           

          }
          break;

        case MFCCF32::TEST_MFCC_F32_4:
        {  
            nb = 256;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_SINE_256_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_SINE_256_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                    nb,20,13,mfcc_dct_coefs_config1_f32,
                    mfcc_filter_pos_config3_f32,mfcc_filter_len_config3_f32,
                    mfcc_filter_coefs_config3_f32,
                    mfcc_window_coefs_config3_f32);
            
          }
          break;

        case MFCCF32::TEST_MFCC_F32_5:
          {
            nb = 512;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_SINE_512_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_SINE_512_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f32,
                      mfcc_filter_pos_config2_f32,mfcc_filter_len_config2_f32,
                      mfcc_filter_coefs_config2_f32,
                      mfcc_window_coefs_config2_f32);
            
          }
          break;
        case MFCCF32::TEST_MFCC_F32_6:
          {
            nb = 1024;
            this->fftLen = nb;
            ref.reload(MFCCF32::REF_MFCC_SINE_1024_F32_ID,mgr,nb);
            input1.reload(MFCCF32::INPUTS_MFCC_SINE_1024_F32_ID,mgr,nb);
            arm_mfcc_init_f32(&mfcc,
                      nb,20,13,mfcc_dct_coefs_config1_f32,
                      mfcc_filter_pos_config1_f32,mfcc_filter_len_config1_f32,
                      mfcc_filter_coefs_config1_f32,
                      mfcc_window_coefs_config1_f32);
           

          }
          break;

       }
      
#if defined(ARM_MATH_NEON)
      tmp.create(nb,MFCCF32::TMP_MFCC_F32_ID,mgr);
#else
      tmp.create(2*nb,MFCCF32::TMP_MFCC_F32_ID,mgr);
#endif
      tmp2.create(nb,MFCCF32::TMP_MFCC_F32_ID,mgr);

      tmpin.create(nb,MFCCF32::TMPIN_MFCC_F32_ID,mgr);
      output.create(ref.nbSamples(),MFCCF32::OUTPUT_MFCC_F32_ID,mgr);

    }

    void MFCCF32::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        (void)mgr;
        //output.dump(mgr);
    }
