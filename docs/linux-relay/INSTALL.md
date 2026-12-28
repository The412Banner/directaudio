# DirectAudio for the Linux Steam client (relay build)

This is the driver for games that run under **Valve's ARM64 Proton inside a Linux
runtime on Android** - Bannerlator's linuxfs session with the native Steam client -
where the game process is a glibc process and cannot touch Android's audio
libraries itself.

Two pieces, both required:

| piece | what it is | where it runs |
|---|---|---|
| `aarch64-unix/winedirectaudio.so` + the two PE shells | the Wine `mmdevapi` driver, glibc build, **no AAudio inside** | in the game, inside the Linux rootfs |
| `directaudio-relay` | a small bionic program that owns the AAudio output and microphone streams | on the Android side, under the app's uid |
| `module-directaudio-native-sink.so` | **the Steam client's DirectAudio**: the game driver's AAudio engine as a PulseAudio 13 sink, in-process, one step from Android | in the host's PulseAudio daemon, which must run on the Android side: `load-module module-directaudio-native-sink sink_name=DirectAudio` |
| `module-directaudio-sink.so` *(optional)* | feeds the relay's ring instead, so the client's sound shares the relay's device stream with the games ("shared output") | `load-module module-directaudio-sink socket=<relay socket>` |

They meet over a unix socket. The driver connects, sends its launch config, and
gets back two shared-memory rings: one it fills with mixed game audio, one the
helper fills with microphone audio. The helper plays and records; the driver
keeps doing everything else it always did.

## Which Proton — pick the set by its audio interface

The private `mmdevapi` interface between Wine and this driver is **not versioned**: a
set built for one table loaded into a Wine with the other produces **silence, not an
error**. Two sets ship:

| set | interface | Protons |
|---|---|---|
| `linux-wine11` | classic Wine 11 (`main_loop` + `timer_loop`) — built in ValveSoftware/wine `proton_11.0` | Proton 11.0 (ARM64), Proton Experimental (ARM64), bleeding-edge, GE-Proton 11.x |
| `linux-wine11-systhread` | system-thread mmdevapi (`main_loop_start/stop`, no `timer_loop`) — built in CachyOS/wine-cachyos at 11.0-20261005-slr | Proton-CachyOS 11.0-20260703-slr, 11.0-20261005-slr |

**Do not pick by the Wine version string** — both tables say `wine-11.0`. Pick by the
Proton's own files, once, at launch:

```sh
# 1 = system-thread set, 0 = classic set
nm -D --undefined-only "$PROTON/files/lib/wine/aarch64-unix/winepulse.so" | grep -c PsCreateSystemThread
```

