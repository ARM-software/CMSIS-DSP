import os.path
import re
import numpy as np
import itertools
import Tools


# Those patterns are used for tests and benchmarks.
# For tests, there is the need to add tests for saturation

NBSAMPLES = 256

# PID gains used by the C tests and by the Python reference below.
# They must be kept identical.
KP = 0.3
KI = 0.02
KD = 0.1

# Rotation angle used by Park / Inverse Park tests : theta = 27 degrees
SIN_VAL_F32 = 0.4539905
COS_VAL_F32 = 0.8910065
SIN_VAL_Q31 = 0x3a1c5c56
COS_VAL_Q31 = 0x720c8074

# SinCos input angle : 0.1 degree (f32) and 18 degrees encoded in 1.32 (q31)
THETA_F32 = 0.1
THETA_Q31 = 0x0ccccccd

# ---------------------------------------------------------------------
# Fixed point helpers (replicating the CMSIS-DSP fixed point semantics)
# ---------------------------------------------------------------------

def sat32(v):
    if v > 0x07FFFFFFF:
        return 0x07FFFFFFF
    if v < -0x080000000:
        return -0x080000000
    return v

def qadd32(a,b):
    return sat32(a + b)

def qsub32(a,b):
    return sat32(a - b)

def sat16(v):
    if v > 0x07FFF:
        return 0x07FFF
    if v < -0x08000:
        return -0x08000
    return v

def trunc32(v):
    """Truncate to a signed 32 bit value (as the (q31_t) casts do)."""
    v = v & 0xFFFFFFFF
    if v >= 0x80000000:
        v = v - 0x100000000
    return v

def toQ31(v):
    r = int(round(v * 2**31))
    return sat32(r)

def toQ15(v):
    r = int(round(v * 2**15))
    return sat16(r)

def q31Mul31(a,b):
    """(q63_t)(a*b) >> 31 truncated to q31."""
    return trunc32((a * b) >> 31)

def q31Mul30(a,b):
    """(q63_t)(a*b) >> 30 truncated to q31."""
    return trunc32((a * b) >> 30)

# ---------------------------------------------------------------------
# Floating point references (same operations as the C code)
# ---------------------------------------------------------------------

def refPIDF32(samples):
    nb = len(samples)
    Kp = np.float32(KP)
    Ki = np.float32(KI)
    Kd = np.float32(KD)
    A0 = np.float32(np.float32(Kp + Ki) + Kd)
    A1 = np.float32(-Kp - np.float32(np.float32(2.0) * Kd))
    A2 = Kd
    out = np.zeros(nb, dtype=np.float32)
    s0 = np.float32(0.0)
    s1 = np.float32(0.0)
    s2 = np.float32(0.0)
    for i in range(0, nb):
        x = np.float32(samples[i])
        y = np.float32(A0 * x)
        y = np.float32(y + A1 * s0)
        y = np.float32(y + A2 * s1)
        y = np.float32(y + s2)
        s1 = s0
        s0 = x
        s2 = y
        out[i] = y
    return out

def refClarkeF32(samples):
    nb = len(samples) // 2
    out = np.zeros(2 * nb, dtype=np.float32)
    for i in range(0, nb):
        ia = np.float32(samples[2 * i])
        ib = np.float32(samples[2 * i + 1])
        out[2 * i] = ia
        out[2 * i + 1] = np.float32(np.float32(np.float32(0.57735026919) * ia) +
                                     np.float32(np.float32(1.15470053838) * ib))
    return out

def refInvClarkeF32(samples):
    nb = len(samples) // 2
    out = np.zeros(2 * nb, dtype=np.float32)
    for i in range(0, nb):
        ia = np.float32(samples[2 * i])
        ib = np.float32(samples[2 * i + 1])
        out[2 * i] = ia
        out[2 * i + 1] = np.float32(np.float32(np.float32(-0.5) * ia) +
                                     np.float32(np.float32(0.8660254039) * ib))
    return out

def refParkF32(samples):
    nb = len(samples) // 2
    sinV = np.float32(SIN_VAL_F32)
    cosV = np.float32(COS_VAL_F32)
    out = np.zeros(2 * nb, dtype=np.float32)
    for i in range(0, nb):
        ia = np.float32(samples[2 * i])
        ib = np.float32(samples[2 * i + 1])
        out[2 * i] = np.float32(np.float32(ia * cosV) + np.float32(ib * sinV))
        out[2 * i + 1] = np.float32(np.float32(-ia * sinV) + np.float32(ib * cosV))
    return out

