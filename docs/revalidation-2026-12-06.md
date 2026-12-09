# Update revalidation — 2026-12-06

Read-only inspection on the UX8406CA, approximately 13:35–13:55
America/Mexico_City, in the boot begun at 13:22:10. No workaround, firmware
setting, boot image, mixer or desktop configuration was changed. No reboot,
audio playback, key press or dock transition was performed by this review.

## Environment

| Component | Installed / running |
|---|---|
| Omarchy | `4.6.0-1` |
| Running kernel | `7.3.6-11-omarchy` (`linux-omarchy 1:7.3.6-11`) |
| Alternate installed kernel | `linux 7.3.6.arch1-2`; not boot-tested |
| Hyprland | `0.57.2-12` |
| BlueZ | `5.88-1` |
| PipeWire / WirePlumber | `1:1.6.12-1` / `0.5.19-1` |
| SOF firmware / ALSA UCM | `2026.09.2-1` / `1.2.16.1-1` |
| linux-firmware / linux-firmware-cirrus | `20261124-1` / `20261124-1` |
| BIOS | `UX8406CA.313` (unchanged) |

Compared with November 5: new kernel series (7.2 → 7.3), Omarchy 4.5 → 4.6,
Hyprland 0.56 → 0.57, BlueZ 5.87 → 5.88, newer PipeWire/WirePlumber and
linux-firmware. SOF, UCM and BIOS are unchanged.

## Decisions

| Issue / local implementation | Evidence | Decision |
|---|---|---|
| Intel VMD MTL016 / ARL004 | Both the Omarchy **and the vanilla Arch** 7.3.6 `vmd.ko` carry `VMD_FEAT_INTERRUPT_QUIRK`, with `driver_data=0xae` (bit 7) on `8086:7d0b` and `8086:ad0b` | **Fix is now upstream in the 7.3 series, no longer an Omarchy-only backport.** VMD stays off: the October VMD-on root-mount failure is still unexplained and the initramfs is still unreadable |
| ASUS WMI model identification | `asus_nb_wmi: Identified laptop model 'ASUS Zenbook Duo UX8406CA'` | **Native; no patch needed** |
| Independent panel brightness | Omarchy 4.6 `omarchy-hw-display` still ignores the monitor and prefers `intel_backlight`; no `/usr/share/omarchy-platform/displays.conf` for this model | **Keep brightness wrapper** |
| `asus_screenpad` backlight | Present under `asus-nb-wmi` (max 255, value 2) alongside `intel_backlight` and `card1-eDP-2-backlight` (both 40/400) | **Still ignore it** (unchanged from [hardware notes](hardware.md)); it is not referenced by Omarchy and was not written to |
| Vertical panel layout | Rules active: 2880×1800 @120, scale 2, `0x0` / `0x900`; `hyprctl configerrors` empty. Omarchy 4.6 **migrated** `monitors.lua` to its new template (backup `monitors.lua.bak.1796453763`) and added a monitor panel that saves to `~/.local/state/omarchy/monitors/settings` (no saved settings yet) | **Keep layout rules.** Repository config reduced to a marked block appended by the installer (see below) |
| Lower-panel shutdown with keyboard | Dock listener running; Omarchy 4.6 adds no UX8406CA/`1bf2` handling | **Keep dock listener.** Redesigned the same day to use an Omarchy config fragment; dock, reload-while-docked and undock passed physically ([details](keyboard-dock.md#physical-validation--2026-12-06)) |
| Fn mode / Fn Lock / F4 / F5–F6 / F9 / F11 | Installed `hid_asus` (7.3.6) has no `1bf2`/`1bf3` alias; Torvalds `master` (`7.4-rc5`) `hid-ids.h` has no Duo keyboard ID; no keyboard-backlight LED class device; keyboard bound to `hid-generic` at boot | **Keep HID helper and desktop actions** |
| Intermittent internal-speaker failure | Current boot: both amplifiers bound (`VSPK 1/0`), **no `PUP_DONE` timeout** so far, but the previous boot `b6efb658` on the same `7.3.6` kernel failed on both amplifiers | **Not fixed on 7.3.6.** A codec-init timing signature now separates failing from clean boots (7/7 vs 13/13); see root-cause section |
| Touch / stylus | Both ELAN touch + stylus pairs enumerate (`ELAN9008`, `ELAN9009`) | **Coordinate mapping still untested** |
| New kernel regressions | Only `TDX not supported` at priority ≤ 3 (excluding CS35L41) | **None observed** |

No currently installed repository workaround is obsolete. The one patch that
became redundant at the kernel level (VMD) was never a repository workaround;
it removes the dependency on Omarchy's kernel for that fix.

## VMD verification

`vmd.ko` was decompressed for both installed kernels and the `vmd_ids` table
parsed (40-byte `pci_device_id` entries):

| Kernel | Module SHA-256 (prefix) | `7d0b` | `ad0b` |
|---|---|---|---|
| `7.3.6-11-omarchy` | `96c221d804eb5586` | `0xae` | `0xae` |
| `7.3.6-arch1-2` | `50b3b3cc29a95b80` | `0xae` | `0xae` |

The vanilla module also contains the `VMD_FEAT_INTERRUPT_QUIRK` string. The SSD
remains direct NVMe at `0000:01:00.0`, so the fix is not exercised in this
boot. Before another VMD-on attempt, still verify the boot entry and that
`vmd` is in the actual initramfs (`/boot` is unreadable without root).

## Omarchy 4.6 monitor migration

Omarchy 4.6 rewrote `~/.config/hypr/monitors.lua` into a documented template,
keeping the UX8406CA rules and dropping the local `omarchy_gdk_scale`
variable (Omarchy now sets `GDK_SCALE` itself). The installed file therefore
no longer matches `configs/omarchy/monitors.lua`. If a scale, position or
mode is ever chosen in the new top-bar monitor panel, the panel's saved
choice **wins over** `monitors.lua` for that monitor unless
`omarchy_monitor_panel_settings = false` is set.

Resolved in the repository the same day: `configs/omarchy/monitors.lua` now
holds only the two panel rules inside a marked block, which `install.sh
--layout` appends without replacing Omarchy's template and `uninstall.sh
--layout` removes. The panel stays enabled; the internal panels should not be
changed from it. See [layout notes](dual-screen-layout.md#omarchy-46-monitor-panel).

## Brightness wrapper drift

The installed `~/.local/bin/omarchy-brightness-display` is still the older
equivalent without `set -u` and the missing-helper guard (unchanged since
October). `ux8406ca-keyboard-dock`, `ux8406ca-fn-mode` and
`ux8406ca-keyboard-backlight` match the repository.

## Remaining acceptance work

- Repeat keyboard USB/Bluetooth, Fn Lock and F4–F11 on 7.3.
- Inspect the initramfs before any VMD-on test.
- Validate touch coordinates.
- Audio: see [root-cause analysis](intermittent-speaker-audio.md#root-cause-investigation--2026-12-06).

## Follow-up — 2026-12-09 failing boot

On `7.3.6-15-omarchy` the speakers failed again. A root capture during
playback showed the amplifiers' PLL unlocked (locked on a working boot
captured afterwards) and **headphones silent as well**. Suspend/resume and
a full SOF unbind/rebind did not recover it. The fault is now located on the
ALC294 digital side, not the CS35L41 amplifiers; see the
[audio investigation](intermittent-speaker-audio.md#failing-boot-capture--2026-12-09).
