# Speaker audio: historical factor comparison — 2026-10-19

Read-only review of 109 retained Linux boots, from 2026-08-18 through the
current 2026-10-19 session. Collection ended around 15:23 America/Mexico_City.
All 109 boots include CS35L41 binding messages. **39 boots contain the known
amplifier timeout; 70 do not.** No new playback, reboot, power change or dock
transition was performed by the agent.

The per-boot observations are saved in
[data/audio-boot-factors-2026-10-19.json](data/audio-boot-factors-2026-10-19.json).

## What the observations mean

- A failure is a kernel `Failed waiting for CS35L41_PUP_DONE_MASK` or
  `PDN_DONE_MASK` message. Each boot counts once, regardless of repeated
  errors or whether one or both amplifiers report them.
- "No timeout" means no matching error in the retained journal, **not
  confirmed audible playback**. Short sessions or sessions without playback
  can miss a latent fault. The current boot was still in progress.
- Power classification is the kernel's first `AC Adapter [AC0] (on-line)`
  or `(off-line)` message. It is an initial detection, not a measurement at
  the first failure or a complete history of power changes. It does not
  establish whether the battery was actively charging, full or charge-limited.
- Keyboard classification is USB `0b05:1bf2` enumeration before the first
  CS35L41 binding message. This is a proxy for the keyboard on its pogo-pin
  dock during initialization, not a continuous record of its physical position.
  "Not detected" does not independently prove physical absence.
- Boot timestamps in the dataset are journal wall times at the first kernel
  version message. Initialization intervals use monotonic timestamps to avoid
  clock-adjustment artifacts. These times can differ from `uptime -s`.

## Power: an association, not a sufficient explanation

| Initial AC adapter report | Boots with timeout | Boots without timeout | Timeout proportion |
|---|---:|---:|---:|
| Online | 30 | 34 | 30/64 = 46.9% |
| Offline | 9 | 36 | 9/45 = 20.0% |

The observed proportion is about 2.3 times higher in the online group.
This is a descriptive association in these logs, not a causal effect or a
prediction of the next boot. Both groups contain failures and non-failures.

The distribution also changes substantially with kernel/date. Within each
kernel, the initial-power comparison is:

| Kernel | Online: timeout / boots | Offline: timeout / boots |
|---|---:|---:|
| `7.1.8-arch1-3` | 1/23 | 2/17 |
| `7.1.9-arch1-2` | 9/12 | 4/12 |
| `7.2.3-arch1-3` | 7/11 | 0/3 |
| `7.2.5-3-omarchy` | 12/16 | 2/9 |
| `7.2.8-9-omarchy` | 1/2 | 1/4 |

The association remains visible in several later kernels, especially
`7.2.5-3-omarchy`, but not consistently across all kernels. Repeated boots
on the same machine are not independent experiments: firmware/EC state,
preceding OS, reboot sequence, updates and diagnostic interventions can all
confound the result. The September `firmware_autostart=0` experiment is also
part of this historical sample; it was not a controlled power comparison.

## Keyboard: neither necessary nor sufficient

| USB keyboard before amplifier binding | Boots with timeout | Boots without timeout | Timeout proportion |
|---|---:|---:|---:|
| Detected | 33 | 47 | 33/80 = 41.3% |
| Not detected | 6 | 23 | 6/29 = 20.7% |

This crude association is weaker evidence than it first appears. Both power
and kernel/date vary across the groups. On `7.2.5-3-omarchy`, the comparison
is 12/21 with the keyboard detected versus 2/4 without it; on
`7.1.9-arch1-2`, it is 9/17 versus 4/7. Those comparisons do not support a
consistent independent keyboard effect. The current kernel has only one boot
without USB detection, so it cannot establish an effect either.

Most importantly, failures also occurred without the dock keyboard being
enumerated, and many boots with it enumerated had no timeout. Physical
placement or a dock-related interaction remains testable, but is not a
necessary or sufficient explanation in the retained observations.

Combined counts, using the same initial proxies:

| Initial AC report | USB keyboard before binding | Timeout / boots |
|---|---|---:|
| Online | Detected | 25/44 |
| Online | Not detected | 5/20 |
| Offline | Detected | 8/36 |
| Offline | Not detected | 1/9 |

These are observational groups, not results of a randomized four-condition
experiment. There are too few comparable observations to isolate an
interaction between power and the keyboard.

## Today's sequence on `7.2.8-9-omarchy`

All dates below are 2026-10-19, America/Mexico_City. USB presence refers to
initial enumeration before amplifier binding, not necessarily when the user
pressed the power button.

| First kernel journal time | Initial AC report | USB keyboard detected | Amplifier timeout | Audible playback evidence |
|---|---|---|---|---|
| 13:09:48 | Offline | Yes | None | User confirmed playback, idle recovery and one resume |
| 13:56:15 | Offline | Yes | None | Earlier user report covers several successful reboots, without individual boot IDs |
| 15:03:22 | Online | Yes | None | No individually attributed playback confirmation |
| 15:10:09 | Online | Yes | Both amplifiers, first at 15:10:12 | User reported silence; independently confirmed matching fault |
| 15:14:09 | Offline | Yes | Both amplifiers, first at 15:14:14 | Fault confirmed by journal; no separate audible test recorded |
| 15:18:20 | Offline | No | None through approximately 15:23 | User explicitly confirmed sound works in this current boot |

At **15:21:58**, the current boot reported `AC0/online=1`, battery
`Charging`, 95%; at **15:23:02**, `Charging`, 96%, and the keyboard helper
reported `detached`. The user then confirmed audible output. Thus **audio can
work with the charger connected and battery charging, with the keyboard
separated**. The initial offline message cannot be used to describe the
power state of this entire boot. The logs reviewed do not establish when
external power became available.

The preceding failed boot initially reported offline. Therefore disconnecting
power did not reliably prevent the fault in that sequence. Likewise, the
13:09 playback-confirmed boot demonstrates that the docked keyboard can coexist
with working audio.

## Other factors and limits

- In **all 39 timeout boots**, the first matching fault precedes any recorded
  suspend entry in that boot. Suspend is not required to trigger this fault.
  The first timeout occurred about **0.84–30.05 seconds after the first
  amplifier binding**, which points investigation toward initial amplifier
  activation rather than requiring a later resume. It does not identify a cause.
- The same firmware/left-right `VSPK: 1/0` initialization was seen in today's
  passing and failing boots. That asymmetry alone does not separate outcomes.
- The fault existed before today's VMD test. That test is not required for
  the defect to occur; a state carried over from BIOS/Windows remains an
  untested possibility for individual sequences.
- Historical battery percentages, actual charging state at failure, charger
  model/port, power profile, cold versus warm boot and preceding Windows state
  are not adequately recorded here. They cannot be reconstructed from today's
  live sysfs state. No claim of statistical randomness is justified.

## Targeted keyboard follow-up — 2026-10-19, 16:09

A later user report described the fault returning with the keyboard on the
lower screen at power-on, followed by working audio when starting without it.
Read-only journal inspection at 16:09 supports that sequence:

| First kernel journal time | Boot ID | Initial AC report | USB dock keyboard enumerated | Timeout | Audible evidence |
|---|---|---|---|---|---|
| 15:51:34 | `5886a5cc6ae04fccb45d88f1e275b88b` | Online | No | None in retained boot | No separately attributed playback confirmation |
| 16:00:02 | `eea69cbaf9f84f589e4ea1a58231acf7` | Online | Yes | Both amplifiers at 16:00:06 and 16:00:28 | User reports fault with keyboard on screen |
| 16:01:30 | `57a5b80321394c7ab047cc232efb8390` | Online | No | None through inspection at 16:09 | User reports audio recovered after starting without keyboard |

All three use `7.2.8-9-omarchy`; the same `10431C43` firmware is enabled
with `FW EN: 1` and left/right `VSPK: 1/0`. At 16:09:24, the current session
reports dock `detached`, AC online, battery `Full`, 100%. This is connected
to external power but not actively charging at capture time.

