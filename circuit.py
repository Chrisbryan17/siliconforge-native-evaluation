"""General-purpose civilian combinational datapaths. Boolean expressions with structural DAG sharing."""
from dataclasses import dataclass
from functools import lru_cache
from itertools import combinations
import random
@dataclass(frozen=True)
class Circuit:
    n:int
    outputs:tuple
def input_(i):return ('in',i)
def const(v):return ('c',int(bool(v)))
def gate(op,*x):
    if op in ('and','or','xor'):x=tuple(sorted(x))
    return (op,*x)
def children(x):return x[1:] if x[0] not in ('in','c') else ()
def nodes(s):
    n=set()
    def visit(x):
        if x in n:return
        n.add(x)
        for y in children(x):visit(y)
    for x in s.outputs:visit(x)
    return n
@lru_cache(maxsize=65536)
def depth(x):
    return 0 if not children(x) else (2 if x[0]=='mux' else 1)+max(map(depth,children(x)))
def metrics(s):
    ns=nodes(s)
    # unit logical gate proxy; MUX costs 3 primitive Boolean gates,
    # modeled depth 2 independently from physical cell delays.
    a=sum(3 if x[0]=='mux' else 1 for x in ns if children(x))
    return a,max((depth(x) for x in s.outputs),default=0)
def objective(s,limit):a,d=metrics(s);return a+6*max(0,d-limit)
def not_(a):return gate('not',a)
def isnot(a,b):return a==not_(b) or b==not_(a)
@lru_cache(maxsize=65536)
def simplify(x):
    if not children(x):return x
    op=x[0];a=tuple(simplify(y) for y in children(x));x=gate(op,*a)
    if op=='not':
        y=a[0]
        if y[0]=='c':return const(not y[1])
        if y[0]=='not':return y[1]
        return x
    if op=='mux':
        s,t,f=a
        if t==f:return t
        if s[0]=='c':return t if s[1] else f
        if t==const(1) and f==const(0):return s
        if t==const(0) and f==const(1):return not_(s)
        return x
    a,b=a
    if a==b:return const(0) if op=='xor' else a
    if isnot(a,b):return const(op in ('or','xor'))
    if a[0]=='c' or b[0]=='c':
        c,z=(a,b) if a[0]=='c' else (b,a)
        if op=='and':return z if c[1] else c
        if op=='or':return c if c[1] else z
        if op=='xor':return simplify(not_(z)) if c[1] else z
    if op=='xor':
        for z,y in ((a,b),(b,a)):
            if z[0]=='xor' and y in z[1:]:return z[2] if z[1]==y else z[1]
    # absorption and common-factor reduction
    inner='or' if op=='and' else 'and'
    if op in ('and','or'):
        if a[0]==inner and b in a[1:]:return b
        if b[0]==inner and a in b[1:]:return a
    if op in ('or','xor') and a[0]==b[0]=='and' or op=='and' and a[0]==b[0]=='or':
        common=set(a[1:])&set(b[1:])
        if common:
            c=min(common);u=a[2] if a[1]==c else a[1];v=b[2] if b[1]==c else b[1]
            return simplify(gate(a[0],c,gate(op,u,v)))
    return x
def normalize(s):return Circuit(s.n,tuple(simplify(x) for x in s.outputs))
def truth_table(s):
    mask=(1<<(1<<s.n))-1
    ins=[sum(1<<k for k in range(1<<s.n) if k>>i&1) for i in range(s.n)]
    @lru_cache(None)
    def ev(x):
        op=x[0]
        if op=='in':return ins[x[1]]
        if op=='c':return mask if x[1] else 0
        y=[ev(z) for z in children(x)]
        if op=='not':return mask^y[0]
        if op=='and':return y[0]&y[1]
        if op=='or':return y[0]|y[1]
        if op=='xor':return y[0]^y[1]
        if op=='mux':return (y[0]&y[1])|((mask^y[0])&y[2])
        raise ValueError(op)
    return tuple(ev(x) for x in s.outputs)
def scalar_eval(s,k):
    def ev(x):
        match x:
            case ('in',i):return bool(k>>i&1)
            case ('c',v):return bool(v)
            case ('not',a):return not ev(a)
            case ('and',a,b):return ev(a) and ev(b)
            case ('or',a,b):return ev(a) or ev(b)
            case ('xor',a,b):return ev(a)!=ev(b)
            case ('mux',a,b,c):return ev(b) if ev(a) else ev(c)
            case _:raise ValueError(x)
    return tuple(ev(x) for x in s.outputs)
def benchmark(seed):
    r=random.Random(seed);width=r.choice([2,3,4]);n=2*width
    v=[input_(i) for i in range(n)];a,b=v[:width],v[width:];family=seed%4
    # fixed actual logic: ripple addition, magnitude comparison, bitwise selectable
    # mixing, and arithmetic-vs-Boolean ALU. Alternative formulas vary independently.
    carry=const(0);sums=[]
    for p,q in zip(a,b):
        z=gate('xor',p,q);sums.append(gate('xor',z,carry))
        if r.random()<.5:carry=gate('or',gate('and',p,q),gate('and',z,carry))
        else:carry=gate('or',gate('or',gate('and',p,q),gate('and',p,carry)),gate('and',q,carry))
    if family==0:outs=sums+[carry]
    elif family==1:
        less=const(0);eq=const(1)
        for p,q in zip(a,b):
            e=not_(gate('xor',p,q));less=gate('or',gate('and',not_(p),q),gate('and',e,less));eq=gate('and',eq,e)
        outs=[less,eq,not_(gate('or',less,eq))]
    elif family==2:
        sel=a[0];outs=[gate('mux',sel,gate('xor',p,q),gate('and',p,q)) for p,q in zip(a,b)]+[carry]
    else:
        sel=b[-1];outs=[gate('mux',sel,z,gate('or',p,q)) for z,p,q in zip(sums,a,b)]+[carry]
    # Inject equivalent nontrivial local alternatives, not a single inverse rule.
    def vary(x):
        if not children(x):return x
        y=gate(x[0],*(vary(c) for c in children(x)))
        op=y[0]
        if r.random()<.18 and op=='xor':
            p,q=y[1:];return gate('or',gate('and',p,not_(q)),gate('and',not_(p),q))
        if r.random()<.16 and op=='mux':
            p,q,z=y[1:];return gate('or',gate('and',p,q),gate('and',not_(p),z))
        if r.random()<.12 and op=='and':
            p,q=y[1:];return not_(gate('or',not_(p),not_(q)))
        return y
    return Circuit(n,tuple(vary(x) for x in outs))
