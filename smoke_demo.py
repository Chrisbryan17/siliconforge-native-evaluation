"""New release smoke; NOT the historical heldout bank or learned-model result."""
from curriculum import task
from fused import fused_episode
from core import CONTROLS
from circuit import Circuit,not_
from bdd import equivalent
import json
rows=[]
for seed in (901,902,903):
 s=task(seed,16)
 assert equivalent(s,s)[0]
 changed=Circuit(s.n,(not_(s.outputs[0]),)+s.outputs[1:]);assert not equivalent(s,changed)[0]
 for i,(name,_,_) in enumerate(CONTROLS):
  r=fused_episode(s,index=i,verify=True);assert len(r['steps'])==8 and 0<=r['evals']<=256 and r['gain']>=0
  rows.append({'fixture':seed,'control':name,'gain':r['gain'],'replayed_steps':len(r['steps'])})
print(json.dumps({'fixture_count':3,'control_count':len(CONTROLS),'episodes':len(rows),'exact_transition_replays':sum(r['replayed_steps'] for r in rows),'wrong_output_rejections':3,'scope':'new synthetic source-only smoke, not historical heldout or learned model'},indent=2))
