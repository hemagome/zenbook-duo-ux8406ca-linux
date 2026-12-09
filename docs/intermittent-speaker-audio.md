# Intermittent loss of internal speaker audio

## Status

Reported on 2026-09-01 and reproduced during a live diagnostic session on
2026-09-02. The failure is intermittent: the laptop can boot and play audio
normally, but on some occasions the internal speakers become silent while the
audio stack continues to present a valid output device and an active stream.

The reproduction confirms a low-level speaker-amplifier failure, but not yet
the event that triggers it or a permanent fix. This is not a claim that the
speakers fail on every boot.

The failure was **not fixed by the September Omarchy update**. Validation on
2026-09-22 reproduced the same CS35L41 amplifier timeout while running Omarchy
`4.0.4-1` and kernel `7.2.5-3-omarchy`. Earlier October tests passed, but
**the same failure recurred on `7.2.8-9-omarchy` on 2026-10-19 at 15:10**,
after several successful reboots. The updated kernel/firmware combination
therefore does not prevent the intermittent failure on this machine.

Headphone, Bluetooth-audio and microphone behavior during the reproduced
failure has not yet been recorded.

## Tested system

```text
Model: ASUS Zenbook Duo UX8406CA_UX8406CA
Kernel: 7.2.3-arch1-3
Omarchy: 4.0.3-1
Hyprland: 0.56.2-2
PipeWire: 1:1.6.8-1
WirePlumber: 0.5.17-1
sof-firmware: 2025.12.2-1
alsa-ucm-conf: 1.2.16.1-1
Audio controller: Intel 00:1f.3, PCI ID 8086:7728
Audio driver: sof-audio-pci-intel-mtl
Codec: Realtek ALC294, subsystem 1043:1c43
Speaker amplifiers: Cirrus Logic CS35L41 ×2
```

## Current evidence

### Reproduced failure — 2026-09-02

The following capture was taken while the speakers were silent, at
`2026-09-02T15:20:04-06:00`, on the system described above. PipeWire and ALSA
were still functioning at the logical-device level:

- The default sink was the internal **Speaker** sink at 35% volume, not a
  `Dummy Output` or `auto_null` sink.
- PipeWire showed an active output stream connected to the Speaker sink.
- The speaker sink was `RUNNING`; the HDMI sinks were `SUSPENDED`.
- ALSA exposed the expected `sof-hda-dsp` card and HDA Analog playback device.
- The ALSA PCM status was `RUNNING` with a 48 kHz, two-channel stream.
- The hardware mixer reported `Speaker [on]`, with no master mute and
  `Auto-Mute Mode Disabled`.

The kernel log contained the following error for **both** Cirrus CS35L41
amplifiers:

```text
Failed waiting for CS35L41_PUP_DONE_MASK: -110
```

It appeared during the boot and repeated while the failure was active, at
approximately 15:08, 15:18:38, 15:19:32 and 15:19:46. `-110` is a timeout:
the kernel driver waits for each amplifier to report that its power-up
sequence has completed, but the `PUP_DONE` condition is not observed.

The same boot also shows the expected initialization before the failure:
SOF firmware 2.14.1.1 booted, both CS35L41 devices loaded their Cirrus
firmware and calibration, and both amplifiers bound to the Realtek codec.
There was no evidence of missing `sof-firmware`, a missing ALSA card,
`sof_probe_work failed`, or an amplifier short-circuit error.

### Interpretation

The reproduced failure is below PipeWire's routing and volume controls. Audio
data reaches the codec/PCM path, but both physical speaker amplifiers fail to
complete their power-up handshake. This explains why the system can show an
active stream and a healthy speaker sink while the laptop remains silent.

The leading hypothesis is an intermittent power-state, ACPI/EC, firmware or
kernel-driver interaction affecting the CS35L41 amplifier startup sequence.
The exact trigger is still unknown; suspend/resume, a prior Windows restart,
display changes, docking, headphone events and other power transitions remain
to be correlated with future captures. The evidence does not currently point
to a PipeWire profile-selection problem or to absent SOF firmware.

When the failure was not active, the same machine reported the same valid
`sof-hda-dsp` card and both amplifiers binding successfully. The earlier
warning below remains relevant but is not, by itself, proof of the cause:

```text
cs35l41-hda ...: Reset line busy, assuming shared reset
```

The observed `speaker_outs=0` together with one `line_out` classified as
`speaker` is recorded for comparison, but is not yet established as the cause:
the current session's speakers were reported to be working.

