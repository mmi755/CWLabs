# Episode 3: Fault Injection — Glitching Past a Check

**Trace & Glitch** · [← All episodes](../README.md)

Side-channel attacks *listen*; fault injection *pushes*. By briefly corrupting the clock at the right instant, we make the CPU skip or mangle an instruction. The target runs a loop that counts to 2500; a good glitch makes it return the **wrong** count — the same primitive that, in the wild, skips a secure-boot signature check or a password compare.

![Fault injection sweep](glitch_scatter.png)

*Red = the chip finished with a corrupted count (a fault). Grey = the chip crashed. The faults form a repeatable band at positive glitch widths (~+2 to +12) across the whole loop — that band is the exploitable region.*

Open [`03_Glitch_Fault_Injection.ipynb`](03_Glitch_Fault_Injection.ipynb) after building (or flashing) the firmware below.

## What you need

- Completed [Episode 1](../EP1/) setup (`conda activate cw`)
- ChipWhisperer-Lite ARM connected

## Firmware

Stock `simpleserial-glitch` target. It runs a nested loop (`for i<50: for j<50: cnt++`) to **2500** and returns the count under `'r'`.

Build it:

```bash
conda activate cw
cd ~/chipwhisperer/firmware/mcu/simpleserial-glitch
make PLATFORM=CWLITEARM SS_VER=SS_VER_2_1
cp simpleserial-glitch-CWLITEARM.hex ~/cw/EP3/
```

Or skip the build and flash the prebuilt `simpleserial-glitch-CWLITEARM.hex` included in this folder.

> The `'g'` command takes **no payload** (registered with length 0), and the board prints a boot banner on reset, so the notebook calls `target.flush()` before each run to clear stale bytes. Both are already handled in the notebook.

## Run the lab

```bash
conda activate cw
cd ~/cw/EP3
jupyter notebook 03_Glitch_Fault_Injection.ipynb
```

1. **Arm the glitch module** (clock mode, no extra wiring).
2. **One clean run** — confirms the board returns `('normal', 2500)`.
3. **Sweep the glitch space** — scans `ext_offset` (when the glitch lands) and `width`/`offset` (its shape), logging every outcome as normal / reset / success.
4. **Plot** — writes `glitch_scatter.png`; the red cluster is the exploitable region.

## How it works

A CPU is only reliable inside a voltage/clock envelope. Push it briefly outside — a clock edge too close to the previous one — and a single instruction misbehaves: a load returns garbage, a compare gives the wrong answer, a branch is skipped. Aimed right, that turns `if (signature_ok)` into `if (true)`.

There's rarely one magic setting, so you **search** and log every outcome:
- **ext_offset** — *when* the glitch lands (cycles after the trigger)
- **width / offset** — the glitch's shape within the cycle
- **repeat** — how many cycles to hit

### Reading the fault values

A corrupted loop count means the glitch changed the control flow. The clean result is always **2500** (50 × 50). The counters `i`, `j`, `cnt` live in CPU registers, and each loop step is a few instructions (increment, compare, branch); the glitch corrupts one of them, and *which* one decides the number you get:

- **Just above 2500 (e.g. 2505):** the glitch made a loop run a few **extra** times — for example an inner-loop comparison was corrupted so `j` ran to 55 instead of 50, adding 5 counts.
- **Below 2500 (e.g. 2305):** 2500 − 2305 = 195 ≈ 4 × 50. The glitch bumped the **outer** counter `i` forward, so about four whole inner loops (200 counts) were skipped.
- **Far below (e.g. 55):** ≈ one inner loop. The glitch broke the outer loop almost immediately, so the whole nested loop collapsed to a single pass.

The glitch has no idea which instruction it hits, which is why you see a *spread* of wrong values rather than one. The security point is not the number — it's that one cheap, precisely timed electrical disturbance made the CPU do something other than what the code says. On a real device, that same "skip or corrupt one instruction" is how an attacker skips `if (signature_valid)` at boot or `if (password_ok)` at login.

### Speed and noise tips (in the notebook)
- A crashed attempt makes the capture wait for a trigger that never comes, so set `scope.adc.timeout = 0.5` before the sweep — crashed tries then fail fast instead of waiting ~2s each.
- Skip `width == 0` / `offset == 0` (a zero-width glitch does nothing and spams reconfig warnings).
- To silence ChipWhisperer's per-attempt crash logging during a clean recording, lower its loggers to `CRITICAL`.

## Defenses (standards hook)

- **Redundant checks** — verify critical comparisons 2–3×; one glitch can't corrupt them all.
- **Random delays** — move the sensitive instruction in time so it can't be aimed at.
- **Voltage/clock/EM sensors** — detect the glitch and reset or wipe.
- **Control-flow integrity** — catch a skipped step after the fact.

NIST SP 800-193 secure-boot integrity and the EU Cyber Resilience Act both assume an attacker who will try exactly this.

## Scope & safety

Runs against ChipWhisperer's own training firmware on the training board — the *primitive* and the defenses that beat it, not an attack on any production device.
