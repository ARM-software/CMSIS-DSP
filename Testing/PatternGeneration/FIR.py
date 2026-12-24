import os.path
import numpy as np
import itertools
import Tools
from scipy import signal
#from pylab import figure, clf, plot, xlabel, ylabel, xlim, ylim, title, grid, axes, show,semilogx, semilogy

# Those patterns are used for tests and benchmarks.
# For tests, there is the need to add tests for saturation

def cartesian(*somelists):
   r=[]
   for element in itertools.product(*somelists):
       r.append(element)
   return(r)

def writeTests(config,format):
    NBSAMPLES=256
    NUMTAPS = 64

    samples=np.random.randn(NBSAMPLES)
    refs=np.random.randn(NBSAMPLES)
    taps=np.random.randn(NUMTAPS)

    samples = Tools.normalize(samples)
    refs = Tools.normalize(refs)
    taps = Tools.normalize(taps)
    

    ### For benchmarks

    config.writeInput(1, samples,"Samples")
    config.writeInput(1, taps,"Coefs")
    config.writeInput(1, refs,"Refs")

    ### For tests

    # blocksize 1 2 3 8 11 
    # taps 1 2 3 4 5 6 7 8 11 25
    # state numTaps + blockSize - 1
    # ref blockSize

    # Maximum number of samples for all tested FIR configurations is 2*23
    t = np.linspace(0, 1, 2*23)

    x = np.sin(2*np.pi*50*t)+np.random.randn(len(t)) * 0.08
    x = Tools.normalize(x)
    # To avoid saturation
    x = x / 30.0
    

    config.writeInput(1, x,"FirInput")
    tapConfigs=[] 
    output=[] 
    defs=[] 

    if format == Tools.F64 or format == 0 or format == 31:
       blk = [1, 2, 3, 8, 9,10,11, 16, 23]
       taps = [1, 2, 3, 4, 5, 6, 7, 8, 11, 16, 23, 25]
    elif format == 15 or format == 16:
       blk = [1, 2, 3, 12,13,14,15]
       taps = [2, 3, 4, 5, 6, 7, 8, 11, 25]
    elif format == 7:
       blk = [1, 2, 3 ,20,21,22,23]
       taps = [1, 2, 3, 4, 5, 6, 7, 8, 11, 25]

    configs = cartesian(blk,taps)

    nb=1

    for (b,t) in configs:
        nbTaps=t
        # nbTaps + 2 to be sure all coefficients are not saturated
        pythonCoefs = np.array(list(range(1,nbTaps+1)))/(1.0*(nbTaps+2))
        coefs=pythonCoefs

        if format == 15:
          if t % 2 == 1:
            nbTaps = nbTaps + 1 
            coefs = np.append(coefs,[0.0])
        
        out=signal.lfilter(pythonCoefs,[1.0],x[0:2*b])

        output += list(out)
        coefs = list(coefs)
        coefs.reverse()
        tapConfigs += coefs
        defs += [b,nbTaps]

        nb = nb + 1

    config.writeInput(1, output,"FirRefs")
    config.writeInput(1, tapConfigs,"FirCoefs")
    config.writeReferenceS16(1,defs,"FirConfigs")


# ---------------------------------------------------------------------
# LMS / NLMS test patterns and references.
#
# The references are a bit accurate replication of the scalar
# implementations of arm_lms_{f32,q31,q15} and
# arm_lms_norm_{f32,q31,q15}.
# ---------------------------------------------------------------------

LMS_NUMTAPS = [2,3,5,8]
LMS_BLOCKS  = [1,2,3,8]

LMS_MU_F32 = 0.1
LMS_MU_Q31 = 0x0CCCCCCD   # 0.1 in 1.31 format
LMS_MU_Q15 = 0x0CCD       # 0.1 in 1.15 format

LMS_POSTSHIFT_Q31 = 0
LMS_POSTSHIFT_Q15 = 0

# from filtering_functions.h
DELTA_Q31 = 0x100
DELTA_Q15 = 0x5

