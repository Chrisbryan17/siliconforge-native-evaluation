import os
os.environ['OPENBLAS_NUM_THREADS']='1';os.environ['OMP_NUM_THREADS']='1'
import ctypes as C,hashlib,time,math
from pathlib import Path
import numpy as np
from circuit import children,objective
from verify_trace import decode
from bdd import equivalent
HERE=Path(__file__).resolve().parent
L=C.CDLL(str(HERE/'libsilicon.so'));I=C.POINTER(C.c_int);F=C.POINTER(C.c_float)
L.native_region_step.argtypes=[I,C.c_int,I,C.c_int,C.c_int,C.c_int,C.c_int,C.c_int,I,C.c_int,I,I];L.native_region_step.restype=C.c_int
L.native_metrics.argtypes=[I,C.c_int,I,C.c_int,I];L.native_metrics.restype=C.c_int
L.native_residual_features.argtypes=[I,C.c_int,I,C.c_int,C.c_int,C.c_int,C.c_int,I,I,F];L.native_residual_features.restype=C.c_int
L.native_residual_choose.argtypes=[F,C.c_int,I,C.c_int,I,F,I,I,F,C.c_float,F];L.native_residual_choose.restype=C.c_int
ops={'in':0,'c':1,'not':2,'and':3,'or':4,'xor':5,'mux':6}
def ptr(x,t=I):return x.ctypes.data_as(t)
def encode(s):
 seen={};rows=[]
 def f(x):
  if x in seen:return seen[x]
  op=ops[x[0]];a=[f(z) for z in children(x)] if op>=2 else [x[1]]
  i=len(rows);rows.append([op]+a+[-1]*(3-len(a)));seen[x]=i;return i
 o=[f(x) for x in s.outputs];return np.asarray(rows,np.int32),np.asarray(o,np.int32)
def cost(n,a,o):
 r=np.zeros(2,np.int32);assert L.native_metrics(ptr(a),len(a),ptr(o),len(o),ptr(r))==0
 return int(r[0])+6*max(0,int(r[1])-n-1)
def step(n,a,o,region,budget=32):
 r=np.empty((4096,4),np.int32);oo=np.empty(len(o),np.int32);e=C.c_int()
 k=L.native_region_step(ptr(a),len(a),ptr(o),len(o),n,region,0,budget,ptr(r),len(r),ptr(oo),C.byref(e));assert k>0 and 0<=e.value<=budget
 return r[:k].copy(),oo,e.value
def features(n,a,o,j,initial,visits,gains):
 r=np.zeros((len(o),24),np.float32)
 assert L.native_residual_features(ptr(a),len(a),ptr(o),len(o),n,j,initial,ptr(visits),ptr(gains),ptr(r,F))==0
 return r
def digest(a,o):return hashlib.sha256(a.tobytes()+o.tobytes()).hexdigest()
def chooser(f,model,gate):
 roots,idx,th,left,right,val=model;s=C.c_float()
 r=L.native_residual_choose(ptr(f,F),len(f),ptr(roots),len(roots),ptr(idx),ptr(th,F),ptr(left),ptr(right),ptr(val,F),float(gate),C.byref(s));assert -1<=r<len(f)
 return r,float(s.value)
def hand_region(f,kind):
 # Exact cheap features; no hypothetical candidate evaluation.
 area=f[:,7];depth=f[:,8];share=f[:,9];exclusive=f[:,10];frac=f[:,11];xo=f[:,15];mux=f[:,16];vis=f[:,18];gain=f[:,19]
 if kind=='priority':v=10*area+2*depth+.2*share-vis
 elif kind=='mid':v=-np.abs(frac-.45)+.15*depth+.15*exclusive-.10*vis
 elif kind=='density':v=2*exclusive+xo+.5*mux+.5*share-.4*vis+.2*gain
 elif kind=='ucb':v=gain/np.maximum(.125,vis)+.5/np.sqrt(vis+.125)+.2*area
 else:raise ValueError(kind)
 return int(np.argmax(v))
# Name, hand method, schedule; all local overrides or global.
CONTROLS=[('global','priority','none'),('local_priority_all','priority','all'),('local_mid_all','mid','all'),
 ('local_priority_first1','priority','first1'),('local_priority_first2','priority','first2'),('local_priority_first3','priority','first3'),('local_priority_first4','priority','first4'),
 ('local_mid_first2','mid','first2'),('local_mid_first3','mid','first3'),('local_density_first2','density','first2'),('local_density_first3','density','first3'),
 ('wide_priority_first2','priority','wide2'),('wide_priority_first3','priority','wide3'),('wide_mid_first2','mid','wide2'),('wide_density_first3','density','wide3'),
 ('global_first2_then_priority','priority','after2'),('adaptive_local_ucb','ucb','all')]
def control_choice(n,a,o,j,initial,visits,gains,index):
 name,kind,sched=CONTROLS[index]
 local=(sched=='all' or sched.startswith('first') and j<int(sched[-1]) or sched.startswith('wide') and n>16 and j<int(sched[-1]) or sched=='after2' and j>=2)
 if not local:return -1
 return hand_region(features(n,a,o,j,initial,visits,gains),kind)
def episode(s,index=None,model=None,gate=0,verify=True):
 a,o=encode(s);n=s.n;visits=np.zeros(len(o),np.int32);gains=np.zeros(len(o),np.int32);initial=cost(n,a,o);current=initial
 rows=[];st=time.process_time_ns()
 for j in range(8):
  if index is not None:r=control_choice(n,a,o,j,initial,visits,gains,index);score=None
  else:r,score=chooser(features(n,a,o,j,initial,visits,gains),model,gate)
  aa,oo,e=step(n,a,o,r);after=cost(n,aa,oo);assert after<=current
  if r>=0:visits[r]+=1;gains[r]+=current-after
  rows.append({'region':r,'evals':e,'before':current,'after':after,'digest':digest(aa,oo),'predicted_advantage':score});a,o=aa,oo;current=after
 elapsed=(time.process_time_ns()-st)*1e-9
 if verify:
  # Separate deterministic raw replay and independent BDD after every action;
  # outside timing for all competitors.
  a2,o2=encode(s);bddmax=0
  for row in rows:
   a2,o2,e=step(n,a2,o2,row['region']);assert e==row['evals'] and digest(a2,o2)==row['digest'] and cost(n,a2,o2)==row['after']
   eq,bdd=equivalent(s,decode(n,a2,o2));assert eq;bddmax=max(bddmax,bdd)
 else:bddmax=None
 return {'gain':initial-current,'initial':initial,'final':current,'cpu_seconds':elapsed,'evals':sum(r['evals'] for r in rows),'steps':rows,'max_bdd_nodes':bddmax}
