# Keyboard-over-lower-display detection

## Workaround record

```text
Tested on: ASUS Zenbook Duo UX8406CA
Kernel: 7.3.6-11-omarchy (first tested on 7.2.3-arch1-3)
Omarchy: 4.6.0-1 (first tested on 4.0.3-1)
Hyprland: 0.57.2-12 (first tested on 0.56.2-2)
Applicability: Hyprland policy; USB dock detection is Linux universal.

Problem: eDP-2 remains enabled and lit when the keyboard covers it.
Cause: The kernel exposes the dock transition but does not apply display policy.
Workaround: Follow the pogo-pin USB device and toggle a config fragment that
disables eDP-2, then reload Hyprland.
How to revert: Run ./uninstall.sh --keyboard-dock.
Upstream status: The updated kernel's UX8406CA WMI quirk does not implement
secondary-display policy; it remains unresolved upstream. The workaround was
still active and reported `docked` after the update.
```

## Observed dock signal

The keyboard changes transport depending on its physical position:

| State | Bus | USB vendor:product |
|---|---|---|
| Detached | Bluetooth HID | `0b05:1bf3` |
| Docked over `eDP-2` | Pogo-pin USB HID | `0b05:1bf2` |

The transition was captured directly with `udevadm monitor`. Removing the
keyboard removes the USB device and reconnects its Bluetooth HID interfaces;
docking it removes the Bluetooth interfaces and adds the USB device.

With the workaround applied and the keyboard docked, the tested kernel reports
the DRM connector as `enabled=disabled`, DPMS as `Off`, and the lower-panel
`actual_brightness` as `0`. The panel is genuinely off, not merely hidden from
the logical layout.

The product ID matters: the older UX8406MA commonly uses `0b05:1b2c`, while
the tested UX8406CA uses `0b05:1bf2`. Do not copy the older value blindly.

## Design

[`ux8406ca-keyboard-dock`](../scripts/ux8406ca-keyboard-dock) performs an
initial sysfs check, then sleeps inside `udevadm monitor` until a physical USB
device is added or removed. It does not poll.

After a 400 ms enumeration debounce it rescans the USB devices and applies the
physical state through a configuration fragment that Omarchy loads after
`hypr/monitors.lua`, on start and on every reload:

```text
docked   -> write ~/.local/state/omarchy/toggles/hypr/ux8406ca-keyboard-dock.lua
            (hl.monitor({ output = "eDP-2", disabled = true })), reload Hyprland
detached -> delete that file, reload Hyprland
```

This is the same mechanism Omarchy uses to switch the laptop display off. It
has two consequences:

- **One source for the lower panel's geometry.** On detach, `eDP-2` returns
  with whatever `hypr/monitors.lua` and the Omarchy monitor panel define
  (`2880x1800@120`, `0x900`, scale 2 with the [layout block](dual-screen-layout.md)).
  The listener no longer carries its own copy of those values.
- **A manual `hyprctl reload` keeps the lower panel off while docked.** The
  earlier runtime-only rule was lost on reload.

When the state already matches (for example, at session start with the
keyboard detached) no reload is performed. The script keeps an internal state
to ignore duplicate events and uses a runtime lock to prevent multiple
instances. Omarchy starts it as part of the Hyprland session, so it inherits
the compositor environment and exits with the session. It requires no root
privileges, udev rules or system service.

If the listener is stopped while docked, the fragment stays and `eDP-2` stays
off after reloads and new sessions until the listener runs again or the file
is deleted. `./uninstall.sh --keyboard-dock` deletes it and reloads.

## Physical validation — 2026-12-06

With the toggle-file design installed, monitor state sampled every 0.5 s:

| Time | Event | Result |
|---|---|---|
| 15:04:57 | Keyboard placed on the lower panel | dock state `docked` |
| 15:04:58 | Listener wrote the fragment and reloaded | `eDP-2` disabled; `eDP-1` unchanged at `0x0`, scale 2, 120 Hz |
| 15:04:58–15:05:14 | User ran `hyprctl reload` while docked | No change recorded: `eDP-2` stayed off |
| 15:05:14 | Keyboard removed | dock state `detached` |
| 15:05:15 | Listener removed the fragment and reloaded | `eDP-2` back at `0x900`, 2880×1800 @120, scale 2 |

Each transition completed within about one second. `hyprctl configerrors`
was empty afterwards and no fragment was left behind. The manual reload is
user-reported; the sampling shows no state change in that window but cannot
independently prove the reload ran.

## Install and inspect

```bash
./install.sh --keyboard-dock
~/.local/bin/ux8406ca-keyboard-dock --status
```

The autostart applies on the next Hyprland session start. To test immediately:

```bash
uwsm-app -- ~/.local/bin/ux8406ca-keyboard-dock
```

Check runtime messages in the user journal and confirm the resulting state:

```bash
journalctl --user -b | grep ux8406ca-keyboard-dock
hyprctl monitors all
```

To reassert the physical state by hand (for example, after deleting the
fragment), run it once:

```bash
~/.local/bin/ux8406ca-keyboard-dock --once
```

## Internet implementations reviewed

The event strategy matches existing Zenbook Duo tools, but this implementation
is deliberately limited to the observed UX8406CA/Hyprland problem:

- `laithm/zenbook-duo-hyprland` uses the same USB-event approach for Hyprland,
  but defaults to the UX8406MA product ID `1b2c`.
- `PegasisForever/zenbook-duo-daemon` recognizes `1bf2` for UX8406CA, but also
  manages HID keys, keyboard LEDs and brightness and uses a privileged system
  daemon with periodic checks.
- Broader GNOME/KDE daemons install system services, dependencies and policies
  that are unnecessary for Omarchy's already-working features.

Prefer this small workaround only while upstream does not implement the panel
policy. Re-test it after kernel, ASUS WMI, Hyprland or Omarchy updates.