# from arm_common_tables.c
RECIP_TABLE_Q31 = [
    0x7F03F03F,0x7D137420,0x7B31E739,0x795E9F94,0x7798FD29,0x75E06928,
    0x7434554D,0x72943B4B,0x70FF9C40,0x6F760031,0x6DF6F593,0x6C8210E3,
    0x6B16EC3A,0x69B526F6,0x685C655F,0x670C505D,0x65C4952D,0x6484E519,
    0x634CF53E,0x621C7E4F,0x60F33C61,0x5FD0EEB3,0x5EB55785,0x5DA03BEB,
    0x5C9163A1,0x5B8898E6,0x5A85A85A,0x598860DF,0x58909373,0x579E1318,
    0x56B0B4B8,0x55C84F0B,0x54E4BA80,0x5405D124,0x532B6E8F,0x52556FD0,
    0x5183B35A,0x50B618F3,0x4FEC81A2,0x4F26CFA2,0x4E64E64E,0x4DA6AA1D,
    0x4CEC008B,0x4C34D010,0x4B810016,0x4AD078EF,0x4A2323C4,0x4978EA96,
    0x48D1B827,0x482D77FE,0x478C1657,0x46ED801D,0x4651A2E5,0x45B86CE2,
    0x4521CCE1,0x448DB244,0x43FC0CFA,0x436CCD78,0x42DFE4B4,0x42554426,
    0x41CCDDB6,0x4146A3C6,0x40C28923,0x40408102
]

RECIP_TABLE_Q15 = [
    0x7F03,0x7D13,0x7B31,0x795E,0x7798,0x75E0,
    0x7434,0x7294,0x70FF,0x6F76,0x6DF6,0x6C82,
    0x6B16,0x69B5,0x685C,0x670C,0x65C4,0x6484,
    0x634C,0x621C,0x60F3,0x5FD0,0x5EB5,0x5DA0,
    0x5C91,0x5B88,0x5A85,0x5988,0x5890,0x579E,
    0x56B0,0x55C8,0x54E4,0x5405,0x532B,0x5255,
    0x5183,0x50B6,0x4FEC,0x4F26,0x4E64,0x4DA6,
    0x4CEC,0x4C34,0x4B81,0x4AD0,0x4A23,0x4978,
    0x48D1,0x482D,0x478C,0x46ED,0x4651,0x45B8,
    0x4521,0x448D,0x43FC,0x436C,0x42DF,0x4255,
    0x41CC,0x4146,0x40C2,0x4040
]

def sat32(v):
    if v > 0x07FFFFFFF:
        return 0x07FFFFFFF
    if v < -0x080000000:
        return -0x080000000
    return v

def sat16(v):
    if v > 0x07FFF:
        return 0x07FFF
    if v < -0x08000:
        return -0x08000
    return v

def trunc32(v):
    v = v & 0xFFFFFFFF
    if v >= 0x80000000:
        v = v - 0x100000000
    return v

def trunc16(v):
    v = v & 0xFFFF
    if v >= 0x8000:
        v = v - 0x10000
    return v

def toQ31(v):
    return sat32(int(round(v * 2**31)))

def toQ15(v):
    return sat16(int(round(v * 2**15)))

def clz32(v):
    v = int(v) & 0xFFFFFFFF
    return 32 - v.bit_length() if v else 32

def recipQ31(inVal):
    """Replication of arm_recip_q31. Returns (mantissa, postShift)."""
    if inVal > 0:
        signBits = clz32(inVal) - 1
    else:
        signBits = clz32((-inVal) & 0xFFFFFFFF) - 1
    inVal = trunc32(inVal << signBits)
    index = (inVal >> 24) & 0x3F
    out = RECIP_TABLE_Q31[index]
    for _ in range(0,2):
        tempVal = trunc32((inVal * out) >> 31)
        tempVal = 0x7FFFFFFF - tempVal
        out = sat32((out * tempVal) >> 30)
    return out, signBits + 1

