# GLKSequoia.kext (Phase 1: UHD 600 Read-Only Hardware Probe)

Custom macOS `x86_64` IOKit kernel extension targeting **Intel UHD Graphics 600 (Gemini Lake Refresh, Gen9LP)** on the **HP Slim Desktop S01-aD0xxx (Board 8648)**.

## Target Hardware Profile
- **PCI ID:** `8086:3185` (Rev `0x06`), **Subsystem:** `103C:8648` (HP 8648)
- **Location:** `PCI 00:02.0` (`PciRoot(0x0)/Pci(0x2,0x0)`)
- **BAR0 (`GTTMMADR`):** `0xA0000000 - 0xA0FFFFFF` (16 MB)
- **BAR2 (`GMADR`):** `0x90000000 - 0x9FFFFFFF` (256 MB)

## What Phase 1 Does
- Matches `IOPCIDevice` `0x31858086` and verifies HP `8648` subsystem & rev `0x06`.
- Maps BAR0 (`GTTMMADR`) and performs a **strictly read-only** dump of:
  - `GGC` (`0x50`) decoded into DVMT stolen RAM (MB) and GTT size (MB)
  - `BDSM` (`0x5C`) stolen memory physical base & `ASLS` (`0xFC`) OpRegion/VBT address
  - `CDCLK_CTL` (`0x46000`), `BXT_DE_PLL_ENABLE` (`0x46070`), `BXT_DE_PLL_CTL` (`0x6D000`)
  - Port PLLs (`0x46074/78/7C`) and DDI Buffer Controls (`0x64000/100/200`) for Ports A/B/C
  - Active Pipes A/B/C (`PIPECONF`, `PIPESRC`, `TRANS_DDI_FUNC_CTL`, and Primary Plane 1 `CTL`/`STRIDE`/`SIZE`/`SURF`)
- Publishes all values to IORegistry (`GLK-*` properties) and kernel log without modifying any display registers (safe alongside `-igfxvesa`).

## Build via GitHub Actions (from Windows)
1. Create a new GitHub repository (public or private) and upload the contents of this folder (preserving `.github/workflows/build.yml`).
2. Open the **Actions** tab, click the **Build GLKSequoia.kext (x86_64)** workflow run, and download the **`GLKSequoia-kext-x86_64`** artifact ZIP.

## Build Locally on macOS Sequoia
```bash
make all && make verify
```

## Inspect Output on macOS Sequoia
Once `GLKSequoia.kext` is added to `EFI/OC/Kexts/` and registered in `config.plist` (`Kernel -> Add` after `WhateverGreen.kext`):
```bash
ioreg -l -w0 | grep -A 35 "GLKSequoia"
log show --predicate 'eventMessage CONTAINS "GLKSequoia"' --last 10m
```
