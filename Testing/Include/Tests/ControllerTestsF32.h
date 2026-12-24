#include "Test.h"
#include "Pattern.h"

#include "dsp/controller_functions.h"

class ControllerTestsF32:public Client::Suite
    {
        public:
            ControllerTestsF32(Testing::testID_t id);
            virtual void setUp(Testing::testID_t,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr);
            virtual void tearDown(Testing::testID_t,Client::PatternMgr *mgr);
        private:
            #include "ControllerTestsF32_decl.h"

            Client::Pattern<float32_t> samples;

            Client::RefPattern<float32_t> refPID;
            Client::RefPattern<float32_t> refClarke;
            Client::RefPattern<float32_t> refInvClarke;
            Client::RefPattern<float32_t> refPark;
            Client::RefPattern<float32_t> refInvPark;
            Client::RefPattern<float32_t> refSinCos;

            Client::LocalPattern<float32_t> output;

            int nbSamples;

            arm_pid_instance_f32 instPid;
    };