(or `sha256sum dlls/mmdevapi/unixlib.h` when the source is to hand: `fdbed263…` classic,
`0de9fde4…` system-thread; each set's `version.txt` names the hash it was built against).
No match (Proton 10, a future Wine 12) → leave DirectAudio off and let Proton's own audio
run, rather than guess.

## Installing the driver next to Proton (not into it)

Steam verifies and updates its Proton depots, so files added under
`steamapps/common/Proton .../files/lib/wine/` will not survive. Put the driver
in a directory of its own and point Wine at it:

```
<somewhere>/directaudio/lib/wine/aarch64-unix/winedirectaudio.so
<somewhere>/directaudio/lib/wine/aarch64-windows/winedirectaudio.drv
<somewhere>/directaudio/lib/wine/i386-windows/winedirectaudio.drv
```

and set, for the game process:

```
WINEDLLPATH=<somewhere>/directaudio/lib/wine
```

Wine searches `WINEDLLPATH` entries with the per-arch subdirectories appended,
so both the PE shell and the unixlib are found there. In Bannerlator's runtime
the natural place to export it is the `bannerlator-proton` compatibility-tool
wrapper, which every Proton launch goes through.

## Selecting the driver

`mmdevapi` only tries the drivers named in the registry (or its built-in
`pulse,alsa,oss,coreaudio` list, which does not know about this one). Set, in the
game's prefix:

```
wine reg add "HKCU\Software\Wine\Drivers" /v Audio /d directaudio /f
```

Under Proton the prefix is `compatdata/<appid>/pfx`; run the command with that
prefix as `WINEPREFIX` using Proton's own `bin-arm64/wine`, or write the key from
the wrapper before it hands off to Proton.

## Running the helper

```
directaudio-relay --socket <path> [--mic-fifo <fifo path>] [--mic-control <file>] [--log]
```

- Run it **under the app's uid**, the way the app already runs its PulseAudio
  daemon. Android checks `RECORD_AUDIO` against the calling uid, so a helper
  started any other way can play but cannot record.
- Start it **before** the game: the driver asks "is a helper there?" once, when
  Wine picks an audio driver, and falls back to unavailable if not.
- The socket path must be reachable from inside the Linux rootfs. Bannerlator
  binds the app's files directory and its runtime directory into the session at
  their own paths, so any socket under either works unchanged on both sides.
- The helper serves any number of game processes; each gets its own streams.
  It exits on `SIGTERM`; a game exiting tears down that game's streams only.

## A microphone for the Steam client itself (`--mic-fifo`)

The driver gives a **game** a microphone, because a game runs under Wine and
DirectAudio is Wine's audio driver. The **Steam client** is a native program
that never touches Wine: it reads its microphone from PulseAudio, and the
bundled PulseAudio has no Android input module, so friends voice chat sees
"No input devices detected". The helper closes that gap with one flag:

```
directaudio-relay --socket <path> --mic-fifo <fifo path>
```

It writes the captured microphone into that named pipe as
**raw PCM, `s16le`, `48000` Hz, `1` channel (mono)**, always that format: when the
device grants the input at another rate (a Bluetooth headset mic is often
16 kHz) the helper resamples, so the rate PulseAudio is told is always the rate
the bytes really are. Load the matching source in PulseAudio:

```
load-module module-pipe-source source_name=DirectAudioMic file=<fifo path> format=s16le rate=48000 channels=1
set-default-source DirectAudioMic
```

**Who owns the pipe: the reader.** `module-pipe-source` creates the FIFO when it
loads and refuses to load if the path already exists, so the helper never
creates it; it waits for the path to appear and opens it. Two consequences for
a host (both device-proven 2026-09-20): delete a pipe left over from an earlier
session *before* starting the PulseAudio daemon, and start the helper any time,
before or after, since it simply waits. Running the helper without PulseAudio,
against a reader of your own, means making the pipe yourself with `mkfifo`.

**Do not debug the daemon as root.** A PulseAudio started by hand as root leaves
root-owned files under the app's PulseAudio directory, and the app's own daemon
then dies with EACCES on every launch until they are removed. Use `su` to the
app's uid.

**One microphone, every consumer.** There is a single input stream in the helper
and every consumer gets a copy of every block: each game's capture ring and the
pipe. In-game voice and Steam voice chat are different features and only one of
them transmits at a time, so the same mic reaching both is the expected
behaviour, not a conflict. The mic is hot while at least one consumer wants it:
a game between its first capture Start and its last capture voice going away,
the pipe while a reader is connected *and draining*. When PulseAudio suspends an
idle source it stops reading; the helper notices the pipe staying full for two
seconds, releases its share of the mic (the OS recording indicator goes off), and
probes with short silent writes until the source wakes up again. A reader that
closes the pipe is waited for again.

**What to expect in the log** (`logcat -s DA-Relay:I`): `mic-fifo: <path> ready`,
then `mic-fifo: reader connected` when the module loads, then `mic start (mic-fifo
wants it, N consumer(s))` / `mic stop` as consumers come and go.

## Switching the microphone off during a session (`--mic-control`)

```
directaudio-relay --socket <path> --mic-control <file>
```

Optional; without it the mic behaves as above. With it, the helper reads the file
every 100 ms. A `1` as the first byte means the mic may run; anything else, or no
file at all, means it is off. Off stops the shared input stream (the OS recording
indicator goes off) and gives zeros to any game or pipe still reading; switching
back on restarts it for whoever still wants it. The host app writes the file from
its own mic switch. The log shows `mic enabled=0` / `mic enabled=1` at start and on
every change. (From DroidDeck, [#1506](https://github.com/Droid-Deck/DroidDeck/pull/1506)
by Kurt Himebauch.)

## Surround sound (`--speakers-control`, `BANNER_AUDIO_DIRECT_SPEAKERS`)

```
directaudio-relay --socket <path> --speakers-control <file>
BANNER_AUDIO_DIRECT_SPEAKERS=<speaker mask>          # in the game's environment
```

Both optional; without them every game is stereo, as before. Speakers are named by one bit mask
from end to end: Windows' `dwChannelMask`, which is also AAudio's channel mask. `3` is stereo,
`63` is 5.1 and `1599` is 7.1.

- **The game** is told what `BANNER_AUDIO_DIRECT_SPEAKERS` says when it starts: its endpoint's
  mix format, its physical speakers, and the layout of its ring. That never changes while the
  game runs, since games size their own output from it once.
- **The device stream** follows the file, a decimal mask that the host app keeps at what Android
  renders on the current output (`Spatializer.canBeSpatialized` answers that, for example). The
  helper watches its folder and reads it again when it is written; replace it with a rename. No file, or
  anything that is not a mask, means stereo.
- **When they differ** the helper folds once, at the very end: ITU -3 dB for what a stereo output
  has no speaker for, and the soft-knee limiter after the fold.

A game's stream opens in stereo, and is reopened with the file's speakers when the game first
plays something that stereo cannot place. A game that only fills the front pair therefore keeps
the stereo low-latency stream however many channels it opened. If Android refuses the speakers
asked for (they need Android 12L), the helper logs it and folds to stereo. If it opens nothing at all, the
helper keeps the stream it has and tries again every two seconds.

Mixing versions is safe: an older helper answers a surround game with a stereo ring, and an older
driver is served one.

## Telling the driver where the helper is

```
BANNER_AUDIO_DIRECT_RELAY=<the same socket path>
```

Unset, the driver looks for `$XDG_RUNTIME_DIR/directaudio-relay`.

## Everything else is unchanged

All `BANNER_AUDIO_DIRECT_*` knobs mean what they mean in the in-process build:
`_PERF`, `_ADAPTIVE`, `_DECAY`, `_MS`, `_MAXMS`, `_BF`, `_MBF`, `_EXCLUSIVE`,
`_WATCHDOG`, `_STALL_MS`, `_DECAY_*`, `_LOG`, `_PERIOD_MS`, `_MINPERIOD_MS`, and
the live-config mailbox `_RUNTIME` (the helper watches the file; it must be a
path the helper can read on the Android side). **`BANNER_AUDIO_DIRECT_MIC=1`**
exposes the capture endpoint exactly as before: the helper opens the input
stream (`VOICE_COMMUNICATION` preset) when the game connects and makes it hot on
the game's first capture start.

One thing is different: there is one extra hand-off, the ring. The helper's
callback pulls a burst from it, so the driver keeps two bursts queued (about 8 ms
on a 192-frame device) on top of the AAudio buffer the presets control, and the
helper raises that if a callback ever finds the ring short. `get_latency` reports
the sum, so a game that sizes its own buffers from it still sees the truth.

## Proving it is running

- Helper side: `logcat -s DA-Relay:I` shows `hello from <exe>`, then `open: buffer
  ... ring target ...`, then `capture open` / `capture start` for the mic.
- Game side: the session log carries `DirectAudio: relay: connected - ...`.
- The game process's `/proc/<pid>/maps` shows `winedirectaudio.so` and **no**
  `libaaudio.so` (it is in the helper's maps instead). The AudioFlinger track is
  owned by the helper's pid.

## The Steam client's own sound: `module-directaudio-native-sink`

Load it in the daemon's `default.pa` and make it the default sink:

```
load-module module-directaudio-native-sink sink_name=DirectAudio performance_mode=1 volume=1.0
set-default-sink DirectAudio
```

Arguments (all optional): `buffer_ms` (device buffer to start with, default 12, never below two
bursts), `max_ms` (growth ceiling, default 100), `ring_ms` (queue kept ahead of the device,
default 12, never below two bursts), `adaptive=1`, `decay=0` (shrinking the device buffer after a
quiet spell probes below what works and can click - leave it off for a client that plays menus),
`limiter=1`, `watchdog=1`, `performance_mode` (0 none, 1 low latency, 2 power saving),
`control_dir=<dir>` (Android volume link, below; off when not given).

**Android volume link (`control_dir`).** With it, the sink's volume and mute follow Android's
media volume through three small files the host app keeps in that directory: it writes
`volume.state` as `<level> <max> <muted>` (for example `9 15 0`), and the sink writes
`volume.request` (`<level>`) or `mute.request` (`0`/`1`) when a client such as the Steam
client changes them, for the host to apply to Android. The sink checks `volume.state` every
100 ms (every 16 ms for a moment after a change, so a held volume key steps smoothly), offers
`max + 1` volume steps, and leaves its own gain at full because Android applies the media volume
itself. (From DroidDeck, [#1621](https://github.com/Droid-Deck/DroidDeck/pull/1621) and
[#1704](https://github.com/Droid-Deck/DroidDeck/pull/1704) by Kurt Himebauch.)

**Sleep.** While PulseAudio has the sink suspended (the host suspends it with its session, or
`module-suspend-on-idle` does after a quiet spell), the sink
stops its AAudio stream, which releases Android's audio wake lock so the device can sleep; it
starts the stream again when playback resumes. (DroidDeck
[#1220](https://github.com/Droid-Deck/DroidDeck/pull/1220), Kurt Himebauch.)

**A stream that never comes back.** The watchdog reopens a stream whose sound callback stops for
a second. If three reopens in a row bring no callback (seen after a long device sleep), the sink
logs `no data callback after 3 stream recoveries; restarting the audio host` and **exits the
PulseAudio daemon**, so the host app must start the daemon again when it exits unexpectedly.
(DroidDeck [#2396](https://github.com/Droid-Deck/DroidDeck/pull/2396), Max.)

The module logs what it opened, every buffer change the engine makes, a 10-second settle line and
a 30-second underrun summary, so a session log shows what the device granted (a 20 ms burst means
Android gave a legacy stream; the two-burst floor then makes the device buffer 40 ms).

Keep a plain AAudio sink as a fallback the daemon can load if this one fails to open the stream
(`.nofail` / `.ifexists` in `default.pa`), so the client is never left without a sink.
