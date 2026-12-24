#include "ControllerTestsF32.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 120
#define SNR_THRESHOLD_SINCOS 90

/* 

PID is an iterative filter : the reference is computed with a strict
IEEE float32 replication of the C code (no FMA contraction), while the
board binary may contract multiplications and additions into FMA
instructions. The tiny per-sample difference accumulates over the
iterations, so the relative error threshold must leave margin for this
compiler dependent arithmetic (measured ~6.3e-5 with NB=128, projected
~2.2e-4 for NB=256 on M52).

*/
#define REL_ERROR (5.0e-4)

/* PID gains. Must match the ones used to generate the reference patterns. */
#define PID_KP (0.3f)
#define PID_KI (0.02f)
#define PID_KD (0.1f)

/* Angle used by Sin Cos, in degrees. */
#define THETA_F32 (0.1f)

/* Rotation angle used by Park / Inverse Park : theta = 27 degrees. */
#define SIN_VAL (0.4539905f)
#define COS_VAL (0.8910065f)

    void ControllerTestsF32::test_pid_f32()
    {
        const float32_t *inp=samples.ptr();
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            *outp++ = arm_pid_f32(&instPid, *inp++);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refPID,(float32_t)SNR_THRESHOLD);

        ASSERT_REL_ERROR(output,refPID,REL_ERROR);

    }

    void ControllerTestsF32::test_clarke_f32()
    {
        const float32_t *inp=samples.ptr();
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_clarke_f32(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refClarke,(float32_t)SNR_THRESHOLD);

    }

    void ControllerTestsF32::test_inv_clarke_f32()
    {
        const float32_t *inp=samples.ptr();
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_inv_clarke_f32(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refInvClarke,(float32_t)SNR_THRESHOLD);

    }

    void ControllerTestsF32::test_park_f32()
    {
        const float32_t *inp=samples.ptr();
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_park_f32(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1],SIN_VAL,COS_VAL);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refPark,(float32_t)SNR_THRESHOLD);

    }

    void ControllerTestsF32::test_inv_park_f32()
    {
        const float32_t *inp=samples.ptr();
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_inv_park_f32(inp[2*i],inp[2*i+1],&outp[2*i],&outp[2*i+1],SIN_VAL,COS_VAL);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refInvPark,(float32_t)SNR_THRESHOLD);

    }

    void ControllerTestsF32::test_sin_cos_f32()
    {
        float32_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            arm_sin_cos_f32(THETA_F32,&outp[2*i],&outp[2*i+1]);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refSinCos,(float32_t)SNR_THRESHOLD_SINCOS);

    }

    void ControllerTestsF32::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
        std::vector<Testing::param_t>::iterator it = params.begin();
        this->nbSamples = *it;

        switch(id)
        {
            case ControllerTestsF32::TEST_PID_F32_1:
              samples.reload(ControllerTestsF32::SAMPLES_F32_ID,mgr,this->nbSamples);
              refPID.reload(ControllerTestsF32::REF_PID_F32_ID,mgr,this->nbSamples);
              output.create(this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);

              instPid.Kp = PID_KP;
              instPid.Ki = PID_KI;
              instPid.Kd = PID_KD;
              arm_pid_init_f32(&instPid,1);
            break;

            case ControllerTestsF32::TEST_CLARKE_F32_2:
              samples.reload(ControllerTestsF32::SAMPLES_F32_ID,mgr,2*this->nbSamples);
              refClarke.reload(ControllerTestsF32::REF_CLARKE_F32_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);
            break;

            case ControllerTestsF32::TEST_INV_CLARKE_F32_3:
              samples.reload(ControllerTestsF32::SAMPLES_F32_ID,mgr,2*this->nbSamples);
              refInvClarke.reload(ControllerTestsF32::REF_INVCLARKE_F32_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);
            break;

            case ControllerTestsF32::TEST_PARK_F32_4:
              samples.reload(ControllerTestsF32::SAMPLES_F32_ID,mgr,2*this->nbSamples);
              refPark.reload(ControllerTestsF32::REF_PARK_F32_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);
            break;

            case ControllerTestsF32::TEST_INV_PARK_F32_5:
              samples.reload(ControllerTestsF32::SAMPLES_F32_ID,mgr,2*this->nbSamples);
              refInvPark.reload(ControllerTestsF32::REF_INVPARK_F32_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);
            break;

            case ControllerTestsF32::TEST_SIN_COS_F32_6:
              refSinCos.reload(ControllerTestsF32::REF_SINCOS_F32_ID,mgr,2*this->nbSamples);
              output.create(2*this->nbSamples,ControllerTestsF32::OUT_SAMPLES_F32_ID,mgr);
            break;
        }

    }

    void ControllerTestsF32::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        output.dump(mgr);
    }