### Workaround test: `firmware_autostart=0` — 2026-09-02

The workaround documented for the ASUS Zenbook UX3405MA was tested on this
UX8406CA by installing:

```text
options snd_hda_scodec_cs35l41 firmware_autostart=0
```

After reboot, the module parameter was active (`N`, the sysfs representation
of `0`) and both amplifiers bound with `FW EN: 0`. The kernel nevertheless
continued to report `PUP_DONE_MASK: -110` for both amplifiers at approximately
15:36:59, 15:37:00 and 15:37:20. The workaround therefore did not prevent the
failure on this model.

The temporary configuration was disabled and the system was rebooted again.
The parameter is now back at `Y` (`1`), both amplifiers load the speaker
protection firmware with `FW EN: 1`, and the timeout still appears at
approximately 15:39:50. No speaker-protection override remains active.

The same boot records an additional clue for this machine:

```text
CS35L41 Bound - SSID: 10431C43, BST: 1, VSPK: 1, CH: L, FW EN: 1, SPKID: 0
CS35L41 Bound - SSID: 10431C43, BST: 1, VSPK: 0, CH: R, FW EN: 1, SPKID: 0
```

The right amplifier has `VSPK: 0` while the left has `VSPK: 1`. This is a
useful ACPI/GPIO lead, not a confirmed root cause; the UX8406CA's `10431C43`
configuration is different from the `10431A63` configuration in the
documented UX3405MA workaround.

### Post-update validation — 2026-09-08

The first boot after updating to Linux `7.2.3-arch1-3` and Omarchy `4.0.3-1`
completed with both CS35L41 amplifiers loading their `10431C43` firmware and
binding with `FW EN: 1`. No `PUP_DONE_MASK: -110` or `PDN_DONE_MASK` timeout
appeared in the boot journal. The right amplifier still reported `VSPK: 0`,
so this is a clean-boot observation rather than confirmation that the
intermittent failure is fixed. Suspend/resume and other power transitions
still need to be tested before changing the investigation status.

### Reproduced after update — 2026-09-22

The failure recurred on the newer Omarchy/kernel environment:

```text
Kernel running: 7.2.5-3-omarchy
Omarchy: 4.0.4-1
Boot: 2026-09-21T09:54:03-06:00
```

The first timeout in this boot appeared at `09:54:08`, during the initial
graphical session startup, for both amplifiers:

```text
Failed waiting for CS35L41_PUP_DONE_MASK: -110
```

The same error recurred on 2026-09-22 at 09:45:07, 09:56:51, 10:16:32,
10:17:28, 10:24:51, 10:26:20, 10:27:21, 10:32:52, 11:37:46, 11:38:49
and 11:40:48. The current boot has no recorded suspend/resume transition, so
this capture shows that the failure was already present from system startup,
not first introduced by a later resume from suspension.

The audio device remained logically available: SOF firmware 2.14.1.1 and both
CS35L41 firmware images loaded, `/proc/asound/cards` exposed `sof-hda-dsp`, and
the analog playback PCM remained `RUNNING`. This matches the earlier failure
signature: the audio path is active at the software level while both physical
speaker amplifiers fail their power-up handshake.

The installed `linux` package was reported as `7.2.3.arch1-3`, while the
running kernel identified itself as `7.2.5-3-omarchy`; both values are recorded
to make the validation reproducible.

### Latest inspection — 2026-10-19

Running kernel `7.2.8-9-omarchy`, Omarchy `4.0.5-1`, PipeWire `1:1.6.9-1`,
WirePlumber `0.5.18-1`, and `sof-firmware 2026.09.2-1` were inspected after
booting at 13:09:48 (America/Mexico_City).

- SOF now reports firmware **2.15.0.1**, compared with 2.14.1.1 in September.
- Both CS35L41 amplifiers load their `10431C43` firmware and calibration with
  `FW EN: 1`; `firmware_autostart` remains `Y`.
- The left/right values remain `VSPK: 1` / `VSPK: 0`, and the shared-reset
  warning remains. Neither observation alone proves a failure.
- No `PUP_DONE` or `PDN_DONE` timeout occurred in the journal inspected around
  13:20. The internal Speaker sink exists, is unmuted, and was `SUSPENDED`
  when queried; no audible playback test was performed.
- No suspend/resume transition was recorded in the inspected boot.

