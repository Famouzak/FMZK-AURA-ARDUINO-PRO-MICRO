# FMZK-AURA — Arduino Pro Micro Firmware

Firmware for the custom DIY 5V Addressable RGB (ARGB) hub powering [**FMZK-AURA**](https://github.com/Famouzak/FMZK-AURA). Built on the **Arduino Pro Micro (`ATmega32U4`, 5V/16MHz)** using **FastLED** and the **Adalight** serial protocol over USB (`115200` baud).

---

## Behind the Scenes: Hardware & Firmware Architecture

<img width="4080" height="2296" alt="fmzk-aura" src="https://github.com/user-attachments/assets/7c358c4d-8d5d-4a48-8349-8d634b5fc1e2" />
<img width="2971" height="1672" alt="promicro" src="https://github.com/user-attachments/assets/ace5b5da-e9df-4932-a300-9cc7b812cdb6" />

### 1. Hardware & Pinout Mapping
The controller drives two independent `WS2812B` (`GRB` color order) data channels mapped into a single contiguous `36`-LED memory buffer (`CRGB leds[36]`):

| Channel | Arduino Pin | LED Count | Buffer Indices | Target Hardware |
| :--- | :--- | :--- | :--- | :--- |
| **Zone 1** | `D2` (`STRIP_PIN`) | `24` LEDs | `0 – 23` | Case ARGB Light Strip |
| **Zone 2** | `D3` (`FAN_PIN`) | `12` LEDs | `24 – 35` | Case ARGB Fan |

### 2. USB Power Protection
```cpp
FastLED.setMaxPowerInVoltsAndMilliamps(5, 450);
```
At full white (`255, 255, 255`), 36 `WS2812B` LEDs can draw over `2,000 mA`—exceeding the `500 mA` limit of a standard motherboard USB 2.0 header and the Pro Micro's onboard voltage regulator. FastLED's built-in power management dynamically scales brightness to keep total current draw within **`450 mA` at `5V`**, protecting both the microcontroller and the motherboard USB port.

### 3. Adalight Serial Frame Structure
The firmware listens on USB CDC serial (`115200` baud, `50 ms` read timeout) for a **6-byte Adalight header** followed by raw 24-bit RGB pixel data:

| Byte Offset | Field | Value / Formula | Purpose |
| :--- | :--- | :--- | :--- |
| `0 – 2` | Magic Word | `'A'`, `'d'`, `'a'` (`0x41 0x64 0x61`) | Frame synchronization marker |
| `3` | `hi` | `(TOTAL_LEDS - 1) >> 8` | High byte of zero-indexed LED count |
| `4` | `lo` | `(TOTAL_LEDS - 1) & 0xFF` | Low byte of zero-indexed LED count (`0x23` for 36 LEDs) |
| `5` | `chk` | `hi ^ lo ^ 0x55` | XOR checksum to discard corrupted serial frames |
| `6 – 113` | RGB Payload | `36 × 3 bytes` (`R, G, B`) | Raw color values written directly into `leds[]` |

If a host sends more than `36` LEDs in a packet, the firmware safely drains the excess bytes (`dump[3]`) so the serial buffer never desynchronizes on subsequent frames.

---

## Step-by-Step Firmware Upload Guide (Linux)

### Step 1: Prepare the Serial Port & Permissions
Before flashing new firmware to the Pro Micro on Linux, release any active serial lock and verify permissions:

1. **Stop the `fmzk-aura` background service** (if already installed, otherwise the port will report `Device or resource busy`):
   ```bash
   systemctl --user stop fmzk-aura.service 2>/dev/null || true
   ```
   *Verification:* Run `pgrep -af fmzk-aura` and confirm no running process is returned.

2. **Ensure `ModemManager` is disabled and your user belongs to `uucp` (Arch) or `dialout` (Debian/Ubuntu/Fedora):**
   ```bash
   sudo systemctl disable --now ModemManager 2>/dev/null || true
   sudo systemctl mask ModemManager 2>/dev/null || true
   sudo usermod -aG uucp "$USER"   # Use 'dialout' instead of 'uucp' on Debian/Ubuntu/Fedora
   ```
   *Verification:* Connect the Pro Micro via USB and run `ls -l /dev/ttyACM*` — the device node appears with group `uucp` (or `dialout`).

---

### Method A: Upload via CLI (`arduino-cli` — Recommended on Arch Linux)

1. **Install `arduino-cli` and clone this repository:**
   ```bash
   sudo pacman -S --needed arduino-cli git
   git clone [https://github.com/Famouzak/FMZK-AURA-ARDUINO-PRO-MICRO.git](https://github.com/Famouzak/FMZK-AURA-ARDUINO-PRO-MICRO.git) ~/FMZK-AURA-ARDUINO-PRO-MICRO
   cd ~/FMZK-AURA-ARDUINO-PRO-MICRO
   ```
   *Verification:* Run `ls` and confirm `FMZK-AURA-ARDUINO-PRO-MICRO.ino` is present inside the directory.

2. **Install the AVR board core and `FastLED` library:**
   ```bash
   arduino-cli core update-index
   arduino-cli core install arduino:avr
   arduino-cli lib install "FastLED"
   ```
   *Verification:* Run `arduino-cli lib list` and confirm `FastLED` is listed.

3. **Compile the sketch for ATmega32U4 (5V / 16MHz):**
   ```bash
   arduino-cli compile --fqbn arduino:avr:micro .
   ```
   *Verification:* Output ends with `Sketch uses ... bytes` and `Global variables use ... bytes` with zero errors.

4. **Upload the firmware to the Pro Micro:**
   ```bash
   arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:micro .
   ```
   *(If `/dev/fmzk-aura` is already symlinked, `-p /dev/fmzk-aura` also works.)*
   *Verification:* `avrdude` outputs `bytes of flash verified` and `avrdude done. Thank you.`

---

### Method B: Upload via Arduino IDE (GUI)

1. **Clone the repository and open the sketch:**
   ```bash
   git clone [https://github.com/Famouzak/FMZK-AURA-ARDUINO-PRO-MICRO.git](https://github.com/Famouzak/FMZK-AURA-ARDUINO-PRO-MICRO.git) ~/FMZK-AURA-ARDUINO-PRO-MICRO
   ```
   Launch **Arduino IDE** and open `~/FMZK-AURA-ARDUINO-PRO-MICRO/FMZK-AURA-ARDUINO-PRO-MICRO.ino`.

2. **Install the `FastLED` library:**
   - Open **Tools → Manage Libraries...** (`Ctrl + Shift + I`).
   - Search for **`FastLED`** (by Daniel Garcia) and click **Install**.
   *Verification:* The Library Manager badge displays `INSTALLED` next to `FastLED`.

3. **Select the Board and Serial Port:**
   - Go to **Tools → Board → Arduino AVR Boards** and select **Arduino Micro** (shares the exact `ATmega32U4` 5V/16MHz bootloader and pin mapping as the Pro Micro 5V).
   - Go to **Tools → Port** and select **`/dev/ttyACM0`**.
   *Verification:* The bottom-right status bar of Arduino IDE displays `Arduino Micro on /dev/ttyACM0`.

4. **Compile and Upload:**
   - Click **Upload** (`Ctrl + U`).
   *Verification:* The console outputs `avrdude done. Thank you.` and all LEDs briefly clear to black (`CRGB::Black`).

---

### Step 3: Restart the `FMZK-AURA` Host Service

Once flashing completes, restart the host daemon to resume lighting animations:

```bash
systemctl --user start fmzk-aura.service
```
*Verification:* Run `systemctl --user status fmzk-aura.service` — status shows `Active: active (running)` and the LEDs illuminate immediately.

---

## Troubleshooting

### Upload Hangs or Fails with `ser_open(): can't open device`
- **Cause:** The `ATmega32U4` uses native USB and only stays in **Caterina bootloader mode (`2341:0036`) for 8 seconds** after a reset. If `ModemManager` probes the port or timing slips, the upload misses the bootloader window.
- **Solution (Manual Bootloader Reset):**
  1. Connect a jumper wire or tweezers briefly between the **`RST`** and **`GND`** pins on the Pro Micro **twice within 1 second** (double-tap reset).
  2. Immediately run the upload command (`arduino-cli upload -p /dev/ttyACM0 --fqbn arduino:avr:micro .`) within the 8-second window while the onboard LED pulses.

### Port Locked (`Device or resource busy`)
- **Cause:** `fmzk-aura.service` or a background `fmzk-aura` daemon still holds `/dev/ttyACM0` open.
- **Solution:** Run `systemctl --user stop fmzk-aura.service && pkill -f fmzk-aura || true` before uploading.

### Adapting to Different LED Counts
If you change the number of LEDs on Pin 2 or Pin 3, update `STRIP_LED_COUNT` and `FAN_LED_COUNT` in `FMZK-AURA-ARDUINO-PRO-MICRO.ino` **and** update `STRIP_COUNT` / `FAN_COUNT` in the [`FMZK-AURA`](https://github.com/Famouzak/FMZK-AURA) Python script so both sides match.