def recipQ15(inVal):
    """Replication of arm_recip_q15. Returns (mantissa, postShift)."""
    if inVal > 0:
        signBits = clz32(inVal) - 17
    else:
        signBits = clz32((-inVal) & 0xFFFFFFFF) - 17
    inVal = trunc16(inVal << signBits)
    index = (inVal >> 8) & 0x3F
    out = RECIP_TABLE_Q15[index]
    for _ in range(0,2):
        tempVal = (inVal * out) >> 15
        tempVal = 0x7FFF - tempVal
        out = trunc16((out * tempVal) >> 14)
    return out, signBits + 1

def lmsRefF32(x,d,numTaps,blockSize,mu):
    state=[np.float32(0.0)]*(numTaps+blockSize-1)
    coefs=[np.float32(0.0)]*numTaps
    outs=[];errs=[]
    mu32=np.float32(mu)
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            state[curnt]=np.float32(x[i])
            curnt += 1
            acc=np.float32(0.0)
            for k in range(0,numTaps):
                acc=np.float32(acc + np.float32(state[px0+k]*coefs[k]))
            outs.append(acc)
            e=np.float32(np.float32(d[i]) - acc)
            errs.append(e)
            w=np.float32(np.float32(e)*mu32)
            for k in range(0,numTaps):
                coefs[k]=np.float32(coefs[k] + np.float32(w*state[px0+k]))
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def nlmsRefF32(x,d,numTaps,blockSize,mu):
    state=[np.float32(0.0)]*(numTaps+blockSize-1)
    coefs=[np.float32(0.0)]*numTaps
    outs=[];errs=[]
    mu32=np.float32(mu)
    eps=np.float32(1.1920928955078125e-07)
    energy=np.float32(0.0)
    x0=np.float32(0.0)
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            inn=np.float32(x[i])
            state[curnt]=inn
            curnt += 1
            energy=np.float32(energy - np.float32(x0*x0))
            energy=np.float32(energy + np.float32(inn*inn))
            acc=np.float32(0.0)
            for k in range(0,numTaps):
                acc=np.float32(acc + np.float32(state[px0+k]*coefs[k]))
            outs.append(acc)
            e=np.float32(np.float32(d[i]) - acc)
            errs.append(e)
            w=np.float32(np.float32(np.float32(e)*mu32) / np.float32(energy + eps))
            for k in range(0,numTaps):
                coefs[k]=np.float32(coefs[k] + np.float32(w*state[px0+k]))
            x0=state[px0]
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def lmsRefQ31(xq,dq,numTaps,blockSize,mu,postShift):
    lShift=31-postShift
    state=[0]*(numTaps+blockSize-1)
    coefs=[0]*numTaps
    outs=[];errs=[]
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            state[curnt]=xq[i]
            curnt += 1
            acc=0
            for k in range(0,numTaps):
                acc += state[px0+k]*coefs[k]
            out=trunc32(acc >> lShift)
            outs.append(out)
            e=trunc32(dq[i]-out)
            errs.append(e)
            alpha=trunc32((e*mu) >> 31)
            for k in range(0,numTaps):
                coef=(alpha*state[px0+k]) >> 32
                coefs[k]=sat32(coefs[k] + (coef << 1))
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def nlmsRefQ31(xq,dq,numTaps,blockSize,mu,postShift):
    lShift=31-postShift
    state=[0]*(numTaps+blockSize-1)
    coefs=[0]*numTaps
    outs=[];errs=[]
    energy=0
    x0=0
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            inn=xq[i]
            state[curnt]=inn
            curnt += 1
            # C: energy = (q31_t)(((energy<<32) - ((x0*x0)<<1)) >> 32);
            #     energy = ((((in*in)<<1) + (energy<<32)) >> 32);
            #     energy = clip_q63_to_q31(energy);
            # The first step subtracts ceil(x0^2 / 2^31) (not floor).
            energy=trunc32(((energy << 32) - ((x0*x0) << 1)) >> 32)
            energy=sat32((((inn*inn) << 1) + (energy << 32)) >> 32)
            acc=0
            for k in range(0,numTaps):
                acc += state[px0+k]*coefs[k]
            out=trunc32(acc >> lShift)
            outs.append(out)
            e=trunc32(dq[i]-out)
            errs.append(e)
            oneBy,rps=recipQ31(energy + DELTA_Q31)
            errorXmu=trunc32((e*mu) >> 31)
            w=sat32((errorXmu*oneBy) >> (31-rps))
            for k in range(0,numTaps):
                coef=(w*state[px0+k]) >> 32
                coefs[k]=sat32(coefs[k] + (coef << 1))
            x0=state[px0]
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def lmsRefQ15(xq,dq,numTaps,blockSize,mu,postShift):
    lShift=15-postShift
    state=[0]*(numTaps+blockSize-1)
    coefs=[0]*numTaps
    outs=[];errs=[]
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            state[curnt]=xq[i]
            curnt += 1
            acc=0
            for k in range(0,numTaps):
                acc += state[px0+k]*coefs[k]
            out=sat16(trunc32(acc >> lShift))
            outs.append(out)
            e=trunc16(dq[i]-out)
            errs.append(e)
            alpha=trunc16((e*mu) >> 15)
            for k in range(0,numTaps):
                coefs[k]=sat16(coefs[k] + ((alpha*state[px0+k]) >> 15))
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def nlmsRefQ15(xq,dq,numTaps,blockSize,mu,postShift):
    lShift=15-postShift
    state=[0]*(numTaps+blockSize-1)
    coefs=[0]*numTaps
    outs=[];errs=[]
    energy=0
    x0=0
    for c in range(0,2):
        curnt=numTaps-1
        px0=0
        for n in range(0,blockSize):
            i=c*blockSize+n
            inn=xq[i]
            state[curnt]=inn
            curnt += 1
            energy=sat16(trunc16(trunc16(energy - ((x0*x0) >> 15)) + ((inn*inn) >> 15)))
            acc=0
            for k in range(0,numTaps):
                acc += state[px0+k]*coefs[k]
            out=sat16(trunc32(acc >> lShift))
            outs.append(out)
            e=trunc16(dq[i]-out)
            errs.append(e)
            oneBy,rps=recipQ15(energy + DELTA_Q15)
            errorXmu=trunc16((e*mu) >> 15)
            w=sat16((errorXmu*oneBy) >> (15-rps))
            for k in range(0,numTaps):
                coefs[k]=sat16(coefs[k] + ((w*state[px0+k]) >> 15))
            x0=state[px0]
            px0 += 1
        state[0:numTaps-1]=state[blockSize:blockSize+numTaps-1]
    return outs,errs

