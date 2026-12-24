#include "ControllerTestsQ15.h"
#include <stdio.h>
#include "Error.h"

#define SNR_THRESHOLD 70

/* 

Reference patterns are generated with
a bit accurate replication of the C
fixed point implementation.

*/
#define ABS_ERROR_Q15 ((q15_t)2)

/* PID gains. Must match the ones used to generate the reference patterns. */
#define PID_KP (0x2666)
#define PID_KI (0x028F)
#define PID_KD (0x0CCD)

    void ControllerTestsQ15::test_pid_q15()
    {
        const q15_t *inp=samples.ptr();
        q15_t *outp=output.ptr();

        for(int i=0; i < this->nbSamples; i++)
        {
            *outp++ = arm_pid_q15(&instPid, *inp++);
        }

        ASSERT_EMPTY_TAIL(output);

        ASSERT_SNR(output,refPID,(float32_t)SNR_THRESHOLD);

        ASSERT_NEAR_EQ(output,refPID,ABS_ERROR_Q15);

    }

    void ControllerTestsQ15::setUp(Testing::testID_t id,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr)
    {
        std::vector<Testing::param_t>::iterator it = params.begin();
        this->nbSamples = *it;

        switch(id)
        {
            case ControllerTestsQ15::TEST_PID_Q15_1:
              samples.reload(ControllerTestsQ15::SAMPLES_Q15_ID,mgr,this->nbSamples);
              refPID.reload(ControllerTestsQ15::REF_PID_Q15_ID,mgr,this->nbSamples);
              output.create(this->nbSamples,ControllerTestsQ15::OUT_SAMPLES_Q15_ID,mgr);

              instPid.Kp = PID_KP;
              instPid.Ki = PID_KI;
              instPid.Kd = PID_KD;
              arm_pid_init_q15(&instPid,1);
            break;
        }

    }

    void ControllerTestsQ15::tearDown(Testing::testID_t id,Client::PatternMgr *mgr)
    {
        (void)id;
        output.dump(mgr);
    }
