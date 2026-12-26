# SiliconForge — independent Boolean circuit optimization evaluation
Native C++ compositional circuit rewrite engine, 17 resource-matched fixed optimization controls, and Python ROBDD equivalence verification at every step. The original research evaluated a compact offline teacher-distilled decision-tree policy that chooses when to override a global rewrite with a local output-cone action; the native fused decision/rewrite path is included.

## Verified historical result (December 26, 2026)
Two frozen compact policies, two unseen structural banks: all four preregistered paired gates passed, **3.90–5.61% improvement in logical circuit cost reduction** versus the strongest development-selected fixed control, positive paired 95% intervals, and lower median measured native CPU time in all four comparisons. All 1,824 heldout control/policy episodes and 14,592 transitions passed independent raw graph/ROBDD/arithmetic replay. The strongest retrospective fixed controls were also beaten in mean improvement. This is teacher-distilled offline learning, **not a PufferLib PPO win**, not GPU acceleration, not physical timing/power/area, and not external state of the art. Train and test banks were from the same compositional Boolean family. The sealed experiment, learned weights, and historical test-bank seeds remain private; these aggregate results are not represented as independently reproducible from the source-only release alone. Generic formal verification work does not constitute Lean proofs of all wide-circuit heldout traces.

## Runnable source evaluation on new fixtures
Requirements: Linux, C++17 compiler, Python 3.11+, NumPy. From the repository:

```sh
g++ -O3 -std=c++17 -shared -fPIC native_core.cpp -o libsilicon.so
python smoke_demo.py
```

The demo runs all 17 fixed controls on three new synthetic fixtures, compares raw deterministic replay and exact BDD equivalence at every step, and demonstrates rejection of a changed Boolean output. `fused.py` provides the actual tree inference ABI and control path; model checkpoints are not released. The source-only demonstration does not retrain or benchmark the private model. Source-available evaluation-only, not OSI open source; see LICENSE and NOTICE.md.
