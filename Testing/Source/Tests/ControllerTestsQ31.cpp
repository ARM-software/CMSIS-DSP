#include "ControllerTestsQ31.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 100

/*

Reference patterns are generated with
a bit accurate replication of the C
fixed point implementation.

*/
#define ABS_ERROR_Q31 ((q31_t)2)

/* SinCos reference is the official scalar (q63) implementation : the
test measures the deviation of optimized variants (e.g. MVE). Worst
measured deviation over the angle domain is 14 LSB -> threshold 32. */
#define ABS_ERROR_SINCOS_Q31 ((q31_t)32)

/* PID gains. Must match the ones used to generate the reference patterns. */
#define PID_KP (0x26666666)
#define PID_KI (0x028F5C29)
#define PID_KD (0x0CCCCCCD)

/* Angle used by Sin Cos : 18 degrees encoded in 1.32 format. */
#define THETA_Q31 (0x0ccccccd)

/* Rotation angle used by Park / Inverse Park : theta = 27 degrees. */
#define SIN_VAL (0x3a1c5c56)
#define COS_VAL (0x720c8074)

    void ControllerTestsQ31::test_pid_q31()
    {
        const q31_t *inp=samples.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            *outp++ = arm_pid_q31(&instPid, *inp++);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refPID,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refPID,ABS_ERROR_Q31);

    }

    void ControllerTestsQ31::test_clarke_q31()
    {
        const q31_t *inp=samples.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_clarke_q31(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refClarke,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refClarke,ABS_ERROR_Q31);

    }

    void ControllerTestsQ31::test_inv_clarke_q31()
    {
        const q31_t *inp=samples.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_inv_clarke_q31(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refInvClarke,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refInvClarke,ABS_ERROR_Q31);

    }

    void ControllerTestsQ31::test_park_q31()
    {
        const q31_t *inp=samples.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_park_q31(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1],SIN_VAL,COS_VAL);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refPark,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refPark,ABS_ERROR_Q31);

    }

    void ControllerTestsQ31::test_inv_park_q31()
    {
        const q31_t *inp=samples.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_inv_park_q31(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1],SIN_VAL,COS_VAL);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refInvPark,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refInvPark,ABS_ERROR_Q31);

    }

    void ControllerTestsQ31::test_sin_cos_q31()
    {
        const q31_t *inp=sinCosInputs.ptr();
        q31_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_sin_cos_q31(inp[i],&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refSinCos,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refSinCos,ABS_ERROR_SINCOS_Q31);

    }

    void ControllerTestsQ31::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
        std::vector<Testing::param_t>::iterator it = params.begin();
        this->nbSamples = *it;

        switch(id)
        {
            case ControllerTestsQ31::TEST_PID_Q31_1:
              samples.reload(ControllerTestsQ31::SAMPLES_Q31_ID,mgr,this->nbSamples);
              refPID.reload(ControllerTestsQ31::REF_PID_Q31_ID,mgr,this->nbSamples);
              output.create(this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);

              instPid.Kp = PID_KP;
              instPid.Ki = PID_KI;
              instPid.Kd = PID_KD;
              arm_pid_init_q31(&instPid,1);
            break;

            case ControllerTestsQ31::TEST_CLARKE_Q31_2:
              samples.reload(ControllerTestsQ31::SAMPLES_Q31_ID,mgr,2*this->nbSamples);
              refClarke.reload(ControllerTestsQ31::REF_CLARKE_Q31_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);
            break;

            case ControllerTestsQ31::TEST_INV_CLARKE_Q31_3:
              samples.reload(ControllerTestsQ31::SAMPLES_Q31_ID,mgr,2*this->nbSamples);
              refInvClarke.reload(ControllerTestsQ31::REF_INVCLARKE_Q31_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);
            break;

            case ControllerTestsQ31::TEST_PARK_Q31_4:
              samples.reload(ControllerTestsQ31::SAMPLES_Q31_ID,mgr,2*this->nbSamples);
              refPark.reload(ControllerTestsQ31::REF_PARK_Q31_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);
            break;

            case ControllerTestsQ31::TEST_INV_PARK_Q31_5:
              samples.reload(ControllerTestsQ31::SAMPLES_Q31_ID,mgr,2*this->nbSamples);
              refInvPark.reload(ControllerTestsQ31::REF_INVPARK_Q31_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);
            break;

            case ControllerTestsQ31::TEST_SIN_COS_Q31_6:
              sinCosInputs.reload(ControllerTestsQ31::SINCOSINPUT_Q31_ID,mgr,this->nbSamples);
              refSinCos.reload(ControllerTestsQ31::REF_SINCOS_Q31_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsQ31::OUT_SAMPLES_Q31_ID,mgr);
            break;
        }

    }

    void ControllerTestsQ31::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        output.dump(mgr);
    }
