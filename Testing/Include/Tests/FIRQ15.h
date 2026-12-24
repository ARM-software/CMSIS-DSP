#include "Test.h"
#include "Pattern.h"

#include "dsp/filtering_functions.h"

class FIRQ15:public Client::Suite
    {
        public:
            FIRQ15(Testing::testID_t id);
            virtual void setUp(Testing::testID_t,std::vector<Testing::param_t>& params,Client::PatternMgr *mgr);
            virtual void tearDown(Testing::testID_t,Client::PatternMgr *mgr);
        private:
            #include "FIRQ15_decl.h"
            
            Client::Pattern<q15_t> coefs;
            Client::Pattern<q15_t> inputs;
            Client::RefPattern<int16_t> configs;
            Client::LocalPattern<q15_t> output;
            Client::LocalPattern<q15_t> state;
            // Reference patterns are not loaded when we are in dump mode
            Client::RefPattern<q15_t> ref;

            Client::Pattern<q15_t> lmsInputs;
            Client::Pattern<q15_t> lmsRefs;
            Client::Pattern<q15_t> lmsCoefs;
            Client::RefPattern<int16_t> lmsConfigs;

            Client::RefPattern<q15_t> refLmsOut;
            Client::RefPattern<q15_t> refLmsErr;
            Client::RefPattern<q15_t> refNlmsOut;
            Client::RefPattern<q15_t> refNlmsErr;

            Client::LocalPattern<q15_t> lmsOutput;
            Client::LocalPattern<q15_t> lmsErr;

            arm_fir_instance_q15 S;
            arm_lms_instance_q15 instLms;
            arm_lms_norm_instance_q15 instLmsNorm;
    };
