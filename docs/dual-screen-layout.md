# Vertical dual-screen layout

## Workaround record

```text
Tested on: ASUS Zenbook Duo UX8406CA
Kernel: 7.3.6-11-omarchy (first tested on 7.2.3-arch1-3)
Omarchy: 4.6.0-1 (first tested on 4.0.3-1)
Hyprland: 0.57.2-12 (first tested on 0.56.2-2)
Applicability: Hyprland; the reusable Lua file follows Omarchy's config structure.

Problem: Automatic placement arranged the internal panels horizontally.
Cause: Generic automatic monitor placement does not know the physical chassis layout.
Workaround: Set both panel modes, scale and logical positions explicitly.
How to revert: Run ./uninstall.sh --layout, or delete the marked block from
~/.config/hypr/monitors.lua.
Upstream status: The updated kernel recognizes the UX8406CA, but physical
arrangement still needs local Hyprland policy.
```

The incorrect automatic result was logically `eDP-1` at `0x0` and `eDP-2` at
`1440x0`. The lower panel is physically below the upper panel.

At scale 2, each 2880×1800 panel occupies 1440×900 logical pixels. Therefore
the correct lower-panel origin is Y=900:

```lua
hl.monitor({
    output = "eDP-1",
    mode = "2880x1800@120",
    position = "0x0",
    scale = 2
})

hl.monitor({
    output = "eDP-2",
    mode = "2880x1800@120",
    position = "0x900",
    scale = 2
})
```

The global values must not force scale 3. Omarchy's defaults already set
`GDK_SCALE=2` and a generic fallback with scale `"auto"`; the repository adds
only the two scale-2 panel rules. See [the reusable config](../configs/omarchy/monitors.lua).

## Installation

```bash
./install.sh --layout
hyprctl reload
hyprctl configerrors
hyprctl monitors
```

The installer **appends** the rules to `~/.config/hypr/monitors.lua` between
`-- BEGIN ux8406ca-linux layout` and `-- END ux8406ca-linux layout`, keeping
the rest of Omarchy's template. It backs up the file once, and changes
nothing if:

- the managed block is already present (a modified block is refused), or
- the file already has unmanaged `eDP-1` / `eDP-2` rules, for example the ones
  Omarchy 4.6 kept when it migrated an earlier `monitors.lua`. Delete those
  rules and run `--layout` again to have the repository manage them.

`./uninstall.sh --layout` removes only the marked block. A layout installed as
a whole file by an earlier release of this repository is still restored from
its backup.

Expected logical origins are `0x0` and `0x900`. Hyprland reports dimensions and
positions in logical pixels when scaling is active.

## Omarchy 4.6 monitor panel

Omarchy 4.6 added a monitor panel to the top bar. Its choices are saved per
physical monitor in `~/.local/state/omarchy/monitors/settings` and applied
**after** `monitors.lua`, so they win over the rules above.

- Keep the panel enabled: it is how external monitors keep their settings.
  This repository does not set `omarchy_monitor_panel_settings = false`,
  which would turn it off for every monitor.
- **Do not change the scale, resolution or position of `eDP-1` or `eDP-2` in
  the panel.** If that happens and the layout breaks, delete the two internal
  panels' lines (`Samsung Display Corp. 0x419D` and `... #2`) from the
  settings file, then run `hyprctl reload`.
- Both panels report the same make and model and no serial number. Omarchy
  tells them apart by connector order, so a saved choice can move to the other
  panel if `eDP-1` is missing when the config loads. This is one more reason
  to leave the internal panels to `monitors.lua`.
- The keyboard-dock listener no longer carries its own geometry: when the
  keyboard is removed, `eDP-2` returns with whatever this file and the panel
  define. See [keyboard dock](keyboard-dock.md#design).
