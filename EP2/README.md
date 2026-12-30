# Episode 2: Breaking AES-128 with Correlation Power Analysis

**Trace & Glitch** · [← All episodes](../README.md)

AES-128 has 2¹²⁸ keys — brute force is hopeless. This attack never touches the math. It watches the **power the chip draws** while it encrypts and reads the key out of tiny, data-dependent wobbles in that power. On the ChipWhisperer-Lite it takes seconds. That gap — a strong algorithm on a leaky implementation — is the whole episode.

Open [`02_CPA_AES.ipynb`](02_CPA_AES.ipynb) after building the firmware below.

## What you need

- Completed [Episode 1](../EP1/) setup (`conda activate cw`)
- ChipWhisperer-Lite ARM connected
- The `arm-none-eabi-gcc` toolchain from Episode 1

## Build the firmware

Stock `simpleserial-aes` (TINYAES128C) — an unprotected reference AES. That's deliberate: it leaks cleanly, so the attack lands in a few thousand traces.

```bash
conda activate cw
cd ~/chipwhisperer/firmware/mcu/simpleserial-aes
make PLATFORM=CWLITEARM CRYPTO_TARGET=TINYAES128C SS_VER=SS_VER_2_1
cp simpleserial-aes-CWLITEARM.hex ~/cw/EP2/
```

> The notebook flashes the `.hex` for you with `cw.program_target` — just copy it into this folder.

## Run the lab

```bash
conda activate cw
cd ~/cw/EP2
jupyter notebook 02_CPA_AES.ipynb
```

Run the cells top to bottom: load model → connect/flash → capture ~2,500 traces → CPA → recovered key.

---

## How the attack works (in detail)

### 1. Why a chip leaks its secrets
A microcontroller is millions of transistors. Every time a bit flips 0→1 or 1→0, it charges or discharges a microscopic capacitance and pulls a small spike of current. So the instantaneous power depends on **the data being processed** — roughly, on how many bits are set at that moment. The ChipWhisperer's job is to measure that current precisely, synchronised to the encryption via a trigger line the firmware raises.

### 2. Where in AES we strike
AES's first round does, for each plaintext byte:

1. **AddRoundKey:** `x = plaintext ⊕ key`
2. **SubBytes:** `y = SBOX[x]` → `y = SBOX[plaintext ⊕ key]`

We target that S-box output `y`. Three reasons:

- It happens **early** in the computation, so it's easy to locate in the trace.
- It depends on **exactly one plaintext byte and one key byte** — nothing else.
- The S-box is strongly **non-linear**. A wrong key guess produces a wildly different predicted output, so the correct guess separates sharply from the wrong ones. A linear operation (plain XOR) would not give that clean separation — this is *why* we model the S-box output and not the XOR.

### 3. Divide and conquer — why it's fast
Because each S-box output depends on just one key byte, the 16 key bytes can be attacked **independently**. Instead of 2¹²⁸ possibilities, the work is 16 bytes × 256 guesses = **4,096** cheap tests. This decomposition is the heart of the attack.

### 4. The leakage model (Hamming weight)
For a key-byte guess `kg` and a known plaintext byte `p`, we predict the leakage as:

```
HW( SBOX[p ⊕ kg] )
```

`HW` = Hamming weight = number of 1-bits in the byte. The model assumes the power when the chip stores that S-box output rises with the number of set bits. It does not need to be exact — only **correlated** with reality.

### 5. Correlation picks the winner
This is the core of the CPA cell:

1. Capture ~2,500 traces, each = (random plaintext → power curve). The key is fixed on the device and **unknown to the attack**.
2. For one key byte, loop over all 256 guesses. For each guess, compute predicted `HW` for all 2,500 plaintexts — one prediction column.
3. **Pearson-correlate** that column against the measured power at **every time sample**:
   - Wrong guess → predictions are noise → correlation ≈ 0 everywhere.
   - Right guess → predictions match the physical leakage → a sharp correlation **spike** at the instant the S-box output is handled.
4. The guess with the highest `|correlation|` anywhere in the trace is the recovered byte.

Repeat for all 16 bytes → full key. You never needed to know *when* the S-box runs — scanning every sample finds the moment for you.

### Reading the output
Each byte prints:
- **`r`** — peak correlation of the winning guess. Higher = cleaner leak (~0.3–0.8 on this unprotected firmware).
- **`margin`** — gap between the best and second-best guess = confidence. A thin margin means that byte is shaky; capture more traces.

The final cell loads the device's real key **only to grade the attack** and prints `FULL KEY RECOVERED` when all 16 match.

### Note on the capture fix
This notebook reads each wave with `scope.get_last_trace()`. Older ChipWhisperer returned a `Trace` namedtuple with a `.wave` field; newer versions return a `TraceContainer` that has no `.wave`, which raises `AttributeError`. `get_last_trace()` returns the raw numpy samples on every version.

## The lesson (standards hook)

The attack works because power is **data-dependent at a predictable time**. Defenses break that: *masking* (random shares so the S-box output never sits plainly on the rail), *hiding/shuffling* (randomise processing order so no sample lines up), and constant-power logic. This is the physical threat behind FIPS 140-3 physical-security levels and the integrity expectations in NIST SP 800-193.