def writeLMSTests(config,ext):
    """Generate input / reference signal / initial coefficients / configs
    and bit accurate LMS + NLMS references for the test suites."""

    maxBlk=max(LMS_BLOCKS)

    # Deterministic data : the references are bit accurate, the dataset
    # must be reproducible.
    np.random.seed(0)

    t=np.linspace(0,1,2*maxBlk)
    x=np.sin(2*np.pi*50*t)+np.random.randn(2*maxBlk)*0.08
    x=Tools.normalize(x)
    # Avoid any saturation in the fixed point versions
    x=x/30.0

    # Desired signal : output of a fixed system for the input x
    targetCoefs=np.array([0.5,-0.25,0.125,-0.0625])
    d=signal.lfilter(targetCoefs,[1.0],x)

    configs=[(b,taps) for b in LMS_BLOCKS for taps in LMS_NUMTAPS]

    coefsFlat=[]
    lmsOut=[];lmsErr=[];nlmsOut=[];nlmsErr=[];defs=[]

    if ext=="f32":
        xs=x.astype(np.float32)
        ds=d.astype(np.float32)
        mu=LMS_MU_F32
        for (b,taps) in configs:
            o,e=lmsRefF32(xs,ds,taps,b,mu)
            lmsOut += list(o)
            lmsErr += list(e)
            o,e=nlmsRefF32(xs,ds,taps,b,mu)
            nlmsOut += list(o)
            nlmsErr += list(e)
            coefsFlat += [0.0]*taps
            defs += [b,taps]
    elif ext=="q31":
        xq=np.array([toQ31(v) for v in x],dtype=np.int64)
        dq=np.array([toQ31(v) for v in d],dtype=np.int64)
        mu=LMS_MU_Q31
        ps=LMS_POSTSHIFT_Q31
        for (b,taps) in configs:
            o,e=lmsRefQ31(xq,dq,taps,b,mu,ps)
            lmsOut += list(o)
            lmsErr += list(e)
            o,e=nlmsRefQ31(xq,dq,taps,b,mu,ps)
            nlmsOut += list(o)
            nlmsErr += list(e)
            coefsFlat += [0]*taps
            defs += [b,taps]
    elif ext=="q15":
        xq=np.array([toQ15(v) for v in x],dtype=np.int64)
        dq=np.array([toQ15(v) for v in d],dtype=np.int64)
        mu=LMS_MU_Q15
        ps=LMS_POSTSHIFT_Q15
        for (b,taps) in configs:
            o,e=lmsRefQ15(xq,dq,taps,b,mu,ps)
            lmsOut += list(o)
            lmsErr += list(e)
            o,e=nlmsRefQ15(xq,dq,taps,b,mu,ps)
            nlmsOut += list(o)
            nlmsErr += list(e)
            coefsFlat += [0]*taps
            defs += [b,taps]
    else:
        return

    config.writeInput(1,x,"LmsInput")
    config.writeInput(1,d,"LmsRef")
    config.writeInput(1,coefsFlat,"LmsCoefs")
    config.writeInputS16(1,defs,"LmsConfigs")

    if ext=="f32":
        config.writeReference(1,np.array(lmsOut,dtype=np.float32),"LmsOut")
        config.writeReference(1,np.array(lmsErr,dtype=np.float32),"LmsErr")
        config.writeReference(1,np.array(nlmsOut,dtype=np.float32),"NlmsOut")
        config.writeReference(1,np.array(nlmsErr,dtype=np.float32),"NlmsErr")
    elif ext=="q31":
        config.writeReference(1,np.array(lmsOut,dtype=np.float64)/2.0**31,"LmsOut")
        config.writeReference(1,np.array(lmsErr,dtype=np.float64)/2.0**31,"LmsErr")
        config.writeReference(1,np.array(nlmsOut,dtype=np.float64)/2.0**31,"NlmsOut")
        config.writeReference(1,np.array(nlmsErr,dtype=np.float64)/2.0**31,"NlmsErr")
    elif ext=="q15":
        config.writeReference(1,np.array(lmsOut,dtype=np.float64)/2.0**15,"LmsOut")
        config.writeReference(1,np.array(lmsErr,dtype=np.float64)/2.0**15,"LmsErr")
        config.writeReference(1,np.array(nlmsOut,dtype=np.float64)/2.0**15,"NlmsOut")
        config.writeReference(1,np.array(nlmsErr,dtype=np.float64)/2.0**15,"NlmsErr")

    
