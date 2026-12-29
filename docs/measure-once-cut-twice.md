# Measure once, cut twice

**Rule:** Never judge a size change from a single build. Record a baseline of every environment before touching code, re-measure all environments after, and decide on the per-environment delta table — never on the total alone.

## Why

1. **The total hides regressions.** A −500 total can hide a +200 regression in one environment. Only the per-env table shows who pays and who wins.
2. **The compiler redistributes, it does not just shrink.** A change in one handler changes the register allocation of the whole translation unit, so unrelated environments can grow or shrink. Only a full re-measure makes that visible.
3. **A baseline does not stay valid.** For the same reason, a baseline from another commit is invalid. Record a new baseline at the start of every session, and again when other commits change the code.

## How

1. **Baseline once per session**, before the first edit: build every environment and record the size table. Save it in `/tmp/baseline_<session>.txt`. For the AVR repo:

   ```
   cd ../RISC-V-emulator-AVR && pio run
   python3 - <<'EOF' > /tmp/baseline_<session>.txt
   import glob
   total = 0
   for f in sorted(glob.glob('hex/*.hex')):
       # Sum the Intel HEX data records: flash bytes actually used.
       size = sum(int(l[1:3], 16) for l in open(f) if l[7:9] == '00')
       name = f.split('/')[-1][:-4]
       print(f'{size:8d}  {name}'); total += size
   print(f'TOTAL {total}')
   EOF
   ```

2. **One candidate at a time.** Implement, rebuild all environments, diff against the baseline per environment and in total. Save the delta table in `/tmp/candidateN_<name>.txt`.
3. **Accept only with zero regressions** in the decision set. Environments that are debug-only or not representative (e.g. ACT_DISASM) are still measured but excluded from the decision — record their delta anyway, with the reason for exclusion.

   Exception: environments with Sv32 may grow when a change makes address translation much faster. Record the delta and the speed gain.
4. **Trust numbers only after inspecting the assembly.** Check the `.lss` of a representative plain and a debug environment: is the shared body emitted once, and is there only one dispatch chain? A size gain from badly shaped code (e.g. duplicated loads inside switch cases) can disappear with the next compiler update.
5. **Revert on regression.** A candidate that regresses any decision-set environment is reverted. Save the delta table as the record of why.

## Pitfalls

- **Moved code is not growth.** After the first function that moves, all `.lss` addresses differ between builds. Compare on landmarks (string literals, call sites), not on addresses.
- **Debug environments exaggerate the effect.** A funnel that saves 100 bytes in plain environments can cost 1000 bytes in a disassembly build, because `main()` has too few free registers there. That is acceptable only when the environment is explicitly out of the decision set.
- **Measure the same thing.** Same parser, same environment set, same build flags — a baseline from a different configuration is not a baseline.
