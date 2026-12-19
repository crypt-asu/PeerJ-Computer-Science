# 3. write k14_degree_scale.py
# K14: Chebyshev derecesi ve olcek faktoru icin hesaplanmis kanit (duz metin + gercek sifreli seviye tuketimi)
import sys; pass
import numpy as np, importlib.util
src=open('py_serial5.py',encoding='utf8').read().split('def run_bootstrapped_fhe')[0]
ns={}; exec(src,ns)
chebyshev_coeffs_step=ns['chebyshev_coeffs_step']; ev=ns['eval_chebyshev_plaintext']
from sklearn.datasets import load_iris
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LogisticRegression
from sklearn.preprocessing import StandardScaler
iris=load_iris(); X,y=iris.data,(iris.target==0).astype(int)
Xs=StandardScaler().fit_transform(X)
Xtr,Xte,ytr,yte=train_test_split(Xs,y,test_size=0.2,random_state=42)
clf=LogisticRegression(random_state=42).fit(Xtr,ytr)
w,b=clf.coef_[0],clf.intercept_[0]
zall=Xs@w+b; zte=Xte@w+b
print("sklearn LogisticRegression, test_size=0.2, random_state=42")
print("tum 150 ornek: min z=%.4f max z=%.4f max|z|=%.4f min|z|=%.4f"%(zall.min(),zall.max(),abs(zall).max(),abs(zall).min()))
print("30 test ornegi: min z=%.4f max z=%.4f max|z|=%.4f min|z|=%.4f"%(zte.min(),zte.max(),abs(zte).max(),abs(zte).min()))
print("5 ilk test ornegi (makaledeki): max|z|=%.4f"%abs(zte[:5]).max())
print("\nOLCEK s icin bootstrap girdisi max|z|/s (tum 150 ornek) ve 30 test:")
for s in [8,10,12,16,20,24,32]:
    print("  s=%2d: 150 ornek max|z/s|=%.4f  30 test max|z/s|=%.4f  <=1: %s"%(s,abs(zall).max()/s,abs(zte).max()/s,abs(zall).max()/s<=1))
print("\nDERECE d ve OLCEK s icin duz metin polinomu, 150 ornek: yanlis sinif sayisi (yuvarla+kirp), p(z/s) ile 1[z>0] farki")
print(" d   s   yanlis  max|p-0.5| marj(min over samples of |p-0.5|)  p(0)")
for d in [3,5,7,9,11,15,19,23,31]:
    c=chebyshev_coeffs_step(d)
    for s in [10,20,40]:
        p=ev(c,zall/s); cls=np.clip(np.round(p),0,1).astype(int); ref=(zall>0).astype(int)
        print("%2d %3d  %3d    %.6f              %.6f   %.6f"%(d,s,(cls!=ref).sum(),abs(p-ref).max(),abs(p-0.5).min(),float(ev(c,np.array([0.0]))[0])))
print("\nDuz metin grid taramasi: z in [-20,20], 0.05 adim; yanlis sinif (esik 0.5: p>0.5) s=20")
zz=np.arange(-20,20.0001,0.05)
for d in [7,11,15,19,23]:
    c=chebyshev_coeffs_step(d); p=ev(c,zz/20); bad=zz[((p>0.5).astype(int)!=(zz>0).astype(int))]
    print(" d=%2d: %d yanlis nokta (801 nokta); ilk/son: %s"%(d,len(bad),(bad.min(),bad.max()) if len(bad) else None))
# gercek sifreli seviye tuketimi
from desilofhe import Engine
e=Engine(use_bootstrap=True); sk=e.create_secret_key(); pk=e.create_public_key(sk); rk=e.create_relinearization_key(sk)
print("\nGercek sifreli seviye tuketimi (desilofhe 1.13.0, evaluate_chebyshev_polynomial); max_level=%d"%e.max_level)
for d in [7,11,15,19,23,31]:
    c=chebyshev_coeffs_step(d)
    ct=e.encrypt(np.array([0.1]),pk,level=13) if False else e.encrypt(np.array([0.1]),pk)
    ct=e.intt(ct)
    try:
        out=e.evaluate_chebyshev_polynomial(ct,c.tolist(),rk)
        print(" d=%2d: giris seviye %d -> cikis seviye %d (tuketilen %d)"%(d,ct.level,out.level,ct.level-out.level))
    except Exception as ex: print(" d=%2d: hata %r"%(d,ex))