def refInvParkF32(samples):
    nb = len(samples) // 2
    sinV = np.float32(SIN_VAL_F32)
    cosV = np.float32(COS_VAL_F32)
    out = np.zeros(2 * nb, dtype=np.float32)
    for i in range(0, nb):
        ia = np.float32(samples[2 * i])
        ib = np.float32(samples[2 * i + 1])
        out[2 * i] = np.float32(np.float32(ia * cosV) - np.float32(ib * sinV))
        out[2 * i + 1] = np.float32(np.float32(ia * sinV) + np.float32(ib * cosV))
    return out

def refSinCosF32(nb):
    s = np.float32(np.sin(np.deg2rad(THETA_F32)))
    c = np.float32(np.cos(np.deg2rad(THETA_F32)))
    out = np.zeros(2 * nb, dtype=np.float32)
    for i in range(0, nb):
        out[2 * i] = s
        out[2 * i + 1] = c
    return out

# ---------------------------------------------------------------------
# Q31 references (bit accurate replication of the C fixed point code)
# ---------------------------------------------------------------------

def refPIDQ31(xs):
    nb = len(xs)
    Kp = toQ31(KP)
    Ki = toQ31(KI)
    Kd = toQ31(KD)
    A0 = qadd32(qadd32(Kp, Ki), Kd)
    A1 = -qadd32(qadd32(Kd, Kd), Kp)
    A2 = Kd
    out = np.zeros(nb, dtype=np.int64)
    s0 = 0
    s1 = 0
    s2 = 0
    for i in range(0, nb):
        x = int(xs[i])
        acc = A0 * x + A1 * s0 + A2 * s1
        y = trunc32(trunc32(acc >> 31) + s2)
        s1 = s0
        s0 = x
        s2 = y
        out[i] = y
    return out

def refClarkeQ31(xs):
    nb = len(xs) // 2
    out = np.zeros(2 * nb, dtype=np.int64)
    for i in range(0, nb):
        ia = int(xs[2 * i])
        ib = int(xs[2 * i + 1])
        p1 = q31Mul30(ia, 0x24F34E8B)
        p2 = q31Mul30(ib, 0x49E69D16)
        out[2 * i] = ia
        out[2 * i + 1] = qadd32(p1, p2)
    return out

def refInvClarkeQ31(xs):
    nb = len(xs) // 2
    out = np.zeros(2 * nb, dtype=np.int64)
    for i in range(0, nb):
        ia = int(xs[2 * i])
        ib = int(xs[2 * i + 1])
        p1 = q31Mul31(ia, 0x40000000)
        p2 = q31Mul31(ib, 0x6ED9EBA1)
        out[2 * i] = ia
        out[2 * i + 1] = qsub32(p2, p1)
    return out

def refParkQ31(xs):
    nb = len(xs) // 2
    out = np.zeros(2 * nb, dtype=np.int64)
    for i in range(0, nb):
        ia = int(xs[2 * i])
        ib = int(xs[2 * i + 1])
        p1 = q31Mul31(ia, COS_VAL_Q31)
        p2 = q31Mul31(ib, SIN_VAL_Q31)
        p3 = q31Mul31(ia, SIN_VAL_Q31)
        p4 = q31Mul31(ib, COS_VAL_Q31)
        out[2 * i] = qadd32(p1, p2)
        out[2 * i + 1] = qsub32(p4, p3)
    return out

def refInvParkQ31(xs):
    nb = len(xs) // 2
    out = np.zeros(2 * nb, dtype=np.int64)
    for i in range(0, nb):
        ia = int(xs[2 * i])
        ib = int(xs[2 * i + 1])
        p1 = q31Mul31(ia, COS_VAL_Q31)
        p2 = q31Mul31(ib, SIN_VAL_Q31)
        p3 = q31Mul31(ia, SIN_VAL_Q31)
        p4 = q31Mul31(ib, COS_VAL_Q31)
        out[2 * i] = qsub32(p1, p2)
        out[2 * i + 1] = qadd32(p4, p3)
    return out

CONTROLLER_Q31_SHIFT = 23

