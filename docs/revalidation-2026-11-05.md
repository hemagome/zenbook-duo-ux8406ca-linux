# Update revalidation — 2026-11-05

Read-only inspection on the UX8406CA, approximately 12:03–12:09
America/Mexico_City. No workaround, firmware setting, boot image or desktop
configuration was changed. No reboot, audio playback, key press or dock
transition was performed.

## Environment

| Component | Installed / running |
|---|---|
| Omarchy | `4.5.0-3` |
| Running kernel | `7.2.15-1-omarchy` (`linux-omarchy 7.2.15-1`) |
| Alternate installed kernel | `linux 7.2.11.arch1-1`; not tested |
| Hyprland | `0.56.2-4` |
| BlueZ | `5.87-2` |
| PipeWire / WirePlumber | `1:1.6.9-1` / `0.5.18-1` |
| SOF firmware package / ALSA UCM | `2026.09.2-1` / `1.2.16.1-1` |
| BIOS | `UX8406CA.313` |

Compared with the October 19 inspection, Omarchy and the running kernel have
advanced. The listed desktop, Bluetooth and audio package versions have not.

## Decisions

| Issue / local implementation | Evidence | Decision |
|---|---|---|
| Intel VMD MTL016 | Installed VMD module retains the interrupt flush and quirk for `8086:7d0b` | **Native packaged fix confirmed, already present in October. Keep VMD off pending successful boot validation.** |
| ASUS WMI model identification | Current boot identifies `ASUS Zenbook Duo UX8406CA` | **Already native; no additional DMI patch needed.** |
| Independent internal-panel brightness | Native resolver still chooses `intel_backlight` for both internal panels; local mapping chooses the separate lower-panel device | **Keep brightness wrapper.** |
| Vertical panel layout | Explicit local rules remain active: 2880×1800 at 120 Hz, scale 2, positions `0x0` / `0x900` | **Keep layout configuration.** Automatic placement without the rules was not tested. |
| Lower-panel shutdown when keyboard covers it | Local listener is running; no UX8406CA/pogo/keyboard-ID replacement found in inspected Omarchy commands, hardware installers or Hyprland defaults | **Keep dock listener.** Physical dock/undock transitions need testing. |
| Fn mode / Fn Lock / F4 / F5–F6 / F9 / F11 | Local Fn listener is running; installed `hid_asus` advertises neither `1bf2` nor `1bf3`; no keyboard-backlight LED interface | **Keep HID helper and desktop actions.** The detachable keyboard was not enumerated during this inspection, so its live driver binding and key behavior were not tested. |
| Intermittent internal-speaker failure | Both CS35L41 amplifiers log `PUP_DONE_MASK: -110` on the new kernel | **Failure remains reproduced; do not classify audio as fixed.** |
| Touch / stylus coordinates | No physical coordinate test performed | **Still pending.** |

No currently installed repository workaround was established as obsolete.

## VMD binary verification and boot limitation

The installed module was decompressed to a temporary file from:

```text
/lib/modules/7.2.15-1-omarchy/kernel/drivers/pci/controller/vmd.ko.zst
```

Its `vmd_irq` disassembly contains a guarded 16-bit MMIO read, under the
configuration lock, before `generic_handle_irq`. Both PCI entries `7d0b` and
`ad0b` contain `driver_data=0xae`, including interrupt-quirk bit 7. SHA-256 of
the decompressed module:

```text
780b717602a833d76cdbbb8931779c4e6eecef75a29c3d3b22cd61b1b68180b4
```

The public Omarchy recipe inspected today also lists the MTL016 and ARL004
patches, but is already `7.2.15-2`; it is supporting context rather than the
exact installed `-1` build. The binary inspection establishes local presence.
The inspected upstream `master` VMD source now also contains
`VMD_FEAT_INTERRUPT_QUIRK` and describes MTL016/ARL004; this does not establish
which released vanilla/stable kernels include it.

