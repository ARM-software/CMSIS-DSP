#include "Test.h"
#include "Pattern.h"

#include "dsp/controller_functions.h"

class ControllerTestsQ15:public Client::Suite
    {
        public:
            ControllerTestsQ15(Testing::testID_t id);
            virtual void setUp(Testing::testID_t,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr);
            virtual void tearDown(Testing::testID_t,Client::PatternMgr *mgr);
        private:
            #include "ControllerTestsQ15_decl.h"

            Client::Pattern<q15_t> samples;

            Client::RefPattern<q15_t> refPID;

            Client::LocalPattern<q15_t> output;

            int nbSamples;

            arm_pid_instance_q15 instPid;
    };
