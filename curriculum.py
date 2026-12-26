"""Train/dev-only 16–32 input compositional datapaths; no heldout generator in runner."""
from circuit import *
from functools import lru_cache
import random
TRAIN_IDS=tuple(range(61000,61128));DEV_IDS=tuple(range(62000,62032))
def task(seed,n=None):
    r=random.Random(seed);n=n or (16,24,32)[seed%3];v=[input_(i) for i in range(n)]
    outputs=[];carry=const(0);parity=const(0);control=v[0]
    for k in range(0,n,4):
        a,b,c,d=v[k:k+4]
        p=gate('xor',a,b);q=gate('xor',c,d)
        z=gate('xor',p,carry);carry=gate('or',gate('and',a,b),gate('and',p,carry))
        u=gate('xor',q,carry);carry=gate('or',gate('and',c,d),gate('and',q,carry))
        if (seed+k)%3==0:outputs.extend((z,u))
        elif(seed+k)%3==1:outputs.extend((gate('mux',control,z,gate('and',a,c)),gate('mux',control,u,gate('or',b,d))))
        else:outputs.extend((gate('xor',z,gate('and',a,c)),gate('xor',u,gate('and',b,d))))
        parity=gate('xor',parity,gate('xor',p,q))
    outputs.append(parity);outputs.append(carry)
    @lru_cache(None)
    def vary(x):
        if not children(x):return x
        y=gate(x[0],*(vary(c) for c in children(x)))
        if y[0]=='xor' and r.random()<.15:
            a,b=y[1:];return gate('or',gate('and',a,not_(b)),gate('and',not_(a),b))
        if y[0]=='and' and r.random()<.10:
            a,b=y[1:];return not_(gate('or',not_(a),not_(b)))
        return y
    return Circuit(n,tuple(vary(x) for x in outputs))