The current SSD is direct NVMe at `0000:01:00.0`; no VMD controller is exposed
and no `timeout, completion polled` event appears in this boot. Therefore this
boot does not exercise the VMD fix. The October 19 VMD-on attempt failed to
mount `/dev/mapper/omarchy_root`; the cause remains undetermined.

`/boot` remains unreadable with the current account's filesystem permissions,
so the actual boot image could not be checked. The current base
`/etc/mkinitcpio.conf` uses systemd hooks, but the packaged
`00-omarchy-hooks.conf` drop-in selects the busybox/`encrypt` baseline on this
non-Apple platform; inspecting the base file alone would be misleading.
Neither the base nor inspected drop-ins explicitly adds `vmd` to `MODULES`.
This does not prove it is missing from the image. Verify the boot entry,
actual image contents and early storage/decryption messages before another
VMD-on attempt; retain the working UEFI setting meanwhile.

## Brightness and keyboard evidence

Read-only resolver checks returned:

| Panel | Native resolver, without local environment override | With repository per-panel backlight path |
|---|---|---|
| `eDP-1` | `intel_backlight` | `intel_backlight` |
| `eDP-2` | `intel_backlight` | `card1-eDP-2-backlight` |

The native display-brightness command accepts `--monitor`, but still calls
`omarchy-hw-display` without translating the internal connector into a
different backlight. Its new platform preferences do not replace this mapping.
The newly installed ASUS Panther Lake display-backlight fix is gated to
ExpertBook B9406 and Zenbook UX5406AA, not this Arrow Lake UX8406CA, and addresses
a different problem.

The installed Fn-mode, keyboard-backlight and dock scripts match the repository.
The installed brightness wrapper is still the earlier equivalent described in
the October audit, lacking the repository's extra guards. No files were
synchronized. Hyprland reports no configuration errors; both panels are active
in the configured vertical arrangement. This verifies integration, not the
behavior that would result from removing the configuration.

## Audio evidence

At **2026-11-05 12:03:25 -06:00**, both amplifier instances (`.0` and `.1`)
reported:

```text
Failed waiting for CS35L41_PUP_DONE_MASK: -110
```

The same boot loaded speaker-protection firmware for SSID `10431C43`, version
`0.65.0`. This confirms recurrence of the known initialization failure on
`7.2.15-1-omarchy`; audible playback was not tested. Successful playback in
other boots would not invalidate this recurrence.

## Sources and follow-up

- [Omarchy 4.5 release](https://github.com/omacom/omarchy/releases/tag/v4.5.0).
- [Current Omarchy kernel recipe](https://raw.githubusercontent.com/omacom/omarchy-pkgs/master/pkgbuilds/linux-omarchy/PKGBUILD) — inspected at `7.2.15-2`, not the exact installed build.
- [Current upstream VMD source](https://raw.githubusercontent.com/torvalds/linux/master/drivers/pci/controller/vmd.c).
- [Current upstream ASUS HID source](https://raw.githubusercontent.com/torvalds/linux/master/drivers/hid/hid-asus.c) and [HID IDs](https://raw.githubusercontent.com/torvalds/linux/master/drivers/hid/hid-ids.h) — neither Duo keyboard ID found in the inspected files.
- Local packaged sources: `/usr/share/omarchy/bin/omarchy-brightness-display`, `omarchy-hw-display`, `omarchy-brightness-keyboard`, and `install/hardware/asus/fix-asus-ptl-display-backlight.sh`.
- [October audit and acceptance tests](revalidation-2026-10-19.md), [VMD history](login-startup-timing.md), and [audio investigation](intermittent-speaker-audio.md).

Remaining acceptance work: inspect the actual initramfs before VMD testing;
repeat keyboard USB/Bluetooth and dock transitions; validate touch coordinates;
continue controlled audio power-transition comparisons. None requires removing
the working local integrations merely because Omarchy has advanced.