def loadSinTableQ31():
    """Parse sinTable_q31 from the canonical arm_common_tables.c."""
    tableFile = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))),
                             '..', 'Source', 'CommonTables', 'arm_common_tables.c')
    s = open(tableFile, encoding='utf-8').read()
    i = s.find('sinTable_q31[')
    i = s.find('{', i)
    j = s.find('};', i)
    seg = re.sub(r'/\*.*?\*/', '', s[i + 1:j], flags=re.S)
    vals = []
    for t in seg.split(','):
        t = t.strip().rstrip('L').rstrip()
        if not t:
            continue
        t = re.sub(r'^\(q31_t\)', '', t)
        if t.startswith('0x') or t.startswith('0X'):
            v = int(t, 16)
            v = v - (1 << 32) if v >= 0x80000000 else v
        else:
            v = int(t)
        vals.append(v)
    if len(vals) != 513:
        raise RuntimeError('sinTable_q31 parsing failed (got %d entries)' % len(vals))
    return vals

SIN_TABLE_Q31 = loadSinTableQ31()

def sinCosQ31Ref(theta):
    """Bit accurate replication of the official scalar arm_sin_cos_q31
    (q63 accumulator cubic interpolation through sinTable_q31).
    Used as reference so that the test measures the deviation of
    optimized variants (e.g. MVE) from the scalar implementation."""
    indexS = (theta & 0xFFFFFFFF) >> CONTROLLER_Q31_SHIFT
    indexC = (indexS + 128) & 0x1ff
    fract = trunc32(trunc32(theta - trunc32(indexS << CONTROLLER_Q31_SHIFT)) << 8)

    f1 = SIN_TABLE_Q31[indexC]
    f2 = SIN_TABLE_Q31[indexC + 1]
    d1 = -SIN_TABLE_Q31[indexS]
    d2 = -SIN_TABLE_Q31[indexS + 1]
    Dn = 0x1921FB5
    Df = f2 - f1
    temp = Dn * (d1 + d2)
    temp = temp - (Df << 32)
    temp = fract * (temp >> 31)
    temp = temp + ((3 * Df << 31) - (d2 + (d1 << 1)) * Dn)
    temp = fract * (temp >> 31)
    temp = temp + d1 * Dn
    temp = fract * (temp >> 31)
    cosV = sat32((temp >> 31) + f1)

    f1 = SIN_TABLE_Q31[indexS]
    f2 = SIN_TABLE_Q31[indexS + 1]
    d1 = SIN_TABLE_Q31[indexC]
    d2 = SIN_TABLE_Q31[indexC + 1]
    Df = f2 - f1
    temp = Dn * (d1 + d2)
    temp = temp - (Df << 32)
    temp = fract * (temp >> 31)
    temp = temp + ((3 * Df << 31) - (d2 + (d1 << 1)) * Dn)
    temp = fract * (temp >> 31)
    temp = temp + d1 * Dn
    temp = fract * (temp >> 31)
    sinV = sat32((temp >> 31) + f1)
    return sinV, cosV

# Theta values (q31) used by the Q31 sin/cos test : domain boundaries,
# the angle with the worst measured MVE-vs-scalar deviation and a spread
# of table slots / fractions across the whole range.
SINCOS_ANGLES_Q31 = [
    0x80000000, 0xC0000000, 0x00000000, 0x40000000, 0x7FFFFFFF,
    0x0ccccccd,
    0x0FEC0000,
] + [(k << 23) | (27 << 18) for k in
     (0, 1, 17, 25, 31, 37, 49, 63, 64, 90, 127, 128, 191, 255, 256, 383, 384, 448, 511)] \
  + [(k << 23) | (7 << 18) for k in (0, 31, 127, 255, 383, 511)]

