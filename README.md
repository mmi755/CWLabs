# CWLabs

**Trace & Glitch**: *Breaking embedded hardware to build it stronger*

Hands-on hardware security labs with the **ChipWhisperer-Lite**: power analysis, glitching and side-channel attacks on a real STM32 target. Each episode has a guide, a Jupyter notebook and a video walkthrough.

## Setup used in these labs

| | |
|---|---|
| Capture board | ChipWhisperer-Lite ARM (`CWLITEARM`) |
| Target | STM32F3 |
| Computer | Apple Silicon Mac (macOS) |
| Software | ChipWhisperer 7.0.0, Python 3.11 (conda miniforge) |

## Episodes

| # | Episode | What you'll do | Video |
|---|---|---|---|
| 1 | [Getting Started](EP1/) | Install ChipWhisperer on macOS, connect to the board, update the firmware and print the scope settings | https://youtu.be/Ij8EnCYkK0c |
| 2 | [Breaking AES-128 (CPA)](EP2/) | Recover a full AES-128 key from power traces with Correlation Power Analysis | Coming soon |
| 3 | [Fault Injection](EP3/) | Clock-glitch a running loop to corrupt it, and map the exploitable glitch settings | Coming soon |
| 4 | [Post-Quantum ML-KEM SCA](EP4/) | Prove a post-quantum ML-KEM-512 implementation leaks, using a TVLA t-test | Coming soon |

*New episodes are added as they're published.*

## How to use this repo

1. **Start with [Episode 1](EP1/).** It sets up everything the later episodes need.
2. Each episode folder has:
   - `README.md`: what the episode covers, the firmware to build, and how the attack works
   - a numbered notebook (`.ipynb`): the steps to run in Jupyter
3. Before opening any notebook, activate the environment from Episode 1:

   ```bash
   conda activate cw
   ```

## Repository structure

```
CWLabs/
├── README.md       ← you are here
├── EP1/            ← Getting Started
│   ├── README.md
│   └── 01_Connect_and_Verify.ipynb
├── EP2/            ← Breaking AES-128 (CPA)
│   ├── README.md
│   └── 02_CPA_AES.ipynb
├── EP3/            ← Fault Injection
│   ├── README.md
│   └── 03_Glitch_Fault_Injection.ipynb
└── EP4/            ← Post-Quantum ML-KEM SCA
    ├── README.md
    ├── 04_MLKEM_TVLA.ipynb
    └── firmware/   ← SimpleSerial ML-KEM wrapper + Makefile
```

## Credits

These labs build on the official [ChipWhisperer](https://github.com/newaetech/chipwhisperer) project and [documentation](https://chipwhisperer.readthedocs.io/) by NewAE Technology.