The reviewed Omarchy audio patches contain CS35L41 firmware resource/error
handling cleanup, but no identified fix for this machine's intermittent
power-up timeout. A related October report for UX3405MA/SSID `10431A63`
correlates the same symptom with a preceding Windows session. That is a useful
future test condition, not a diagnosis or a patch for UX8406CA/`10431C43`.

### User-assisted playback and suspend validation — 2026-10-19

After the initial inspection, the user confirmed audible internal-speaker
playback, then confirmed that audio remained functional after both the idle
playback test and a suspend/resume test. The journal records `s2idle` entry
at **13:36:39** and exit at **13:40:12** (America/Mexico_City), on the same
`7.2.8-9-omarchy` boot. A follow-up kernel-log inspection at **13:45** found
no `PUP_DONE` or `PDN_DONE` timeout and no matching CS35L41 failure/error.
The earlier statements about untested playback and suspension describe the
initial inspection only and are superseded by this follow-up.

**Result: playback, idle recovery and one suspend/resume cycle passed.**
Several subsequent reboots also passed, as recorded below. Separate left/right
channel verification, repeated cycles, additional boots and Windows-to-Linux
transitions have not been validated here. This provides
a successful functional baseline for the updated kernel/firmware combination,
but does not isolate a particular fix or establish that the intermittent
failure is permanently resolved. Keep the issue open for longer-term validation.
See the [update audit](revalidation-2026-10-19.md) for exact patch references
and remaining physical tests.

### User-reported reboot validation — 2026-10-19

After the playback, idle and suspend/resume tests above, the user restarted
the laptop and confirmed that the internal-speaker audio continued to work.
The user later confirmed that audio continued to work after **several
reboots**; the exact count was not supplied. This extends the initial
one-reboot report. The exact
reboot time, post-reboot kernel version and amplifier journal were not
independently captured for this follow-up; the clean logs through 13:45
belong to the earlier boot.

The issue remains open because the failure is intermittent. This result does
not establish a permanent fix or identify which update changed the behavior.

### Confirmed recurrence after reboot — 2026-10-19, 15:11

The user reported speaker silence after another reboot. Read-only validation
at **15:11:29–15:11:36 America/Mexico_City** confirmed the same amplifier
failure signature on running kernel **`7.2.8-9-omarchy`**. The boot began at
**15:09:32**. Both CS35L41 amplifiers logged the following at **15:10:12**
and again at **15:10:39**:

```text
Failed waiting for CS35L41_PUP_DONE_MASK: -110
```

SOF firmware **2.15.0.1** booted, both amplifiers loaded their `10431C43`
speaker-protection firmware and calibration, and both bound with `FW EN: 1`.
The left/right `VSPK: 1/0` values remain unchanged. ALSA still exposes
`sof-hda-dsp`. PipeWire selects the internal Speaker sink as default, unmuted
at 100%; the ALSA Speaker controls are also on at 100% for both channels.
At capture time there were no active playback streams, the sink was
`SUSPENDED` and the playback PCM was `closed`; no new playback test was
started during this validation.

**Conclusion: the same low-level amplifier fault has recurred on the updated
kernel**, consistent with the user's silence report. Earlier successful
playback and reboots remain valid observations, but do not demonstrate a fix.
No audio service was restarted and no mixer or system setting was changed.
This capture does not establish a causal link to the earlier VMD BIOS test.

### Historical factor comparison — 2026-10-19

A [109-boot comparison](audio-factor-analysis-2026-10-19.md) found a higher
observed timeout proportion with an initially online AC adapter (30/64)
than offline (9/45). Both groups contain failures. USB keyboard presence
also varies, but does not show a consistent independent effect across kernels.
All 39 timeout boots logged their first fault before any recorded suspension.
The current 15:18 boot has no timeout through approximately 15:23; the user
confirmed sound, with charging and detached keyboard observed in that session.
These observations do not establish causation or statistical randomness.

### Targeted keyboard-at-start observation — 2026-10-19, 16:09

The user reported failure when starting with the keyboard on the lower screen,
then recovered audio when starting without it. The 16:00:02 boot enumerates
the USB dock keyboard and logs the same timeout for both amplifiers at
16:00:06 and 16:00:28. The 16:01:30 boot has no matching USB keyboard
enumeration or amplifier timeout through inspection at 16:09. Both boots
use `7.2.8-9-omarchy` and initially report AC online. The current state is
detached keyboard, AC online, battery full at 100%.