def refSinCosQ31(nb):
    angs = (SINCOS_ANGLES_Q31 * ((nb + len(SINCOS_ANGLES_Q31) - 1) // len(SINCOS_ANGLES_Q31)))[:nb]
    out = np.zeros(2 * nb, dtype=np.int64)
    for i, th in enumerate(angs):
        s, c = sinCosQ31Ref(int(th))
        out[2 * i] = s
        out[2 * i + 1] = c
    return out

# ---------------------------------------------------------------------
# Q15 references (bit accurate replication of the C fixed point code)
# ---------------------------------------------------------------------

def refPIDQ15(xs):
    nb = len(xs)
    Kp = toQ15(KP)
    Ki = toQ15(KI)
    Kd = toQ15(KD)
    A0 = sat16(sat16(Kp + Ki) + Kd)
    A1 = -sat16(sat16(Kd + Kd) + Kp)
    A2 = Kd
    out = np.zeros(nb, dtype=np.int64)
    s0 = 0
    s1 = 0
    s2 = 0
    for i in range(0, nb):
        x = int(xs[i])
        acc = A0 * x + A1 * s0 + A2 * s1 + (s2 << 15)
        y = sat16(acc >> 15)
        s1 = s0
        s0 = x
        s2 = y
        out[i] = y
    return out


def writeTests(config):
    """Benchmark patterns : one input vector of NBSAMPLES samples."""
    NBSAMPLES=256

    samples=np.random.randn(NBSAMPLES)
    samples = Tools.normalize(samples)
    config.writeInput(1, samples,"Samples")


def writeTestsRef(config,ext):
    """Test patterns : input vector of 2*NBSAMPLES samples + references.

    The input vector is used as interleaved (Ia, Ib) pairs for the
    Clarke / Park transforms and as a plain stream for the PID.
    References are computed with the same arithmetic as the CMSIS-DSP
    implementation so that the C tests can be checked with a tight
    tolerance.
    """
    samples = np.random.randn(2 * NBSAMPLES)
    samples = Tools.normalize(samples)

    config.writeInput(1, samples, "Samples")

    if ext == "f32":
        xs = samples.astype(np.float32)
        config.writeReference(1, refPIDF32(xs[0:NBSAMPLES]), "RefPID")
        config.writeReference(1, refClarkeF32(xs), "RefClarke")
        config.writeReference(1, refInvClarkeF32(xs), "RefInvClarke")
        config.writeReference(1, refParkF32(xs), "RefPark")
        config.writeReference(1, refInvParkF32(xs), "RefInvPark")
        config.writeReference(1, refSinCosF32(NBSAMPLES), "RefSinCos")
    elif ext == "q31":
        xs = np.array([toQ31(v) for v in samples], dtype=np.int64)
        config.writeReference(1, refPIDQ31(xs[0:NBSAMPLES]) / 2.0**31, "RefPID")
        config.writeReference(1, refClarkeQ31(xs) / 2.0**31, "RefClarke")
        config.writeReference(1, refInvClarkeQ31(xs) / 2.0**31, "RefInvClarke")
        config.writeReference(1, refParkQ31(xs) / 2.0**31, "RefPark")
        config.writeReference(1, refInvParkQ31(xs) / 2.0**31, "RefInvPark")
        config.writeReference(1, refSinCosQ31(NBSAMPLES) / 2.0**31, "RefSinCos")
        sinCosTheta = (SINCOS_ANGLES_Q31 * (NBSAMPLES // len(SINCOS_ANGLES_Q31)))
        # Theta values are signed q31 : convert with sign extension so that
        # the quantization of writeInput reproduces them bit accurately.
        sinCosThetaSigned = [v - (1 << 32) if v >= 0x80000000 else v for v in sinCosTheta]
        config.writeInput(1, np.array(sinCosThetaSigned, dtype=np.float64) / 2.0**31, "SinCosInput")
    elif ext == "q15":
        xs = np.array([toQ15(v) for v in samples], dtype=np.int64)
        config.writeReference(1, refPIDQ15(xs[0:NBSAMPLES]) / 2.0**15, "RefPID")


def generatePatterns():
    # Benchmark patterns (kept as is, not overwritten when already present)
    PATTERNDIR = os.path.join("Patterns","DSP","Controller","Controller")
    PARAMDIR = os.path.join("Parameters","DSP","Controller","Controller")
    
    configf32=Tools.Config(PATTERNDIR,PARAMDIR,"f32")
    configf16=Tools.Config(PATTERNDIR,PARAMDIR,"f16")
    configq31=Tools.Config(PATTERNDIR,PARAMDIR,"q31")
    configq15=Tools.Config(PATTERNDIR,PARAMDIR,"q15")

    configf32.setOverwrite(False)
    configf16.setOverwrite(False)
    configq31.setOverwrite(False)
    configq15.setOverwrite(False)
    
    writeTests(configf32)
    writeTests(configf16)
    writeTests(configq31)
    writeTests(configq15)

    # Test patterns (separate folders : ControllerTestsF32 / Q31 / Q15)
    PATTERNDIR = os.path.join("Patterns","DSP","Controller","ControllerTests")
    PARAMDIR = os.path.join("Parameters","DSP","Controller","ControllerTests")

    configtf32=Tools.Config(PATTERNDIR,PARAMDIR,"f32")
    configtq31=Tools.Config(PATTERNDIR,PARAMDIR,"q31")
    configtq15=Tools.Config(PATTERNDIR,PARAMDIR,"q15")

    writeTestsRef(configtf32,"f32")
    writeTestsRef(configtq31,"q31")
    writeTestsRef(configtq15,"q15")

if __name__ == '__main__':
  generatePatterns()


