import numpy as np,ctypes as C,time,hashlib
from core import *
L.native_fused_step.argtypes=[I,C.c_int,I,C.c_int,C.c_int,C.c_int,C.c_int,I,I,C.c_int,I,C.c_int,I,F,I,I,F,C.c_float,I,C.c_int,I,I,I,I,F];L.native_fused_step.restype=C.c_int
def load_model(seed):
 z=np.load(HERE/f'policy_{seed}.npz');return tuple(z[k] for k in ('roots','idx','threshold','left','right','value'))
def fused_episode(s,index=None,model=None,verify=True,feature_check=None):
 src,o=encode(s);n=s.n;no=len(o)
 # Ping-pong preallocated graph/output buffers; same for every arm.
 a=np.empty((4096,4),np.int32);b=np.empty_like(a);a[:len(src)]=src;count=len(src)
 oa=o.copy();ob=np.empty_like(oa)
 visits=np.zeros(no,np.int32);gains=np.zeros(no,np.int32);initial=cost(n,a[:count],oa);current=initial
 if model is None:roots=idx=th=left=right=val=None;nt=0
 else:roots,idx,th,left,right,val=model;nt=len(roots)
 pp=lambda x,t=I:None if x is None else ptr(x,t)
 rows=[];ev=C.c_int();chosen=C.c_int();final=C.c_int();pred=C.c_float();st=time.process_time_ns()
 for j in range(8):
  if feature_check is not None:feature_check(n,a[:count],oa,j,initial,visits,gains)
  k=L.native_fused_step(ptr(a),count,ptr(oa),no,n,j,initial,ptr(visits),ptr(gains),index if index is not None else -1,
    pp(roots),nt,pp(idx),pp(th,F),pp(left),pp(right),pp(val,F),0.0,ptr(b),len(b),ptr(ob),C.byref(ev),C.byref(chosen),C.byref(final),C.byref(pred))
  assert 0<k<=4096 and 0<=ev.value<=32 and final.value<=current and -1<=chosen.value<no
  r=chosen.value
  if r>=0:visits[r]+=1;gains[r]+=current-final.value
  rows.append({'region':r,'evals':ev.value,'before':current,'after':final.value,'digest':digest(b[:k],ob),'predicted_advantage':None if index is not None else pred.value})
  a,b=b,a;oa,ob=ob,oa;count=k;current=final.value
 elapsed=(time.process_time_ns()-st)*1e-9
 if verify:
  a2,o2=encode(s);bddmax=0
  for row in rows:
   a2,o2,e=step(n,a2,o2,row['region']);assert e==row['evals'] and digest(a2,o2)==row['digest'] and cost(n,a2,o2)==row['after']
   eq,bdd=equivalent(s,decode(n,a2,o2));assert eq;bddmax=max(bddmax,bdd)
 else:bddmax=None
 return {'gain':initial-current,'initial':initial,'final':current,'cpu_seconds':elapsed,'evals':sum(r['evals'] for r in rows),'steps':rows,'max_bdd_nodes':bddmax}
