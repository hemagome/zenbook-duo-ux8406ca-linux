# Troubleshooting

## Hyprland reports configuration errors

```bash
hyprctl reload
hyprctl configerrors
```

If errors began after installation, uninstall the relevant component. The
first pre-install version of a replaced file is kept under
`${XDG_STATE_HOME:-~/.local/state}/ux8406ca-linux/backups/`.

## Displays are side by side

Confirm that `~/.config/hypr/monitors.lua` contains the two explicit rules and
that `hyprctl monitors` reports `eDP-1` at `0x0`, `eDP-2` at `0x900`, scale 2.
Check that another later-loaded monitor rule does not override them. On
Omarchy 4.6 and later, choices saved in the top-bar monitor panel
(`~/.local/state/omarchy/monitors/settings`) load after `monitors.lua` and
win; remove the internal panels' lines there. See the
[layout notes](dual-screen-layout.md#omarchy-46-monitor-panel).

## Wrong panel changes brightness

Check command resolution and the candidate links:

```bash
type -a omarchy-brightness-display
find ~/.local/share/omarchy-backlights -maxdepth 2 -type l -ls
```

`~/.local/bin/omarchy-brightness-display` must resolve before the packaged
command. Also verify that both real devices still exist under
`/sys/class/backlight`; kernel naming can change.

Do not use `asus_screenpad` merely because it exists. Validate values and
physical effect before mapping any backlight.

## Keyboard Fn actions do nothing until the keyboard is reconnected

Symptom: after boot with the keyboard docked, Fn+F4 (and the other vendor
actions) do nothing, and `ux8406ca-fn-mode apply` reports `cannot open the
UX8406CA keyboard's vendor HID collection`. Detaching and re-docking fixes it.

Check the control interface's udev tags and ACL:

```bash
udevadm info /dev/input/by-id/usb-Primax_Electronics_Ltd._ASUS_Zenbook_Duo_Keyboard-if04-hidraw | grep TAGS
getfacl -p "$(readlink -f /dev/input/by-id/usb-Primax_Electronics_Ltd._ASUS_Zenbook_Duo_Keyboard-if04-hidraw)"
```

Cause: `TAGS` contained `uaccess` but `CURRENT_TAGS` did not, so logind gave
the session no ACL. Observed on 2026-12-15: a boot-time `change` event was
processed by a rule limited to `ACTION=="add"`, which dropped the tag from
`CURRENT_TAGS`. The rule now matches every action except `remove`. Reinstall
it with `./install.sh --fn-mode` to replace an older copy.

## Roll back

```bash
./uninstall.sh --all
hyprctl reload
hyprctl configerrors
```

Uninstall removes the managed PATH block and local symlink directories. For
files the installer replaced, it restores the first-install backup. It refuses
to overwrite a subsequently modified destination; resolve that conflict
manually so newer user work is not lost.
