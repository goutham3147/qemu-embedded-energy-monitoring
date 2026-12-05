from pathlib import Path
import json
import suite

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]
ELF = HERE / "work" / "energy.elf"

if not ELF.is_file():
    raise SystemExit(f"Missing firmware ELF: {ELF}. Build it using README.txt instructions.")

g1 = suite.run_suite(str(ELF), 6000)
g2 = suite.run_suite(str(ELF), 6100)

print("deterministic:", g1 == g2,
      "timeouts:", sum(1 for v in g1.values() for x in v if x is None))

if g1 != g2:
    raise SystemExit("ERROR: Golden runs are not deterministic")

(HERE / "golden_reproduced.json").write_text(json.dumps(g1, indent=1))

for k, v in g1.items():
    print("==", k)
    for line, result in zip(suite.SEQS[k], v):
        print("  ", repr(line)[:30], "->", (result or "NONE")[:150])