This strengthens the keyboard-at-start hypothesis for this particular
sequence while reducing the initial-AC and kernel differences between the
last two boots. It is not a controlled or replicated result: exact shutdown
versus restart method, continuous charger state, time powered off and preceding
firmware/EC state were not recorded. USB enumeration also cannot establish
whether the physical keyboard was present at the instant the power button
was pressed. The user supplies that physical-placement observation.

These three later boots are a separate follow-up, not part of the frozen
109-boot dataset or its aggregate counts above. Historical counterexamples
still show that the docked keyboard is not sufficient for failure, and that
failure can occur without USB dock enumeration.

For the next series, hold external power, kernel, previous OS and boot method
constant and alternate **without keyboard / with keyboard / without keyboard /
with keyboard**. Keep the keyboard in the selected position from before
power-on through the playback check. Use a full shutdown and the same wait
(e.g. 20 seconds) each time; this standardizes the procedure without claiming
to clear EC state. Keep VMD disabled. After login, play the same brief sample
at the same comfortable volume before moving the keyboard, then record the
boot ID, USB state, AC/battery state, audible result and amplifier journal.
A boot without playback confirmation is not a functional pass.

## Keyboard-on-screen repeat — passed on 2026-10-19, 16:25

The user reported starting with the keyboard connected and retaining audible
speaker output. Read-only inspection at **16:25:11 America/Mexico_City**
confirmed the following in boot `3fb43cee42c2457ea6f669001bb15a9d`:

- First kernel journal timestamp: **16:21:42**, `7.2.8-9-omarchy`.
- Initial AC adapter online; USB dock keyboard `0b05:1bf2` enumerated before
  both amplifier binding messages at 16:21:43.
- Dock helper reports `docked`; current AC online, battery `Full`, 100%.
- Both amplifiers bind with `FW EN: 1` and the same left/right `VSPK: 1/0`.
- No `PUP_DONE` / `PDN_DONE` timeout through the inspection; user confirms sound.

**Result: starting with the docked keyboard does not reliably reproduce the
fault**, even with initial AC online and the same kernel as the 16:00 failure.
This weakens the keyboard-only explanation. It does not exclude a conditional
interaction or establish randomness. The exact shutdown wait and continuous
power state were not independently verified, so this is a successful repeat
of the keyboard-present condition, not proof that every proposed test step
was followed. This fourth follow-up boot is outside the frozen 109-boot dataset.

## Next useful comparison

The strongest measured lead is initial external-power status, but both
power and keyboard should be tested with the same kernel and settings:

| Condition | External power | Keyboard on lower panel |
|---|---|---|
| A | Disconnected | No |
| B | Disconnected | Yes |
| C | Connected | No |
| D | Connected | Yes |

Repeat each condition several times, interleaving their order. Keep charger
port/model, previous OS and restart method constant; test cold starts as a
separate series. Record boot ID, AC online, battery status/percentage, USB
dock state and power profile both before restarting and after login. Use the
same brief playback test and inspect amplifier errors each time. Record any
power or keyboard transition before playback; do not infer it from boot-time
messages. Leave VMD in the working disabled configuration during this series.

Until that comparison exists, the evidence supports **an observed association
with initial AC status, no isolated keyboard effect, and an intermittent
amplifier-initialization fault whose trigger remains unresolved**.

## Reproduction of the historical extraction

The review grouped JSON journal entries by `_BOOT_ID`, using kernel records
for the following message patterns:

```text
Linux version
AC Adapter [AC0]
Failed waiting for CS35L41_PUP_DONE_MASK
Failed waiting for CS35L41_PDN_DONE_MASK
idVendor=0b05, idProduct=1bf2
CS35L41 Bound
PM: suspend entry
```

The timeout, binding and USB intervals in the accompanying dataset are seconds
from the kernel's monotonic clock. `dock_first_s` is the first matching USB
enumeration in that boot; `keyboard_usb_before_amplifier_binding` compares it
with the first binding. A null timestamp means no matching retained entry.
No-timeout boots must not be relabeled as playback passes without user or
playback-test evidence.
