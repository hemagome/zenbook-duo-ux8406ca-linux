-- BEGIN ux8406ca-linux layout
-- ASUS Zenbook Duo UX8406CA: lower panel physically below the upper panel.
-- Each 2880x1800 panel is 1440x900 logical pixels at scale 2, so the lower
-- panel starts at Y=900. Omarchy supplies GDK_SCALE and the generic fallback.
-- Choices saved in Omarchy's monitor panel for eDP-1/eDP-2 override these.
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
-- END ux8406ca-linux layout
