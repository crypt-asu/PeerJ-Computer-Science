# 3. write analyse_K16.py
import math
def load(f):
    return [(float(l.split()[0]),float(l.split()[1]),int(l.split()[2])) for l in open(f) if len(l.split())==3 and l[0] in "-0123456789"]
L=load("log_cpp_K16_lutsweep.txt"); P=load("log_python_K16_chebsweep.txt")
print("== LUT (C++, n=8192) ==", "grid points:",len(L),"range",L[0][0],L[-1][0],"step 0.05")
bad=[z for z,v,h in L if (v>0.5)!=bool(h)]
print("mismatches vs H (rule >0.5):",len(bad))
neg=[z for z in bad if z<0]; pos=[z for z in bad if z>0]; zero=[z for z in bad if z==0]
print(" negative z:",min(z for z in neg if z>-1),"to",max(z for z in neg if z>-1)," | negative z<-16:",min(neg),"to",max(z for z in neg if z<-1))
print(" z=0 mismatch:",bool(zero)," | positive z:",min(pos),"to",max(pos))
good=[z for z,v,h in L if (v>0.5)==bool(h)]
print("correct on grid: negative",min(z for z in good if z<0),"to",max(z for z in good if z<0),"; positive",min(z for z in good if z>0),"to",max(z for z in good if z>0))
print("max distance of any LUT output from {0,1}:",max(abs(v-round(v)) for z,v,h in L))
dev=[z for z,v,h in L if abs(v-(1.0 if (math.floor(z+0.5+1e-9)%32)<16 else 0.0))>1e-3]
print("points where output != f(round-half-up(z) mod 32):",dev)
print("== Chebyshev (Python, n=65536) ==","grid points:",len(P),"range",P[0][0],P[-1][0],"step 0.05")
print("mismatches rule round+clamp:",sum(1 for z,v,h in P if max(0,min(1,round(v)))!=h))
print("mismatches rule >0.5:",sum(1 for z,v,h in P if (v>0.5)!=bool(h)))
print("min value %.6f max value %.6f"%(min(v for z,v,h in P),max(v for z,v,h in P)))
print("value at z=0.00: %.6f"%[v for z,v,h in P if z==0][0])
print("value at z=-0.05: %.6f ; z=0.05: %.6f"%([v for z,v,h in P if z==-0.05][0],[v for z,v,h in P if z==0.05][0]))