def generatePatterns():
    PATTERNDIR = os.path.join("Patterns","DSP","Filtering","FIR","FIR")
    PARAMDIR = os.path.join("Parameters","DSP","Filtering","FIR","FIR")
    
    configf64=Tools.Config(PATTERNDIR,PARAMDIR,"f64")
    configf32=Tools.Config(PATTERNDIR,PARAMDIR,"f32")
    configf16=Tools.Config(PATTERNDIR,PARAMDIR,"f16")
    configq31=Tools.Config(PATTERNDIR,PARAMDIR,"q31")
    configq15=Tools.Config(PATTERNDIR,PARAMDIR,"q15")
    configq7=Tools.Config(PATTERNDIR,PARAMDIR,"q7")
    
    configf64.setOverwrite(False)
    configf32.setOverwrite(False)
    configf16.setOverwrite(False)
    configq31.setOverwrite(False)
    configq15.setOverwrite(False)
    configq7.setOverwrite(False)
    
    writeTests(configf64,Tools.F64)
    writeTests(configf32,0)
    writeTests(configf16,16)
    writeTests(configq31,31)
    writeTests(configq15,15)
    writeTests(configq7,7)

    writeLMSTests(configf32,"f32")
    writeLMSTests(configq31,"q31")
    writeLMSTests(configq15,"q15")


if __name__ == '__main__':
  generatePatterns()
