# Episode 1: Getting Started with ChipWhisperer-Lite on macOS

**Trace & Glitch** · [← All episodes](../README.md)

This guide sets up ChipWhisperer on an **Apple Silicon Mac** (M1/M2/M3/M4) for a **ChipWhisperer-Lite ARM (STM32F3 target)**. When you finish, you'll launch the Jupyter notebook [`01_Connect_and_Verify.ipynb`](01_Connect_and_Verify.ipynb), which checks the setup and connects to the board.

It follows the [official macOS guide](https://chipwhisperer.readthedocs.io/en/latest/mac-install.html), with fixes for the places where that guide is out of date.

## What you need

- A ChipWhisperer-Lite (this guide uses the ARM / STM32F3 version)
- A USB cable that carries **data**, not just power
- A Mac with Apple Silicon. Check it with `uname -m`, which should print `arm64`.

All commands below run in the macOS **Terminal**.

---

## Step 1: Install Homebrew

Homebrew is the package manager we use for everything else.

```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

On Apple Silicon, Homebrew lives in `/opt/homebrew`. Check it:

```bash
brew --prefix
```

Expected: `/opt/homebrew`

## Step 2: Install libusb

libusb lets Python talk to the ChipWhisperer over USB.

```bash
brew install libusb
```

Check that it's built for Apple Silicon:

```bash
file $(brew --prefix libusb)/lib/libusb-1.0.dylib
```

Expected: the output contains `arm64`.

## Step 3: Install Python with miniforge

> ⚠️ **The official Mac page says to use `pyenv` with Python 3.9.5. Don't follow that part.**
>
> 1. The docs' own Apple Silicon note says to use **conda miniforge**, so Python and libusb are both `arm64`.
> 2. **ChipWhisperer 7 requires Python 3.11 or newer.** With 3.9, the install fails.
>
> Also, `python3 --version` may show **3.9.6**. That's Apple's built-in Python (`/usr/bin/python3`). Don't install ChipWhisperer into it.

```bash
brew install --cask miniforge
conda init zsh
```

**Close Terminal and open a new window.** The prompt should now start with `(base)`.

Create a dedicated environment for ChipWhisperer:

```bash
conda create -n cw python=3.11
conda activate cw
python --version
```

Expected: `Python 3.11.x`

> Run `conda activate cw` every time you open a new Terminal to work with ChipWhisperer.

## Step 4: Install the ARM compiler

The STM32 target needs `arm-none-eabi-gcc` to build firmware.

```bash
brew install --cask gcc-arm-embedded
arm-none-eabi-gcc --version
```

The installer asks for your Mac password. That's normal.

> Using the XMEGA (AVR) target instead? Also run `brew tap osx-cross/avr` and `brew install avr-gcc`.

## Step 5: Clone the ChipWhisperer repository

```bash
cd ~/
git clone https://github.com/newaetech/chipwhisperer
cd chipwhisperer
git submodule update --init jupyter
```

The submodule command downloads the official tutorial notebooks.

> ⚠️ **Keep the repo in a path with no spaces.** For example, `~/chipwhisperer`, not `~/Documents/CW Labs/...`. Firmware builds use `make`, which often breaks on folder names with spaces.

## Step 6: Install ChipWhisperer

Run these from inside `~/chipwhisperer` with `(cw)` active:

```bash
conda activate cw
cd ~/chipwhisperer
python -m pip install -e .
python -m pip install -r jupyter/requirements.txt
```

> `-e` makes an *editable* install, so pip remembers where the repo is. **Don't move the repo folder after this step**, or `import chipwhisperer` stops working.

Quick check:

```bash
python -c "import chipwhisperer as cw; print(cw.__version__)"
```

Expected: a version number, such as `7.0.0`.

## Step 7: Launch the notebook

Get the notebook by cloning this repo (skip the clone if you already have it):

```bash
cd ~/
git clone https://github.com/mmi755/CWLabs.git
```

Plug in the ChipWhisperer-Lite, then open the notebook:

```bash
conda activate cw
cd ~/CWLabs/EP1
jupyter notebook 01_Connect_and_Verify.ipynb
```

Your browser opens the notebook. Continue there: it checks your setup, connects to the board and prints the scope settings.

> **Skip the Linux-only steps.** The official guide links to the Linux page for cloning and installing. Its `apt install`, `python3 -m venv`, udev rules and `chipwhisperer` group steps aren't needed on macOS.

---

## Troubleshooting the install

| Problem | Cause | Fix |
|---|---|---|
| `python3 --version` shows 3.9.6 | Apple's built-in Python | Use the conda `cw` environment (Step 3) |
| `requires a different Python: 3.9.x not in '>=3.11'` | Environment has Python 3.9 | `conda deactivate`, `conda env remove -n cw`, then redo Step 3 with `python=3.11` |
| `ModuleNotFoundError: No module named 'chipwhisperer'` | `cw` isn't active, or the repo was moved after `pip install -e .` | `conda activate cw`, then rerun Step 6 from `~/chipwhisperer` |
| `pathspec 'jupyer' did not match` | Typo | It's `jupyter`, with a **t** |
| `arm-none-eabi-gcc: command not found` | Terminal opened before the install | Open a new Terminal window |
| libusb shows `x86_64` instead of `arm64` | Intel Homebrew in `/usr/local` | Install Homebrew for Apple Silicon (`/opt/homebrew`) and reinstall libusb |
