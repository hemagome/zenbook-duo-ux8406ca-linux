# Linux on the ASUS Zenbook Duo UX8406CA

Focused documentation and reversible workarounds for the **ASUS Zenbook Duo
UX8406CA**, with special attention to **Omarchy Quattro 4.x + Hyprland**.

This repository documents observed behavior on real hardware. It deliberately
does not collect old UX8406/UX8406MA kernel patches unless the same defect is
reproduced on the UX8406CA with a current kernel.

## Tested system

**Latest review — 2026-12-06:** Omarchy `4.6.0-1`, running kernel
`7.3.6-11-omarchy`. The Intel VMD MTL016/ARL004 interrupt fix is now present
in the **vanilla** Arch 7.3.6 kernel as well, not only Omarchy's. ASUS HID
still has no Duo keyboard support (also absent in `7.4-rc5`) and Omarchy
brightness still selects one backlight for both panels, so every repository
workaround remains required. Omarchy 4.6 migrated `monitors.lua` to a new
template; the layout rules survived. Speaker audio still fails on 7.3.6. For
the first time, failing boots can be told apart in the logs: they show a
~50 ms shorter ALC294 headphone-init wait, so the failure is decided at codec
initialization, not in the CS35L41 driver
([root-cause analysis](docs/intermittent-speaker-audio.md#root-cause-investigation--2026-12-06)).
A 2026-12-09 failing boot showed headphones silent too and the amplifiers'
PLL without a clock; no software reload recovered it
([capture](docs/intermittent-speaker-audio.md#failing-boot-capture--2026-12-09)). See the
[December revalidation](docs/revalidation-2026-12-06.md).

**Previous review — 2026-11-05:** Omarchy `4.5.0-3`, running kernel
`7.2.15-1-omarchy`. The native VMD interrupt-ordering fix remains confirmed,
but successful VMD-on boot is still unvalidated after the October failed
attempt. Both speaker amplifiers again logged `PUP_DONE_MASK: -110` in the
current boot. No installed repository workaround was established as obsolete;
retain the brightness, layout, keyboard and dock integrations. See the
[November revalidation](docs/revalidation-2026-11-05.md) for evidence and limits.

The following table and narrative record the earlier October 19 baseline.

| Component | Tested version / hardware |
|---|---|
| Model | ASUS Zenbook Duo UX8406CA (`UX8406CA_UX8406CA`) |
| Running Linux | `7.2.8-9-omarchy` (`linux-omarchy 7.2.8-9`) |
| Alternate installed Linux | `7.2.11.arch1-1` (not boot-tested in this review) |
| Omarchy | `4.0.5-1` |
| Hyprland | `0.56.2-4` |
| BlueZ | `5.87-2` |
| Boot | Limine `12.6.0-1`, UEFI, Secure Boot off, TPM 2 active |
| Storage | WD PC SN5000S 1 TB; Windows 11 + LUKS/Btrfs dual boot |
| Displays | 2× Samsung 2880×1800 at 120 Hz (`eDP-1`, `eDP-2`) |

The software inventory was inspected on **2026-10-19**. Feature history below
also includes earlier physical tests; the update review did not repeat every
hardware interaction. See the [2026-10-19 revalidation](docs/revalidation-2026-10-19.md)
for evidence, native fixes, retained workarounds and untested cases.

The running Omarchy kernel now includes the **Intel VMD MTL016 interrupt-ordering
fix**, verified in its installed module. A user test with VMD enabled failed
to mount `/dev/mapper/omarchy_root`; the fix has no successful VMD-on
validation on this machine. The current session uses direct NVMe again.
Internal-speaker playback passed idle, one suspend/resume cycle and several
user-reported reboots earlier on 2026-10-19. However, the same amplifier
power-up timeout **recurred on `7.2.8-9-omarchy` at 15:10** in both CS35L41
amplifiers. The intermittent audio bug remains reproduced on the current kernel.

## Compatibility

| Feature | Status | Notes |
|---|---|---|
| Intel Arc graphics / Wayland | ✅ Works upstream | i915 on the tested kernel |
| Both internal panels at 120 Hz | ✅ Works upstream | Both modes are exposed normally |
| Touch and stylus on both panels | ✅ Works upstream | Two touch and two stylus devices detected |
| Wi-Fi, Bluetooth, microphone, webcam | ✅ Works upstream | No repository workaround required |
| Internal speakers and headphones | ⚠️ Partial / bug reproduced | Intermittent, still on `7.3.6-15-omarchy` (2026-12-09). On failing boots both CS35L41 amplifiers report `PUP_DONE_MASK: -110` and the headphone output is silent too; triggered by a **warm restart from Windows into Linux**; use Shut down in Windows instead, or power off a silent Linux boot. BIOS 315 does not fix it; see [speaker audio investigation](docs/intermittent-speaker-audio.md) |
| LUKS, Btrfs, Limine, Windows dual boot | ✅ Works upstream | Installation-specific; keep backups |
| Vertical dual-screen layout | 🛠 Workaround required | Explicit Hyprland positions and scale |
| Independent brightness in Omarchy UI | 🛠 Workaround required | Per-monitor backlight wrapper |
| Detachable Bluetooth keyboard | ✅ Works upstream | Pair and trust with BlueZ |
| Disable lower panel when keyboard covers it | 🛠 Workaround required | Event-driven pogo-pin USB detection |
| Keyboard Fn layer | 🛠 Workaround required | Native HID mode initialization for USB `1bf2` and Bluetooth `1bf3` |
| Fn Lock through `Fn+Esc` | 🛠 Workaround required | Native USB/Bluetooth vendor-report listener |
| Detachable-keyboard backlight / F4 | 🛠 Workaround required | Four native levels over USB and Bluetooth |
| Detachable-keyboard display brightness / F5–F6 | 🛠 Workaround required | Adjusts the focused internal panel through Omarchy |
| Detachable-keyboard microphone mute / F9 | 🛠 Workaround required | PipeWire mute, OSD and keyboard LED synchronization |
| Detachable-keyboard emoji picker / F11 | 🛠 Workaround required | Opens the native Omarchy emoji overlay |
| Automatic touch mapping validation | ⚠️ Partial / needs validation | Input exists; mapping across layout changes needs testing |

Status legend: ✅ Works upstream · 🛠 Workaround required · ⚠️ Partial / needs
validation or has a reproduced bug · ❌ Not working.

The kernel now includes the [upstream UX8406CA DMI
quirk](https://github.com/torvalds/linux/commit/7dc6b2d3b5503bcafebbeaf9818112bf367107b4)
in `asus-nb-wmi` and identifies this laptop correctly. That patch covers
model-specific WMI event handling; it does not provide the chassis display
policy, per-panel Omarchy brightness selection, or the detachable keyboard's
vendor HID controls. Those workarounds remain enabled. The latest review verified their static
integration and current docked state; physical key presses, Bluetooth
reconnection and dock transitions still need repeat testing.

## Quick start

Inspect the scripts before running them. Only `--fn-mode` requires `sudo`, for
one narrowly scoped udev permission rule. Nothing changes `/usr/share/omarchy`.

```bash
./install.sh --list
./install.sh --layout
./install.sh --brightness
./install.sh --keyboard-dock
./install.sh --fn-mode
# or everything
./install.sh --all
```

The installer shows its operations, creates first-install backups under
`${XDG_STATE_HOME:-~/.local/state}/ux8406ca-linux/`, and refuses unexpected
conflicts. Remove selected changes with:

```bash
./uninstall.sh --brightness
./uninstall.sh --layout
```

Reload and validate Hyprland after installation:

```bash
hyprctl reload
hyprctl configerrors
```

## Documentation

- [Hardware and inspected system](docs/hardware.md)
- [Detailed compatibility](docs/compatibility.md)
- [Workaround applicability by software layer](docs/applicability.md)
- [Vertical dual-screen layout](docs/dual-screen-layout.md)
- [Independent brightness](docs/independent-brightness.md)
- [Bluetooth keyboard pairing](docs/bluetooth-keyboard.md)
- [Keyboard dock investigation](docs/keyboard-dock.md)
- [Function row and Fn mode](docs/function-keys.md)
- [Detachable-keyboard backlight](docs/keyboard-backlight.md)
- [Troubleshooting and rollback](docs/troubleshooting.md)
- [Intel VMD NVMe boot stalls](docs/login-startup-timing.md)
- [Installer design](install/README.md)

## Project philosophy

> Prefer upstream fixes over workarounds.

Before retaining a workaround, reproduce the issue after updating the Linux
kernel, Hyprland, Omarchy, `asusctl` (if used) and BlueZ. Remove local code when
upstream behavior is correct. Every workaround must record:

```text
Tested on:
Kernel:
Omarchy:
Hyprland:
Applicability:

Problem:
Cause:
Workaround:
How to revert:
Upstream status:
```

`Applicability` identifies the narrowest environment required by the supplied
implementation. It does not mean the underlying hardware problem is confined
to that environment. See the [applicability matrix](docs/applicability.md) for
portable mechanisms and the integrations that would need replacement on
another desktop or distribution.

Do not install historic model-specific repositories wholesale. A workaround
for an older UX8406 variant or Linux 6.x is evidence to investigate, not proof
that a current UX8406CA needs it.

## Safety

Review paths and backups before applying changes. No serial numbers, Bluetooth
addresses, credentials or personal configuration belong in issues or commits.
Use placeholders such as `XX:XX:XX:XX:XX:XX` and sanitize diagnostic output.
