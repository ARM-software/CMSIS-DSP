#include "Test.h"
#include "Pattern.h"

#include "dsp/controller_functions.h"

class ControllerTestsQ31:public Client::Suite
    {
        public:
            ControllerTestsQ31(Testing::testID_t id);
            virtual void setUp(Testing::testID_t,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr);
            virtual void tearDown(Testing::testID_t,Client::PatternMgr *mgr);
        private:
            #include "ControllerTestsQ31_decl.h"

            Client::Pattern<q31_t> samples;
            Client::Pattern<q31_t> sinCosInputs;

            Client::RefPattern<q31_t> refPID;
            Client::RefPattern<q31_t> refClarke;
            Client::RefPattern<q31_t> refInvClarke;
            Client::RefPattern<q31_t> refPark;
            Client::RefPattern<q31_t> refInvPark;
            Client::RefPattern<q31_t> refSinCos;

            Client::LocalPattern<q31_t> output;

            int nbSamples;

            arm_pid_instance_q31 instPid;
    };