This supports repeating a keyboard-at-start comparison with power and boot
method held constant. It does not yet establish causation. See the
[targeted comparison and protocol](audio-factor-analysis-2026-10-19.md#targeted-keyboard-follow-up--2026-10-19-1609).

### Keyboard-present repeat passed — 2026-10-19, 16:25

The user then started with the keyboard connected and confirmed audible
speaker output. The 16:21:42 boot (`3fb43cee42c2457ea6f669001bb15a9d`)
uses `7.2.8-9-omarchy`, initially reports AC online and enumerates the dock
keyboard before both amplifiers bind. At 16:25:11 the dock state is `docked`,
AC is online and battery full at 100%, with no amplifier timeout logged.
This is a counterexample to the keyboard-at-start condition reliably causing
the fault, including under the same initial AC status and kernel as the
16:00 failure. A conditional interaction remains unproven; the trigger is
still unresolved.

### Root-cause investigation — 2026-12-06

**Kernel `7.3.6` does not fix the fault.** Boot `b6efb658` (2026-12-05 01:03,
`7.3.6-11-omarchy`) logged the timeout on both amplifiers. The current boot
`b36ef6a2` (2026-12-06 13:22) is clean so far.

#### A timing signature at codec init separates failing from clean boots

The journal still holds kernel logs for 20 boots from 2026-11-14 onwards:
7 failing and 13 clean. They were compared using the kernel's own timestamps
(`_SOURCE_MONOTONIC_TIMESTAMP`; `short-monotonic` is skewed for early lines).
The measured interval runs from the right amplifier's `CS35L41 Bound` line to
`hda_dsp_hdmi_build_controls`:

| Group | Interval | Boots |
|---|---|---|
| Failing | **0.391–0.403 s** | 7 / 7 |
| Clean | **0.443–0.453 s** | 13 / 13 |

The two ranges do not overlap; the gap is about 50 ms. Probe, `Reset line
busy`, wmfw load, calibration and bind match to within a few milliseconds.
AC state, dock keyboard and the previous boot's shutdown type are mixed
across both groups. No kernel message is unique to either group. Raw table:
[`data/audio-codec-init-timing-2026-12-06.txt`](data/audio-codec-init-timing-2026-12-06.txt).

The only 50 ms-granular wait in that window is `alc294_hp_init()`
(`sound/hda/codecs/realtek/alc269.c`). It runs once at boot, starts the
ALC294 headphone depop sequence, and polls coef `0x58` index `0x01` bit
`0x80` (busy) in 50 ms steps. Clean boots wait one step. Failing boots read
"not busy" at once, which suggests the codec's analog section is in a
different power state at probe time.

**Conclusion:** the outcome is decided at codec initialization, before any
playback, and before the CS35L41 driver tries to power up the amplifiers.
The fault is therefore not a race inside the CS35L41 driver. The trigger is
on the ALC294 / board-power side.

#### Proposed mechanism (partly inferred)

- `BST: 1` is `CS35L41_EXT_BOOST`. `cs35l41_hda_property.c` has no entry for
  `10431C43`, and the ACPI `_DSD` has no boost properties. The timeout comes
  from the external-boost branch of `cs35l41_global_enable()`, called from the
  PREPARE playback hook.
- The amplifiers take their clock from the codec: the PLL uses BCLK as input
  and the serial port runs as clock consumer. The PLL must lock on the
  ALC294's I2S clock before `PUP_DONE` can assert.
- Upstream already documents this failure mode for another laptop (a Yoga
  Slim 7 fixup in `alc269.c`): the codec stops clocking I2S, and the
  amplifiers then fail to power up.
- Both amplifiers fail within about 200 ms of each other, which points to a
  shared input: the codec's I2S clock or the external VSPK/VBST rail. SPI
  access, firmware download and calibration work, so the amplifiers' digital
  side is healthy.
- The bad state persists for the whole boot, in one case for about 3 hours,
  across runtime suspends of the codec and amplifiers. That fits a power or
  clock state set at power-on (board/BIOS/EC) better than soft driver state.
- The earlier AC-adapter and keyboard correlations may be indirect effects of
  that power-on state.

**Confidence:** high that the failure is fixed at codec init, on the
ALC294/board side. Medium that the missing input is the I2S BCLK; a missing
external VSPK/VBST rail tied to the same analog power state is the
alternative.

**Not proven:** codec coefficients and amplifier registers were not read
(that needs root or writes to `hwC0D0`). ACPI tables were not decompiled
(root-only; `iasl` is not installed), so the CSC3551 `_DSD` GPIOs and any
EC/`_PSR` link to the amplifier rail were not checked. Upstream maps
`1043:1c43` to `ALC245_FIXUP_CS35L41_SPI_2` (labelled UX8406MA) and has no
merged fix. The same error is reported, unresolved, for UX8406MA (Launchpad
bug 2115928) and for UX3405MA ([kernel bug 218991](https://bugzilla.kernel.org/show_bug.cgi?id=218991),
linked to rebooting from Windows).

#### Experiments to confirm (next failing boot, before any reload)

1. As root, read ALC294 coef `0x58` index `0x01`, plus coefs `0x10`, `0x46`
   and `0x6f`, with `hda-verb` on `/dev/snd/hwC0D0`. Dump the CS35L41 IRQ
   status registers and `PLL_CLK_CTRL` through regmap debugfs. Compare with a
   clean boot. PLL not locked means the BCLK is missing; VP/VBST brownout bits
   mean the rail is missing.
2. Test headphones. If they fail too, the codec's analog power is missing. If
   they work, the cause is the amplifier clock or the VSPK rail.
3. Force a codec re-init (`echo 1 > /sys/class/sound/hwC0D0/reconfig` as
   root, or rebind SOF). Recovery means codec soft state; no recovery means a
   board rail.
4. If step 1 shows a codec clock or coef difference: write a local `alc269.c`
   fixup for `1043:1c43`, modelled on the Yoga Slim 7 one, that keeps pin
   `0x17` on a DAC that stays powered or forces the I2S coef. A cheaper first
   test is `power_save=0` for `snd_hda_intel`.

### Failing-boot capture — 2026-12-09

Boot `0ef53776` (12:13:31, kernel `7.3.6-15-omarchy`, AC online, keyboard
detached) started silent. Both amplifiers logged the timeout at boot and on
every later playback. The previous boot `1270e132` (11:51) also failed.
**Both boots measured 0.398 s on the codec-init interval**, inside the
failing range, so the timing signature now matches 9 of 9 failing boots.
Raw captures: [`data/audio-failing-boot-2026-12-09/`](data/audio-failing-boot-2026-12-09/).

**CS35L41 registers read with root during playback, compared with a working
boot** (`18d8b750`, 13:07, same kernel, tone audible, no timeout). Both
amplifiers behave alike; values shown for `.0`:

| Register | Failing boot | Working boot | Reading |
|---|---|---|---|
| `PWR_CTRL1` 0x2014 / `PWR_CTRL2` 0x2018 / `PLL_CLK_CTRL` 0x2C04 | `1` / `0x3001` / `0x430` | identical | Same configuration: global and amplifier enable, external boost, PLL referenced to BCLK at 3.072 MHz |
| `IRQ1_RAW_STATUS3` 0x10098 | `0x20000011` | `0x2000000f` | **PLL locked (bit 1) only on the working boot; PLL unlock (bit 4) asserted on the failing boot** |
| `IRQ1_RAW_STATUS1` 0x10090 | `0x40406001` | `0x41406001` | Power-up state (bit 24) reached only on the working boot |
| `IRQ1_STATUS1` 0x10010 | `0x01400001` | `0x00400001` | Failing boot: `PUP_DONE` latched later and never cleared, because the driver had already given up after 100 ms |
| `IRQ1_STATUS3` 0x10018 | `0x2000003f` | `0x2000002f` | PLL-unlock event latched only on the failing boot |

The amplifiers are configured identically in both boots. On the failing
boot their PLL has no BCLK to lock onto, so power-up cannot complete within
the driver's 100 ms poll, and the driver aborts before unmuting.

**Correction:** ALC294 processing coefficients read through the codec's hwdep
device returned `0xffffffff` (coefex node `0x58`) and `0x0000` (all 128 of
vendor node `0x20`) on **both** the failing and the working boot. That
reading method does not work under SOF on this machine and provides no
evidence either way. The idea that `alc294_hp_init()` reads `-1` on failing
boots is therefore unverified; it remains only one possible explanation of
the 50 ms difference.

**Headphones also fail.** With wired headphones (Sonos Ace, 3.5 mm) the jack
was detected and PipeWire switched to the Headphones sink. The headphone pin
was unmuted (`0x00`), the DAC powered (`D0`), the PCM `RUNNING`. The user
heard only hiss that rose when playback started, never the tone, including
with a YouTube video. The headphone path does not involve the CS35L41
amplifiers. The analog output is powered; the audio signal does not reach it.

**Recovery attempts in the same boot, all failed:**

| Attempt | Result |
|---|---|
| Codec `reconfig` through sysfs | Refused: `Codec reset is not supported with ASoC` |
| `s2idle` suspend/resume (~8 s) | Amplifiers reset and reloaded firmware; timeout and missing PLL lock persisted |
| Unbind/rebind of the whole SOF device `0000:00:1f.3` | DSP, codec and both amplifiers probed again without errors; same timeout, PLL still unlocked, headphones still silent |

#### Revised conclusion

- The CS35L41 amplifiers are **not** the cause. They fail identically after
  a full reset, and the headphones, which bypass them, fail too.
- The fault is in the **ALC294's digital output side** (or the HDA link
  feeding it). Normal widget verbs work: jack detection, pin control, mute,
  power states. But no audio signal reaches the analog headphone output, and
  no I2S bit clock reaches the amplifiers (PLL unlocked), hence the `-110`.
- The state is set at power-on and survives `s2idle` and a complete reload
  of every audio driver. It is not recoverable from software in the running
  boot, so no automatic recovery service is possible with what is known.
  Whether a full power-off clears it more reliably than a warm reboot is
  still untested.

Next steps:

1. Working-boot comparison: **done** (table above). On each silent boot,
   run `sudo scripts/ux8406ca-audio-capture failing` before anything else;
   the PLL bit in `IRQ1_RAW_STATUS3` is the quick confirmation.
2. Record whether each failure follows a reboot or a cold power-on, and
   whether the next cold power-on recovers.
3. Report upstream (alsa-devel, Realtek/Cirrus HDA maintainers, kernel
   bugzilla) for `1043:1c43`: on some boots the ALC294 delivers neither
   headphone audio nor I2S clock to the CS35L41s, from power-on, surviving
   s2idle and a full SOF rebind.

### External reports and interference review — 2026-12-09

**Same symptom on related ASUS models (all ALC294/ALC245 + 2× CS35L41 SPI):**

| Report | Model / SSID | Pattern | Outcome |
|---|---|---|---|
| [alsa-devel, Aug 2026](https://ratatoskr.run/alsa-devel/2026/08/17368731/t) | Zenbook 14 UX3405CA, `10431A63` | `PUP_DONE -110` on both amps at every power-up, also across suspend | **Fixed by BIOS UX3405CA.314 → .315** (2026-01-21); the reporter withdrew a proposed longer driver timeout |
| [linux-on-zenbook-duo](https://github.com/JowiAoun/linux-on-zenbook-duo) | Zenbook Duo UX8406MA | Amps "sometimes" time out after a Windows session with Fast Startup | User workaround: disable Fast Startup (`powercfg /h off`), shut down instead of restart between systems |
| [Linux Mint forum, Aug 2025](https://forums.linuxmint.com/viewtopic.php?t=451297&start=20) | Zenbook 14 UX3405MA, `1043:1a63` | Intermittent `PUP_DONE -110`, dual boot | Full shutdown from Windows instead of restart; Fast Startup off |
| [openSUSE forum, Jun 2025](https://forums.opensuse.org/t/no-internal-sound-sound-over-hdmi-works-internal-and-external/185593) | Zenbook 14 UX3405MA | "Most of the time" fixed by a reboot, later permanent | Unresolved |
| [kernel bug 218991](https://bugzilla.kernel.org/show_bug.cgi?id=218991) | Zenbook 14 UX3405MA | Linked to restarting from Windows | No fix identified |

No maintainer diagnosis or merged kernel fix exists for any of them. No report
mentions headphones or the amplifier PLL. `ai-cain/zenbook-duo-ux8406ca-linux`
reproduces this repository's own notes and is not an independent report.

**ASUS firmware:** the newest UX8406CA BIOS is **315** (2026-09-10, EZ Flash
package only; notes list CVE fixes, nothing about audio). This machine runs
**313**. The newest Windows drivers are Realtek Audio 6.0.9828.1
(2025-05-26) and Cirrus SmartAMP 23.26.47.809 (2024-09-03).

**Could this repository's workarounds interfere?** No evidence, and the timing
rules it out within a boot: on the 2026-12-09 failing boot the codec was set
up at 12:13:32.06 and the outcome is already visible at 12:13:32.66 (the
0.398 s signature), while the first repository component started at
12:13:36.56, after login. The workarounds touch only the detachable keyboard's
HID interface, Hyprland monitor rules and backlight sysfs; none uses the HDA
link, the SPI bus or the codec. The udev rule only sets hidraw permissions.

**Could disabling Intel VMD interfere?** Unlikely. VMD remaps only NVMe root
ports; the audio controller (`00:1f.3`) and the SPI amplifiers are not behind
it. Timing cannot exclude it: VMD was turned off around 2026-08-21 and the
silence was first noticed 2026-09-01, and Linux cannot boot with VMD on here,
so a direct test is not available. The UX3405MA openSUSE report shows the
same failure on a system with VMD present.

**Windows never fails.** This matches the other reports: the Windows
Realtek/Cirrus drivers initialize the codec themselves. Their correlation is
the reverse direction (Windows Fast Startup or restart, then Linux fails).
Whether the failing boots here followed a Windows session has not been
recorded.

Recommended next steps, in order:

1. Record, for each failing boot, whether Windows ran just before and whether
   Fast Startup is enabled; disable Fast Startup and shut down (not restart)
   when switching systems.
2. Consider updating the BIOS to 315 with EZ Flash, given the UX3405CA
   precedent. Suspend BitLocker in Windows first; keep the LUKS passphrase at
   hand. Afterwards, watch for recurrence.
3. Report upstream only if the failure persists on BIOS 315 with Fast Startup
   off.

### Windows-restart reproduction on BIOS 315 — 2026-12-09

The user updated the BIOS to **UX8406CA.315** (dated 2026-09-09). The first
boot on 315 (`9cf7df37`, 13:34) had working audio and the clean timing
signature (0.453 s). The user then restarted into Windows, played videos
there with working audio, used **Restart** in Windows and returned to Linux:

- Boot `af183448` (14:10): both amplifiers logged `PUP_DONE_MASK: -110` at
  14:10:06, two seconds into the boot, and on every playback afterwards.
- Codec-init timing: **0.398 s**, the failing value (now 10 of 10 failing
  boots).
- Capture during a test tone: `IRQ1_RAW_STATUS3` `0x20000011` on both
  amplifiers, PLL unlocked, identical to the earlier failing boot. Raw data:
  [`after-windows-restart-bios315.txt`](data/audio-failing-boot-2026-12-09/after-windows-restart-bios315.txt).
- Windows Fast Startup state: not yet checked.

**Conclusions:**

- **BIOS 315 does not fix it** on this model, unlike the UX3405CA case.
- **A warm restart from Windows into Linux reproduces it on demand**, matching
  the UX8406MA and UX3405MA reports. Windows itself never fails because its
  Realtek/Cirrus drivers initialize the codec fully. Linux under SOF does not
  reset the codec (`Codec reset is not supported with ASoC`), so whatever
  state the Windows driver leaves in the ALC294 survives a restart, where the
  codec stays powered, and blocks its output.
- This also explains the intermittency: failing boots are the ones that follow
  a Windows session (or another bad boot) without a power cycle. Earlier
  "random" failures were not tagged with the previous OS, so this cannot yet
  be confirmed retroactively.

Next tests to settle the trigger:

1. ~~From this failing state, shut down completely, then boot Linux.~~
   **Done 14:21: audio returned.** Boot `8c85d5fc` has no timeout and the
   clean timing signature (0.449 s). A full power-off clears the state.
2. **Done 14:38: Windows → Shut down → Linux works.** The user played video
   in Windows, shut it down and booted Linux: audio worked, boot `9a269b5c`
   has no timeout, timing 0.448 s, and the capture shows the PLL locked
   (`IRQ1_RAW_STATUS3` `0x2000000f`). Raw data:
   [`after-windows-shutdown-bios315.txt`](data/audio-failing-boot-2026-12-09/after-windows-shutdown-bios315.txt).
3. Not needed. Windows reports Fast Startup unavailable because hibernation is
   disabled (`HiberbootEnabled = 1` in the registry, but inactive), so
   Windows "Shut down" is already a full power-off and Fast Startup played no
   part in either test.

**Result: the trigger is a warm restart from Windows into Linux.**

| Path into Linux | Result |
|---|---|
| Windows → Restart → Linux | **Fails** (`-110`, PLL unlocked, headphones silent) |
| Windows → Shut down → Linux | Works |
| Failing Linux boot → Shut down → Linux | Works (recovers) |
| Failing Linux boot → s2idle, or SOF unbind/rebind | Still fails |
| Working Linux boot → Restart → Linux (15:39, boot `509abcb3`, 22 s gap) | Works, no timeout |

**Workaround:** to switch from Windows to Linux, use **Shut down** in Windows
and power on again, not Restart. If Linux starts silent, shut down fully
(not restart) and power on.

Still open:

- One Linux → Restart → Linux cycle passed. Whether such a cycle can ever
  fail on its own needs more repetitions; earlier failures were not tagged
  with the previous OS.
- Which codec state the Windows driver leaves behind. A diagnostic boot with
  the legacy HDA driver (`snd_intel_dspcfg.dsp_driver=1`), which can reset
  and reconfigure the codec, after a Windows restart would show whether a
  full codec reset is enough. That driver loses the digital microphones, so
  it is a one-boot experiment, not a workaround.
- An upstream report (Realtek/SOF HDA maintainers): on `1043:1c43`, after a
  Windows warm restart the ALC294 delivers no audio or I2S clock under SOF,
  and SOF cannot reset the codec to recover.

## Reproduction data to capture

When the speakers are silent, record whether the failure followed any of these
events: suspend/resume, display or HDMI connection, keyboard docking or
undocking, headphone insertion, Bluetooth connection, volume/mute changes,
or a system update. Also record whether headphones, Bluetooth audio and the
microphone still work.

Run the following before restarting audio or rebooting, then review the output
for machine-specific identifiers before sharing it:

```bash
date --iso-8601=seconds
uname -r
omarchy version
pacman -Q omarchy linux hyprland bluez pipewire pipewire-audio pipewire-alsa pipewire-pulse wireplumber sof-firmware alsa-ucm-conf
wpctl status
wpctl get-volume @DEFAULT_AUDIO_SINK@
pactl list sinks short
aplay -l
cat /proc/asound/cards
journalctl -k -b --no-pager | rg -i 'sof|hda|snd|cs35l|speaker|audio'
journalctl --user -b --no-pager -u pipewire -u pipewire-pulse -u wireplumber
```

For this particular failure, also capture the low-level runtime state before
restarting audio or rebooting:

```bash
wpctl inspect @DEFAULT_AUDIO_SINK@
pactl list short sinks
pactl list sink-inputs
cat /proc/asound/card0/pcm0p/sub0/status
amixer -c 0 scontents
```

If the audio menu is available, Omarchy's documented **Update > Hardware >
Audio** reload is a useful diagnostic. Record whether it restores the speakers;
do not treat a successful reload as a confirmed fix until the failure and the
recovery are repeated.

## Related documentation

- [Omarchy troubleshooting manual](https://omarchy.org/manual/troubleshooting/): documents reloading the Audio subsystem and checking Omarchy speaker tuning.
- [Omarchy issue #6110](https://github.com/basecamp/omarchy/issues/6110): documents total Arrow Lake audio loss caused by missing `sof-firmware`; the current UX8406CA does not match that failure because its firmware and ALSA card are present.
- [Linux CS35L41 driver source](https://codebrowser.dev/linux/linux/sound/soc/codecs/cs35l41-lib.c.html): shows the `PUP_DONE` polling performed during amplifier power-up and the timeout path that emits this error.
- [Related ASUS Zenbook UX3405MA report](https://www.mail-archive.com/ubuntu-bugs%40lists.ubuntu.com/msg6280840.html): reports the same `PUP_DONE_MASK -110` symptom in a different Zenbook model, associated with amplifier power/ACPI initialization. It is related evidence, not a confirmed diagnosis for the UX8406CA.
- [Related post-hibernation CS35L41 report](https://discuss.kde.org/t/after-hibernation-only-left-channel-have-sound/37622): documents a similar amplifier timeout after a power-state transition on other hardware.
- [Linux for ROG Cirrus amplifier guide](https://asus-linux.org/guides/cirrus-amps/): documents general CS35L41 initialization and ACPI issues on related ASUS hardware, but does not document this UX8406CA intermittent failure.

No confirmed model-specific fix was identified in the 2026-10-19 review.
The September reproductions remain valid evidence; the clean September and
October boots do not supersede them. Repeat playback and power-transition
tests before closing this intermittent issue.
