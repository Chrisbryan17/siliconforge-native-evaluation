"""Exact ROBDD equivalence, fail closed on resource exhaustion; independent Python implementation."""
from functools import lru_cache
class BDD:
    def __init__(self,n,cap=250000):
        self.n=n;self.cap=cap;self.nodes=[(n,0,0),(n,1,1)];self.unique={}
    def mk(self,v,l,h):
        if l==h:return l
        k=(v,l,h)
        if k not in self.unique:
            if len(self.nodes)>=self.cap:raise RuntimeError("BDD resource limit: not certified")
            self.unique[k]=len(self.nodes);self.nodes.append(k)
        return self.unique[k]
    @lru_cache(None)
    def apply(self,op,a,b):
        if a>b:a,b=b,a
        if a<2 and b<2:
            return (a&b if op=='and' else a|b if op=='or' else a^b)
        if a==b:return 0 if op=='xor' else a
        av,al,ah=self.nodes[a];bv,bl,bh=self.nodes[b];v=min(av,bv)
        if av!=v:al=ah=a
        if bv!=v:bl=bh=b
        return self.mk(v,self.apply(op,al,bl),self.apply(op,ah,bh))
    @lru_cache(None)
    def expr(self,x):
        op=x[0]
        if op=='in':return self.mk(x[1],0,1)
        if op=='c':return x[1]
        y=[self.expr(a) for a in x[1:]]
        if op=='not':return self.apply('xor',y[0],1)
        if op=='mux':return self.apply('or',self.apply('and',y[0],y[1]),self.apply('and',self.apply('xor',y[0],1),y[2]))
        return self.apply(op,*y)
def equivalent(a,b,cap=250000):
    if a.n!=b.n or len(a.outputs)!=len(b.outputs):return False,0
    m=BDD(a.n,cap)
    try:return tuple(m.expr(x) for x in a.outputs)==tuple(m.expr(x) for x in b.outputs),len(m.nodes)
    finally:m.apply.cache_clear();m.expr.cache_clear()
