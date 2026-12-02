# Code Build - Release Binaries

This folder holds the release-mode build outputs (`.hex`, `.elf`, `.bin`, `.map`) for flashing to production boards, along with any associated upload scripts.

## Dependencies

| Tool | Purpose |
|------|---------|
| [STM32CubeProgrammer](https://www.st.com/en/development-tools/stm32cubeprog.html) | Recommended flashing tool (GUI + CLI) |
| ST-Link Utility | Alternative GUI flasher |
| STM32CubeIDE | Required to rebuild from source if binaries are not present |

## Building the release version

1. Open the project in STM32CubeIDE.
2. Switch to the **Release** build configuration:
   - Right-click project → **Build Configurations → Set Active → Release**.
3. Build with `Ctrl+B`.
4. Output files appear in the `Release/` subfolder of the project source directory.
5. Copy the `.hex` / `.elf` into this folder and commit with the release tag.

**Release vs Debug:** The Release configuration enables compiler optimisations (`-O2`) and strips debug symbols. The `printf` output to USART1 remains active in Release unless explicitly removed.

## Board preparation before upload

No special preparation is required before flashing. The STM32H523RET internal flash is erased automatically by the programmer during the upload step.

> **Note:** The waveform LUT (`S2200LUT`) is stored in a dedicated flash sector (`.userFlash`). If flashing only the main application without a full-chip erase, the waveform sector is preserved. A full-chip erase will remove the waveform; the firmware will reload it from the embedded default on next boot.

## Flashing instructions

### Via ST-Link (SWD) - recommended

1. Connect ST-Link to the PROGRAMMING / DEBUG header:
   - SWCLK → PA14
   - SWDIO → PA13
   - 3.3 V and GND
2. **STM32CubeProgrammer (GUI):**
   - Connect via ST-LINK.
   - Open the `.hex` file.
   - Click **Program & Verify**.
3. **STM32CubeProgrammer (CLI):**
   ```
   STM32_Programmer_CLI -c port=SWD -w firmware.hex -v -rst
   ```

### Via USB-C (UART bootloader)

1. Hold **BOOT0** button, then press and release **RESET** to enter the STM32 UART bootloader.
2. In STM32CubeProgrammer, select **UART** interface and choose the COM port (CP2102N, 115200 baud).
3. Open the `.hex` and click **Program**.
4. Press **RESET** to exit bootloader and start the firmware.
