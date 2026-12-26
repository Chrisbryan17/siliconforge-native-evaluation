"""Fail-closed independent replay of dev-only PufferEnv trace; BDD not sampled."""
from pathlib import Path
from collections import Counter
import json
from curriculum import task,DEV_IDS
from circuit import metrics,objective,nodes,children,Circuit,gate,input_,const
from bdd import equivalent
import numpy as np
def decode(n,a,o):
    rows=[];names={2:'not',3:'and',4:'or',5:'xor',6:'mux'}
    for op,x,y,z in a:
        if op==0:v=input_(int(x))
        elif op==1:v=const(int(x))
        elif op==2:v=gate(names[int(op)],rows[int(x)])
        elif op==6:v=gate(names[int(op)],rows[int(x)],rows[int(y)],rows[int(z)])
        else:v=gate(names[int(op)],rows[int(x)],rows[int(y)])
        rows.append(v)
    return Circuit(n,tuple(rows[int(i)] for i in o))

def defer(s,visits):
    ns=nodes(s);occ=Counter(s.outputs)
    for x in ns:occ.update(children(x))
    z=[]
    for i,x in enumerate(s.outputs):
        sub=nodes(Circuit(s.n,(x,)));a,d=metrics(Circuit(s.n,(x,)));sh=sum(occ[y]>1 for y in sub)
        z.append(10*a+20*max(0,d-s.n-1)+2*sh-10*visits[i])
    return max(range(len(z)),key=lambda i:z[i])
def verify_file(path):
    lines=Path(path).read_text().splitlines();seed,n,no,initial,split=map(int,lines[0].split())
    assert split==1 and seed in DEV_IDS
    s=task(seed);orig=s;assert (n,no)==(s.n,len(s.outputs)) and initial==objective(s,n+1)
    assert len(lines)==1+8*3
    visits=[0]*no;evtotal=0;maxbdd=0;trace=[]
    for j in range(8):
        raw,region,cut,ev,prev,current,count=map(int,lines[1+3*j].split())
        assert 0<=raw<=37 and 0<=ev<=32 and 0<count<=4096
        expect=(defer(s,visits),0) if raw==0 else (-1,0) if raw==37 else ((raw-1)//2,(raw-1)%2)
        assert (region,cut)==expect and (-1<=region<no)
        assert prev==objective(s,n+1)
        a=np.array(list(map(int,lines[2+3*j].split())),np.int32).reshape(count,4);o=np.array(list(map(int,lines[3+3*j].split())),np.int32);assert len(o)==no
        # Validate topological structure before decoding; no unbounded malformed graph.
        for k,(op,x,y,z) in enumerate(a):
            assert 0<=op<=6
            if op==0:assert 0<=x<n
            elif op==1:assert x in (0,1)
            else:
                assert 0<=x<k
                if op>=3:assert 0<=y<k
                if op==6:assert 0<=z<k
        assert np.all((o>=0)&(o<count))
        t=decode(n,a,o);eq,bdd=equivalent(orig,t);assert eq,('wrong logic',seed,j)
        assert current==objective(t,n+1) and current<=prev
        if region>=0:visits[region]+=1
        maxbdd=max(maxbdd,bdd);evtotal+=ev;trace.append({'raw':raw,'region':region,'cut':cut,'evals':ev,'before':prev,'after':current,'bdd_nodes':bdd});s=t
    return {'seed':seed,'n':n,'steps':8,'initial':initial,'final':objective(s,n+1),'gain':initial-objective(s,n+1),'evals':evtotal,'max_bdd_nodes':maxbdd,'trace':trace}
if __name__=='__main__':
    import sys
    p=Path(sys.argv[1]);rows=[verify_file(f) for f in sorted(p.glob('*.txt'))]
    assert len({r['seed'] for r in rows})==len(rows)
    print(json.dumps(rows,indent=2))
