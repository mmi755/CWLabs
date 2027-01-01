# Episode 4: Side-Channel Analysis of Post-Quantum ML-KEM

**Trace & Glitch** · [← All episodes](../README.md)

The post-quantum standards (FIPS 203 **ML-KEM**, driven by CNSA 2.0) fix the *math* against quantum attack — but a naive implementation on a microcontroller still leaks through power. This episode proves it on your own board using **TVLA** (Test Vector Leakage Assessment): a fixed-vs-random Welch t-test. A peak **|t| > 4.5** is the standard evidence that the device leaks secret-dependent information.

Open [`04_MLKEM_TVLA.ipynb`](04_MLKEM_TVLA.ipynb) after building the firmware below.

## What you need

- Completed [Episode 1](../EP1/) setup (`conda activate cw`)
- ChipWhisperer-Lite ARM connected
- The `arm-none-eabi-gcc` toolchain from Episode 1

## Firmware — the one episode with a custom build

ML-KEM isn't a stock SimpleSerial target, so this folder ships the wrapper that makes it one: [`firmware/simpleserial-mlkem.c`](firmware/) and [`firmware/Makefile`](firmware/). You add an ML-KEM-512 implementation and SHA-3, then build.

The recommended implementation is **PQClean's `ml-kem-512` clean** build — it's portable C and compiles straight into the ChipWhisperer firmware tree (no M4 assembly to wire up).

All sources go in **one flat folder** — ChipWhisperer's build doesn't create object sub-directories, so sources in subfolders (`mlkem512/…`) fail to compile. Keep everything directly in `simpleserial-mlkem/`.

### 1. Make the firmware folder

```bash
cd ~/chipwhisperer/firmware/mcu
mkdir -p simpleserial-mlkem
cp ~/cw/EP4/firmware/simpleserial-mlkem.c ~/cw/EP4/firmware/Makefile simpleserial-mlkem/
```

### 2. Drop in the crypto sources (PQClean, flat)

```bash
git clone https://github.com/PQClean/PQClean
cp ~/PQClean/crypto_kem/ml-kem-512/clean/*.c ~/PQClean/crypto_kem/ml-kem-512/clean/*.h \
   ~/chipwhisperer/firmware/mcu/simpleserial-mlkem/
cp ~/PQClean/common/*.h ~/PQClean/common/fips202.c \
   ~/chipwhisperer/firmware/mcu/simpleserial-mlkem/
```

> Copy **all** `common/*.h` (ML-KEM's `verify.c` needs `compat.h`, plus `fips202.h` and `randombytes.h`) and `fips202.c`. Do **not** copy `randombytes.c` — the wrapper defines a deterministic `PQCLEAN_randombytes()` so the on-device key stays fixed (that's what makes the TVLA "fixed" set truly fixed).

### 3. Build and copy the hex

```bash
conda activate cw
cd ~/chipwhisperer/firmware/mcu/simpleserial-mlkem
make PLATFORM=CWLITEARM SS_VER=SS_VER_2_1
cp simpleserial-mlkem-CWLITEARM.hex ~/cw/EP4/
```

> Builds cleanly on CWLITEARM with PQClean `ml-kem-512` clean (≈14 KB ROM, ≈5 KB RAM). Current PQClean namespaces its RNG hook as `PQCLEAN_randombytes`, which the wrapper already defines; if a different version wants a different symbol, the linker names it — rename the wrapper's function to match. Advanced/faster: pqm4's M4-optimized `ml-kem-512` — comment out the two `#define`s in the wrapper and add its `.S` assembly to the Makefile.

### Protocol (host ↔ firmware)

The 768-byte ciphertext is bigger than one SimpleSerial v2 frame, so the notebook loads it in chunks:

- `z` — reset the ciphertext write offset
- `c` (×6, 128 bytes each) — append the ciphertext
- `d` — decapsulate under the on-device `sk`, with the trigger around `crypto_kem_dec`

## Run the lab

```bash
conda activate cw
cd ~/cw/EP4
jupyter notebook 04_MLKEM_TVLA.ipynb
```

Captures interleaved fixed/random decapsulations → runs the Welch t-test → plots the t-trace to `mlkem_tvla.png`.

> **Capture window.** ML-KEM decapsulation is long — far more than 24,000 samples. The notebook grabs a window at the start. If no leakage shows, move the window (`scope.adc.offset`) toward the polynomial multiplication / message-decode, raise `N_PAIRS`, or use a faster build so more of the operation fits.

## How TVLA works

Prove a device leaks **without** recovering the key. Compare two trace sets — **fixed** (same ciphertext repeated) and **random** — decapsulated under the same secret key. If power were data-independent the sets would be statistically identical. Welch's t-test at each sample measures the gap; where `|t|` crosses **4.5**, the trace is carrying secret-dependent information. Interleaving fixed and random captures stops slow drift from faking a difference.

## What this proves — and what it doesn't

- **Proves:** quantum-safe math is not quantum-safe silicon. The unprotected port leaks; masking and shuffling are needed.
- **Doesn't do here:** full key recovery — that's the published CPA / chosen-ciphertext work, a natural follow-up episode. See Thales eprint 2024/2051 and the Cortex-M4 Kyber CPA work (MDPI *Cryptography* 2025), both on ChipWhisperer-Lite.

**Standards tie-in:** the bridge between the hardware-hacking and standards playlists — the post-quantum transition is an *implementation* problem (CNSA 2.0 / FIPS 203 say *use* ML-KEM; they don't make a naive port constant-power).
