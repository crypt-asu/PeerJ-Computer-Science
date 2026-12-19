# 3. write k16_cheb_sweep.py
import numpy as np, time
from scipy.fftpack import dct
from desilofhe import Engine

def chebyshev_coeffs_step(degree):
    n = degree + 1
    x = np.cos(np.pi * (np.arange(n) + 0.5) / n)
    y = np.where(x > 0, 1.0, 0.0)
    c = dct(y, type=2, norm='ortho'); c[0] /= np.sqrt(2); c *= np.sqrt(2.0 / n)
    return c

engine = Engine(use_bootstrap=True)
sk = engine.create_secret_key(); pk = engine.create_public_key(sk)
rk = engine.create_relinearization_key(sk); conj_key = engine.create_conjugation_key(sk)
lbk = engine.create_lossy_bootstrap_key(sk, stage_count=3)
print("slots", engine.slot_count, "max_level", engine.max_level)
coeffs = chebyshev_coeffs_step(15)
z = np.array([k/20.0 for k in range(-400, 401)])
arr = np.zeros(engine.slot_count); arr[:len(z)] = z
ct = engine.encrypt(arr, pk)
level = engine.max_level
ct = engine.multiply(ct, engine.encode(np.full(engine.slot_count, 1.0), level))   # stands in for w.x+b (level 25)
print("level after logit-stand-in:", ct.level)
ct = engine.multiply(ct, engine.encode(np.full(engine.slot_count, 1.0/20.0), ct.level))
print("level after /20:", ct.level, " max|z/20| =", float(np.max(np.abs(z)))/20)
assert float(np.max(np.abs(z)))/20 <= 1.0
t=time.time(); ct = engine.lossy_bootstrap(engine.intt(ct), rk, conj_key, lbk)
print("level after bootstrap:", ct.level, "time %.2f" % (time.time()-t))
ct = engine.evaluate_chebyshev_polynomial(engine.intt(ct), coeffs.tolist(), rk)
res = engine.decrypt(ct, sk)
print("SWEEP_BEGIN z fhe_val h_z")
for i, zz in enumerate(z):
    print(f"{zz:.2f} {float(np.real(res[i])):.6f} {1 if zz>0 else 0}")
print("SWEEP_END")
