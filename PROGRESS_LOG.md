# DirectAudio — Progress Log / Checkpoint

## 2026-12-06 — directaudio-linux-v1.2.0 RELEASED (main, not Latest)

- User 2026-12-06 ~17:15 EST: "do all 3" (test on device, merge, release).
- Merged feat/bring-home-dd-fixes into main by fast-forward: main 3d8d8f2 (backup
  refs/backup/20261206/main-before-bring-home-dd-fixes = d74ea903; diff vs the CI-tested 63f5159c = PROGRESS_LOG only).
- Release-cut commit d13152e4 (README + AUTHORS: linux-v1.2.0). Tag directaudio-linux-v1.2.0 (annotated) -> d13152e4.
  linux.yml run 47710733223 (tag push, headSha d13152e4) GREEN incl. release; main runs 47710701220 (d13152e4),
  47710647704 + ci.yml 47710647687 (3d8d8f2, all 6 driver legs) GREEN.
- Published 17:35 EST: 4 zips + SHA256SUMS.txt (all OK). Released module-directaudio-native-sink.so (7e9f2a90...)
  and directaudio-relay (d3d1c6a7...) are byte-identical to the device-tested builds. Driver sets = same driver
  code as linux-v1.1.0 (0 diff in directaudio.c/Makefile*/headers), rebuilt.
- Title + notes set by hand (what changed with credits, tested / not tested). The workflow made it Latest; Latest put
  back on directaudio-v1.4.1 (nothing reads Latest; DroidDeck pins tag + sha256).
- Open: DroidDeck can now drop its vendored sink copy + microphone-toggle.patch and pin directaudio-linux-v1.2.0
  (DroidDeck PR = user word). proton-wine layer branches still pin v1.3.2. Branch feat/bring-home-dd-fixes kept
  (delete = user word).

## 2026-12-06 — DroidDeck fixes brought home + docs refresh (feat/bring-home-dd-fixes, CI green, device-tested on the Pocket FIT)

- Why: user 2026-12-06 ~17:00 EST, "start" on items 1+2 of the DirectAudio audit: (1) the README was out of date
  (Wine 10/11 only, v14 layer list, "a single device"); (2) the DroidDeck team had improved its own copies of the
  native sink and the relay helper (Droid-Deck/DroidDeck tools/directaudio, vendored from 52aedbf), and those fixes
  never came back here.
- Licence check: every DroidDeck file involved carries SPDX LGPL-2.1-or-later (the sink directory has its own
  LGPL COPYING; tools/aaudio-sink/android-volume.h too), so they fit this LGPL-2.1 repo. Credit in each commit,
  README, INSTALL.md and AUTHORS.
- Built on feat/bring-home-dd-fixes (off main d74ea90), one commit per change:
  df9c092 native sink reports its real buffer (#1094, Max/maxjivi05);
  f776b49 stops output while suspended so the device can sleep (#1220, Kurt Himebauch/xXJSONDeruloXx);
  4f539e1 optional control_dir= Android volume bridge + pulse/android-volume.h (#1621/#1704, Kurt; header taken at
  3fd96621, before DroidDeck stripped its comments);
  d633701 exit the audio host after 3 stalled recoveries (#2396, Max; applied to the commented source, no fuzz);
  e3f271c relay --mic-control <file> (#1506, Kurt; DroidDeck's microphone-toggle.patch applied cleanly);
  d1a31cc docs (README, INSTALL.md, AUTHORS).
- Proof so far: with comments removed, pulse/module-directaudio-native-sink.c == DroidDeck main's copy except the
  include path; pulse/android-volume.h code == DroidDeck's; the relay == this repo's 52aedbf relay + DroidDeck's
  patch (relay/pulse/proto unchanged here since 52aedbf). Game driver (directaudio.c) NOT touched.
- Wine 12 facts used in the README: proton-wine wine-12-rc1 dlls/mmdevapi/unixlib.h sha256 0de9fde4 == CachyOS
  (proton_11.0-cachyos-20261005); 14.1 = fdbed263 (wine11); wine-12-rc1 pins this repo at 8c55b13 (v1.4.1) with
  WINE_MMDEVAPI_SYSTEM_THREADS. v19 layer branches pin 21010855 (v1.3.2, Wine 11) / 6f95a98 (Wine-10 port of
  v1.3.2); the layer workflow checks out submodules recursive, so v19 layers carry v1.3.2.
- CI linux.yml run 47708203848 (workflow_dispatch, headSha 63f5159c asserted) GREEN: relay, sink, unixlib
  linux-wine11, unixlib linux-wine11-systhread = success, release skipped (no tag). Sink log: only warnings are the
  2 known PulseAudio atomic.h int-conversion lines (build.sh documents them), none from the new code. Artifacts
  checked: native sink has control_dir / volume.state / "restarting the audio host" / suspend + resume lines, relay
  has --mic-control / "mic enabled=%d" / "session toggle"; version.txt source 63f5159c, protocol v1; relay ==
  libdirectaudiorelay.so. sha256 native sink 7e9f2a90..., relay d3d1c6a7....
- 17:19 EST PRE-TEST PASSED on the Pocket FIT (no game; /sdcard/Download/da-test/pretest.sh): Bannerlator's own
  PulseAudio 13 daemon (com.tencent.ig files/pulseaudio, run as root in a temp dir) + the CI-built native sink
  (sha256 7e9f2a90..., == artifact) loaded by a ctypes libpulse client (da-test/pactl.py). Results: module loads;
  AAudio stream opens (12 ms buffer, 4 ms burst, low-latency, SCHED_RR); control_dir: volume.state "10 15 0" ->
  sink volume 43690 (10/15), 16 steps; client volume 0.5 -> volume.request "8"; host "12 15 0" -> 52428; client
  mute -> mute.request "1"; suspend -> state SUSPENDED + log "suspended; output stopped"; resume -> "resumed";
  10 s stats 0 ring underruns, 0 xruns; unload clean. (Bannerlator's bundled module-null-sink fails to load:
  needs libpulse.so.0 - unrelated.)
- NEXT (17:2x EST): game test in Bannerlator: da-test/sinktest.sh (DiRT Showdown benchmark, Container-1 audio
  set to PulseAudio for the run, native sink loaded into Bannerlator's live daemon, game stream moved onto it,
  volume/mute/suspend/resume, then everything restored: .container from backup, module file + test dir removed).
  Then relay --mic-control test standalone.
- 17:20 + 17:24 EST GAME RUNS in Bannerlator (test build 4473012c, Proton 11.0-14.1 v19): Container-1 = DiRT exits
  at load (C1 has no OpenAL32.dll); Container-3 = DiRT reaches D3D11/DXVK swapchain but sits at 0 fps for 3 min. In
  BOTH, Wine never connected to Bannerlator's PulseAudio daemon (pulse.log: only the test client) - a Bannerlator
  PulseAudio-routing question, not this repo. Inside the live daemon the native sink loaded and the volume link,
  mute, suspend and resume passed again. Containers restored byte-identical (sha checked), module + test dir +
  shortcut removed, 0 FATAL/ANR.
- NEXT: real playback through the native sink without a game: pactl.py "play" (440 Hz float tone via pa_stream,
  suspend at 5 s, resume at 8 s) into Bannerlator's PulseAudio 13 binaries run privately (as in the pre-test).
- 17:30 EST PLAYBACK TEST PASSED (da-test/playtest.sh, Bannerlator's PulseAudio 13 binaries run privately, native
  sink as the only sink): 14 s 440 Hz float tone via pa_stream with suspend at 5 s / resume at 8 s -> sink RUNNING
  while playing, SUSPENDED in between, "suspended; output stopped" / "resumed", 11.2 s of audio written in 14 s,
  after 10 s: ring underruns 0, stream xruns 0. AudioFlinger: the sink's AAudio track (fast, float, 48 kHz, 576
  frames) Active=yes state A while playing, Active=no state S while suspended, no other active track = the wake
  lock can drop (#1220 proven at Android level).
- 17:30 EST RELAY --mic-control TEST PASSED (da-test/mictest.sh, relay run as root, fifo reader): control 1 = 289920
  bytes/3 s (48 kHz mono s16), 0 = 0 bytes + "mic stop (session toggle)", 1 again = 289920, file removed = 0,
  without --mic-control = 289920 (unchanged behaviour). Logcat 0 crashes in the test window (3 hits were xsu
  echoing my own grep).
- Not tested: #2396 host restart (needs a stream whose callback never comes back); #1094 only seen as the
  reported latency (24 ms = ring target + device buffer), no Steam client A/B.
- User 2026-12-06 ~17:15 EST: "do all 3" = test, merge, release directaudio-linux-v1.2.0.
- Found, not done (other repos): proton-wine layer branches still pin v1.3.2 (bump = layer rebuild + release).
- Resume: clone /root/src/directaudio (Pocket FIT), branch feat/bring-home-dd-fixes.

## 2026-11-30 — v1.4.1 RELEASED (Latest): version resource on the i386 driver, builds pinned

- User 2026-11-30 ~20:1x EST: "2" (merge, release, update Bannerlator). Merged fix/pe-version-label into main by
  fast-forward (backup refs/backup/20261130/main-before-pe-version-label = 52aedbf; diff vs the tested CI build
  8771c39e = PROGRESS_LOG + README only). Release commit 8c55b13 (README -> v1.4.1).
- Tag directaudio-v1.4.1 (annotated bacb9a5) -> 8c55b13. ci.yml run 46551630580 GREEN (6 builds + release), published
  20:18:29 EST, not draft / not prerelease, now Latest (was directaudio-linux-v1.1.0; DroidDeck pins its tag + sha256,
  Bannerlator bundles files, nothing reads Latest). Title + notes set by hand (what changed, why, what was tested).
- Verified the 6 zips: 18 files; 6 unixlibs byte-identical to v1.4.0; 12 PE files identical to v1.4.0 except the
  build timestamp; the 6 i386 PEs carry FileVersion 1.4.1.0.
- Next: Bannerlator bundle bump (fix/av-false-positives).

## 2026-11-30 — fix/pe-version-label: version resource on the i386 driver, Wine trees pinned (branch, CI pending, NOT device-tested)

- Why: Bannerlator VirusTotal work (user 2026-11-30 "do 1, clean up the audio drivers"). Per-file scan of the
  Bannerlator 3.3.0-line APK: all 7 bundled i386 winedirectaudio.drv flagged by Symantec ML.Attribute.HighConfidence;
  the two Wine 10 i386 builds also by Cynet "Malicious (score 100)" + TrendMicro-HouseCall Trojan.Win32.VSX.PE04CAN.
  The aarch64 (ARM64X) drivers: 0.
- Evidence (VirusTotal, 19:1x EST): the same 7 i386 files with a VERSIONINFO appended (code + data sections
  byte-identical) = Symantec only (Wine 10: 3 -> 1). Wine's own i386 winepulse.drv from the Proton 10.0-4 v19 layer
  (unlabelled, scanned the same evening) = the same 3 (Cynet, Symantec, TrendMicro-HouseCall); winealsa.drv = 6.
  So these hits are about unlabelled 32-bit Wine audio drivers in general, not DirectAudio's code. Symantec stays
  (false-positive report to Symantec is the only route).
- Built fc4ee50: ci.yml pins each leg to the proton-wine commit the v1.4.0 release was built from (run
  37768572853: proton_10.0 2b202af3, ge-proton11-bionic 763bbcd5, proton_11.0-cachyos-20261005 1c4a733d; proton_10.0
  has moved 22 commits since) and checks it; after the strip, the i386 PE gets the resource
  (tools/pe-version/winedirectaudio.rc.in + add_versioninfo.py copied from Bannerlator; version from git describe:
  directaudio-v1.4.1 -> 1.4.1.0, untagged -> 1.4.0.<n>). The aarch64 PE and the unixlib are untouched. linux.yml
  (directaudio-linux-* sets) not changed.
- Driver source is unchanged since v1.4.0 (directaudio.c, Makefile.in, headers: 0 diff).
- Next: dispatch ci.yml on the branch, compare every artifact with the v1.4.0 release zips (expect identical except
  the i386 .rsrc), VirusTotal the new i386 files. Merge / directaudio-v1.4.1 release / Bannerlator bundle bump
  (assets + known-builds.txt) = user word.
- Resume: clone /root/src/directaudio (Elite), branch fix/pe-version-label.
- CI ci.yml run 46548697111 (headSha 8771c39e asserted) GREEN 6/6 (release job skipped: no tag). Compared with the
  v1.4.0 release zips: 6 aarch64-unix .so byte-identical; all 12 PE files identical in every section except the build
  timestamp (file header + one 4-byte copy in .rdata); the 6 i386 PEs carry the added .rsrc (FileVersion 1.4.0.5).
  The pinning works. VirusTotal of the 6 new i386 files running.
- VirusTotal of the 6 CI i386 files (20:04 EST): Wine 10 sdk28/sdk35 = 2 (Symantec ML + TrendMicro-HouseCall
  Trojan.Win32.VSX.PE04CAN), the 4 Wine 11 = 1 (Symantec). Across all scans: Cynet flags every unlabelled Wine 10 i386
  build (3/3, incl. a fresh rescan 19:19 EST) and none of the labelled ones (4/4) -> cleared. TrendMicro-HouseCall is
  inconsistent (labelled: 2 clean, 2 flagged; unlabelled rescan: timeout) -> not cleared. Symantec flags every i386
  build, labelled or not, incl. Wine's own winepulse.drv -> only a vendor false-positive report can clear it.
  Net: Wine 10 i386 3 -> 2, Wine 11 unchanged at 1. Merge / release = user word.
- User 2026-11-30 ~20:1x EST: "2" = merge, release directaudio-v1.4.1, update Bannerlator. Before the merge: device
  swap test on the Elite (Bannerlator 3.2.2 pubg flavor, Container-1, Proton 11.0-14.1 v19): the layer's i386 driver
  replaced by the CI wine11-sdk28 labelled build (sha256 1df21918..., FileVersion 1.4.0.5); a 32-bit test program plays
  a 2 s tone through winmm and records whether winedirectaudio.drv is loaded and its FileVersion.
  RESULT 20:12 EST: PASSED. result.txt: bits 32, waveOutOpen/prepare/write 0, played yes in 2011 ms,
  winedirectaudio.drv loaded (C:\windows\system32), FileVersion 1.4.0.5; logcat DirectAudio "open: buffer 576 frames
  (12 ms) burst 144 ... perf 12 sharing req=1 got=1"; no FATAL; wine_debug.log no audio errors. Original driver
  restored (c94cdad1), test files removed, Bannerlator stopped. DEVICE-PROVEN (Elite, Wine 11 i386).

## 2026-10-08 — linux-v1.1.0: `module-directaudio-native-sink`, DirectAudio for the Steam client itself

The relay build gave games DirectAudio; the Steam client's own sound still went PulseAudio →
`module-directaudio-sink` → relay → AAudio, one hop MORE than a plain AAudio sink, under the name
DirectAudio. The user asked for the client to get the real thing in the same release, not later.

- **`pulse/module-directaudio-native-sink.c`** (new): the relay helper's per-client output engine
  (`open_output` with the two-burst floor, `out_cb` with prime / fade / ring-grow / xrun-grow /
  decay-with-floor, error-callback reopen on a fresh stream, stall watchdog) on a ring allocated in
  the daemon's own process, fed by module-directaudio-sink's non-blocking half-burst producer; plus
  the driver's soft-knee limiter (`DA_KNEE` 0.75) on the way out. No socket, no second process, no
  40 ms proot margin: the ring floor is two bursts or `ring_ms` (12). Engine changes made on the
  AAudio thread are narrated by the IO thread (no logging in the callback). `decay` defaults off.
- `pulse/build.sh` builds both sinks and asserts the native one links libaaudio and the relay one
  does not; `linux.yml`'s sink job ships both in `directaudio-linux-sink.zip`.
- Hosts: run the daemon on the Android side (both apps already do), load this as the default sink,
  keep a plain AAudio sink as a `.nofail` fallback, and offer `module-directaudio-sink` as "shared
  output". The DroidDeck PR that takes everything from this release does exactly that.
- Device-test owed: Pocket FIT + an AYN Thor (20 ms bursts) before the DroidDeck 0.3.2 cut.

## 2026-10-08 — v1.4.0 + directaudio-linux-v1.0.0: the relay build lands on main, a third mmdevapi ABI, DroidDeck's field fixes come home

Until now the relay build lived only on `feat/linux-relay-mic` (never released), the system-thread
ABI port only on `feat/wine11-systhread-abi` (used inside the CachyOS bionic layers, never released),
and DroidDeck had vendored the relay helper and fixed it on its own (PR Droid-Deck/DroidDeck#338 by
MaxsTechReview: prime before playing, fade on an underrun instead of clicking, one consumer per
ring, 40 ms starting target that survives reopens, a device buffer of at least two bursts). The
Steam-client sink module existed only in DroidDeck. Three apps, three copies.

- **Merged:** `feat/linux-relay-mic` (7 commits, fast-forward) and `feat/wine11-systhread-abi`
  (clean merge; `#ifdef WINE_MMDEVAPI_SYSTEM_THREADS` in `directaudio.c`).
- **`directaudio-relay.c`** = DroidDeck's `tools/directaudio-relay/directaudio-relay.c` as of
  org main `679948e` (their e4727e9 import + the #338 fixes), taken whole.
- **`pulse/module-directaudio-sink.c`** (+ `config.h`, `ltdl.h`, `build.sh`): DroidDeck's post-#338
  sink (half-burst poll timer instead of a futex wait, IO thread at nice -16, `MIN_AHEAD_MS` 40,
  `buffer_ms` 24). `da_relay_proto.h` is byte-identical in all three places; protocol stays v1.
- **The CachyOS silence gap, found today:** both DroidDeck CachyOS tags (`cachyos-11.0-20260703-slr`
  and `-20261005-slr`) carry wine-cachyos with the system-thread `mmdevapi/unixlib.h`
  (sha256 `0de9fde4…`), not Valve's `fdbed263…` the relay driver was built against. DroidDeck's
  launch gate only checks `wine --version` major == 11, so CachyOS passed and loaded a driver with
  the wrong call table → silence. Not device-tested yet; the headers are unambiguous.
- **CI:** `ci.yml` is now 3×2 (`wine11`, `wine11-systhread` via `proton_11.0-cachyos-20261005`,
  `wine10`) → 6 bionic zips on `directaudio-v*`. `linux.yml` is a matrix (`linux-wine11` in
  ValveSoftware/wine `proton_11.0`, `linux-wine11-systhread` in CachyOS/wine-cachyos `2ce6b44caa6`
  with `-DWINE_MMDEVAPI_SYSTEM_THREADS`), each leg refusing a tree whose `unixlib.h` does not hash
  to its claimed table and asserting the `PsCreateSystemThread` import presence/absence in the
  built `.so`; plus the relay job and a new `sink` job (PulseAudio 13 headers, DroidDeck's
  `libpulse*` to link) → 4 zips + `SHA256SUMS.txt` on `directaudio-linux-v*`.
- **Honesty note for hosts (README):** the relay is DirectAudio's smallest-possible hop for a game
  that cannot touch AAudio; the Steam *client's* sound through the relay is one hop MORE than a
  plain AAudio sink — hosts should default the client to their own sink and call the relay route
  "shared output".
- **Not done here:** the host-side ABI check (DroidDeck `steam-compatibility`, Bannerlator's Linux
  session) that picks the set by `winepulse.so`'s `PsCreateSystemThread` import; a `linux-wine10`
  leg (nothing uses it); the Bluetooth / route-change rate re-derive (still open, roadmap).

## 2026-09-20 — helper: `--mic-fifo`, a microphone for the Steam client itself (branch `feat/linux-relay-mic`)

Requested via the Linux-runtime session with the user's approval. The relay gives a **game** a mic
(Wine → DirectAudio), but the **Steam client** is native and reads its mic from PulseAudio, whose
bundle has `module-aaudio-sink` and no input module - Steam's audio settings show "No input devices
detected". The helper already owns the only Android input stream the uid can open, so it now also
writes that capture into a named pipe for `module-pipe-source`.

- **Format, fixed:** `s16le` / `48000` Hz / mono. A pipe has no clock, so the helper resamples
  (linear, position carried across blocks) whenever the granted input rate differs; PulseAudio is
  never told a rate the bytes are not. Load with
  `module-pipe-source file=<fifo> format=s16le rate=48000 channels=1`.
- **Sharing, deliberate:** the per-client INPUT stream became **one shared stream (`g_mic`)** fanned
  out to every consumer - each game's capture ring (unchanged format/rate contract) and the pipe.
  Hot while any consumer wants it: a game between first capture Start and last voice gone; the pipe
  while a reader is connected *and draining*. A pipe that stays full for 2 s (PulseAudio suspended
  the idle source) releases the mic and is probed with 10 ms silent writes every 250 ms until it
  drains again; EPIPE waits for the next reader. Route-change reopen republishes the new rate to
  every game ring and the FIFO resampler.
- Protocol unchanged (`DA_RELAY_VERSION 1`); driver untouched; CI relay job unchanged.

CI-green (run `35495072125`).

**✅ DEVICE-PROVEN 2026-09-20 (reported by the Bannerlator Linux-runtime session, on the Pocket FIT):**
Steam's Audio page shows a Voice section with *Input Device: Default (DirectAudioMic)* where it had
said "No input devices detected" since the Linux client existed; the helper logged `reader connected`,
`mic start`, then released the mic when PulseAudio's idle source stopped draining, as designed; output
through the sink unaffected. Not yet a voice test (loopback / Steam mic test): "shows a microphone" is
not yet "hears you". Five faults stood in the way, all on the app side (PulseAudio built with
`ac_cv_func_mkfifo=no` so `module-pipe-source` was never built; a 17.0 module in a 13.0 daemon; a
bundle not re-extracted because dev builds freeze versionCode; `module-pipe-source` EEXIST on a
pipe left from an earlier session; and **the helper's `mkfifo` racing the module's** - the helper
won, the module failed). **Fix here: the helper no longer creates the pipe.** The reader owns it:
`module-pipe-source` creates it at load, the helper waits for the path (ENOENT retries like ENXIO)
and opens it. A host must delete a stale pipe before the daemon starts. Also recorded: never run
the daemon as root to debug - a root-owned `.config/pulse` kills the app's own daemon with EACCES.

## 2026-09-19 — relay build: DirectAudio for the Linux Steam client, with the mic (branch `feat/linux-relay-mic`)

**Why.** Bannerlator's Linux runtime runs games on **Valve's ARM64 Proton** (Proton 11.0 / Proton
Experimental, both Wine 11) inside a proot'd glibc rootfs. That game process cannot load bionic's
`libaaudio` - the rootfs's linker does not know bionic, and our shipped `winedirectaudio.so` NEEDs
`libc.so`/`libdl.so`/`libaaudio.so`/`liblog.so` - so the in-process premise is simply unavailable there.
The session binds no `/system` into proot either, so the game cannot spawn an Android helper itself.

**What.** A second build of the same source, `-DDA_RELAY`, with every AAudio call moved into a
small bionic helper the host app starts on the Android side (`directaudio-relay`, one per session, any
number of games). The two meet over a unix socket (`BANNER_AUDIO_DIRECT_RELAY`, default
`$XDG_RUNTIME_DIR/directaudio-relay`) and two shared memfd rings passed as SCM_RIGHTS: render
(game → helper, 48 kHz float stereo, the mixer's output) and capture (helper → game, float stereo at
the granted input rate). A futex word on each ring means neither side polls. `da_relay_proto.h` is the
contract (`DA_RELAY_VERSION 1`, refused on mismatch).

- **Driver side** (`directaudio.c` under `#ifdef DA_RELAY`, ~400 lines): the mixer and all per-voice
  WASAPI code are untouched; `mixer_cb`'s mixing was factored into `mix_block()` (in-process build
  byte-for-byte equivalent) so a pump thread can call it to keep the render ring at the target the
  helper publishes; the capture callback became a drain thread feeding the unchanged
  `capture_fill_voice`; `test_connect` probes the socket; `get_latency` reports ring target + helper
  buffer; the mailbox watcher and the watchdog run in the helper. `da_aaudio_compat.h` supplies the
  AAudio enum names for a build with no AAudio headers.
- **Helper side** (`directaudio-relay.c`, ~700 lines): per client one OUTPUT stream carrying the
  driver's LOW_LATENCY default, adaptive growth on xruns, decay with floor/backoff, route-change and
  transient-error reopen, stalled-callback watchdog and the `BANNER_AUDIO_DIRECT_RUNTIME` mailbox,
  ported as-is; plus a ring-level adaptive step (a callback that finds the ring short raises the
  driver's queue target one burst, ceiling 100 ms; start = 2 bursts). With `BANNER_AUDIO_DIRECT_MIC=1`
  the hello asks for an INPUT stream (`VOICE_COMMUNICATION`), opened at connect and started/stopped by
  `DA_MSG_MIC_START/STOP` exactly when the in-process build would `requestStart/Stop`. A mic the uid
  cannot open is reported in the ack and the driver invalidates its capture endpoint, as before.
- **Cost:** one extra hand-off (the ring, ~8 ms at 192-frame bursts) on top of what the in-process
  build pays. Everything else - AAudio buffer, AudioFlinger's 21 ms - is unchanged.

**Build.** `.github/workflows/linux.yml`: the unixlib + arm64ec/i386 PE shells are cross-built on
x86_64 inside **ValveSoftware/wine `proton_11.0`** (native wine-tools, then `--host=aarch64-linux-gnu`
with llvm-mingw for the PE side, `Makefile.relay.in` = `EXTRADEFS=-DDA_RELAY`, no `-laaudio`), gated by
readelf: glibc `libc.so.6` present, nothing AAudio anywhere. The helper is built with NDK r27d at API 28
with a 16 KB max page size (one binary for every device) and gated the other way (libaaudio present).
ABI fact that makes one build enough: `dlls/mmdevapi/unixlib.h` is **byte-identical** across Valve
`proton_11.0`, `experimental_11.0` and our `ge-proton11-bionic` (md5 `72b616a8…`, checked 2026-09-19).

**Deploying it** (`docs/linux-relay/INSTALL.md`): the three driver files go in a side directory named
by `WINEDLLPATH` (Steam's verify would strip anything added inside the depot), the driver is selected
with `HKCU\Software\Wine\Drivers\Audio=directaudio` in the game's `compatdata/<appid>/pfx`, and the
helper runs under the app's uid before the game starts. Proof it is live: `libaaudio.so` in the
**helper's** `/proc/<pid>/maps`, none in the game's; `logcat -s DA-Relay:I`.

**Status: CI-green, both workflows.** `linux.yml` run `35477434188` (commit `3548a4a7`): unixlib
`winedirectaudio.so` 68,064 B, NEEDED = `ntdll.so` + `libc.so.6` only, zero AAudio symbols (sha256
`415a7c2a…`); PE shells `aarch64-windows` 524,288 B / `i386-windows` 16,384 B; helper
`directaudio-relay` NEEDED = `libaaudio.so liblog.so libdl.so libc.so` (sha256 `c8378e52…`). Three
cross-build fixes were needed on the way, all Valve-tree hygiene, none in the driver: the native
wine-tools configure defaults to 32-bit (`--enable-win64`); Valve does not commit `make_vulkan`'s
output; its committed `server_protocol.h` lags `protocol.def` (`tools/make_requests`), which matters
because the unixlib links against `ntdll.so`. The in-process `ci.yml` run `35477347162` is green on all
four legs after one change: it now copies the two relay headers into the tree on every build, because
makedep resolves every quoted `#include` regardless of `#ifdef`. **Not device-tested.**
Next: local swap test on the Fold/FIT (helper started by hand as the app uid), then the app-side relay
component - and the Linux session's pulse-only audio wiring at `XServerDisplayActivity.java:8660`,
which currently launches the client silent for any other container driver.

## 2026-09-02 — docs: README refreshed to v1.3.2 + the seven supported layers

README was still 1.3.1-era in three places. Status now reads **v1.3.2** (opt-in mic capture). The
"Proton layers with DirectAudio built in" table listed **four** layers off four separate per-layer
release tags; it now lists all **seven** — GE-Proton 11.0-6 / 11.0-5 / 11.0-3, Proton 11.0-2 / 11.0-1
(all `wine11`), GE-Proton 10.0-34 and Proton 10.0-4 (`wine10`) — pointing at the single consolidated
proton-wine release instead, with the DA version each cut carries stated explicitly: stable
`build-bionic-layers-20260830-fontcap` = **v1.3.1**, pre-release `build-bionic-layers-20260901-sdk28-16kb-da132`
= **v1.3.2** (CI-green + binary-verified, NOT device-boot-proven). Hot-swap zip pointer and the
submodule-pin example bumped to `directaudio-v1.3.2`. The ABI paragraph now names 11.0-2 and 10.0-34
in the "one build per Wine major" claim.

No driver code touched.

## 2026-08-31 — v1.3.2: microphone capture (`BANNER_AUDIO_DIRECT_MIC`) — device-proven

Completes the parked capture half. A WASAPI capture endpoint backed by an AAudio `INPUT` stream, gated behind a
new **`BANNER_AUDIO_DIRECT_MIC`** knob (env-read once at process attach, boolean like `_WATCHDOG`; default off).
Unset = byte-identical to the render-only build: `get_endpoint_ids` exposes 0 capture endpoints, every capture op
returns `AUDCLNT_E_DEVICE_INVALIDATED`, no AAudio input is ever touched — so no existing title changes behaviour,
which is the safety mechanism against the GoW/DiRT-3 black screen (an enumerable-but-unopenable capture endpoint
makes them abandon audio init). `=1` exposes one `eCapture` endpoint, capture `create_stream` succeeds, and PCM
flows.

Design mirrors the render mixer, inverted. ONE shared AAudio input (48 kHz / float / stereo,
`AAUDIO_INPUT_PRESET_VOICE_COMMUNICATION` for platform AEC/NS/AGC — weak-linked like `setUsage` for API 26/27),
opened **lazily** on the first capture `create_stream` (so enumeration never opens the mic) and **started** only
on the first `Start` (mic goes hot no earlier than the game records; requestStart is deferred out of `unix_start`
past the `stream->lock` release so `cap->lock` never inverts against the callback's `cap->lock → v->lock` order).
Its data callback is the producer: per registered capture voice it rate-converts (carried fractional position;
a straight copy at 48 kHz, the mix-format path Steam voice uses), folds channels, writes the client sample format,
and drops the oldest frame on overrun. The captured ring reuses the render ring fields (`local_buffer`,
`{lcl,wri}_offs_frames`, `held_frames`, `written_frames`, `getbuf_last`, `tmp_buffer`) with producer/consumer
roles swapped, exactly as winecoreaudio does — so `create_stream`, the per-period `stream->event` the timer loop
already raises, and the vtable are shared. `get_capture_buffer` serves period-sized chunks (linearising a wrapped
chunk via `tmp_buffer`, `zero_bits`-allocated so it is 32-bit-addressable for wow64) and returns
`AUDCLNT_S_BUFFER_EMPTY` until a full period is held; `release_capture_buffer` advances the read side;
`get_next_packet_size` reports a period once one is held. Route-change recovery reuses the mixer's single-flight
reopen pattern (`VOICE_COMMUNICATION` mic + BT headset is a primary use case). Last capture voice gone → the mic
is `requestStop`ped (recording indicator clears) but the stream stays open for reuse. wow64 `get_capture_buffer`
thunk fully wired (data/frames/flags/devpos/qpcpos); native + wow64 vtables and param structs unchanged in shape.
Render path byte-for-byte unchanged when the mic is off.

Config path (must match the app side): `getenv("BANNER_AUDIO_DIRECT_MIC")` in `read_global_config_from_env`,
set in the container/shortcut env like every other `BANNER_AUDIO_DIRECT_*` env knob. NOT a live mailbox key —
endpoint enumeration is a one-time startup event, so a mid-session toggle could not retroactively expose it.

Device-proven (AYANEO Pocket FIT / Adreno 750, Android 14): a real 48 kHz mono-mic recording captured through the
driver, and TF2's in-game Options → Voice "Test Microphone" meter tracking live mic input. Shipped in v1.3.2,
opt-in via `BANNER_AUDIO_DIRECT_MIC=1`; default off stays byte-identical to v1.3.1.

Still open (honest gaps): a real 2-player online voice round-trip (mic → VAC server → second player) is not yet
validated; the input stream's effect on the render latency floor (the item that could knock the output off the
fast path) still needs measuring on device, not assuming; AAudio input open under FEX beyond this device is
unproven; and if `capture_open_stream` fails on a route change the reopen keeps the dead stream (no input
watchdog yet, unlike the render side).

## 2026-08-14 — v1.3.1: live in-game config ("mailbox")

`BANNER_AUDIO_DIRECT_RUNTIME=<file>` opts into live control: a flat KEY=VALUE mailbox (MS/MAXMS/PERF) the host
rewrites while the game runs. A 1 s watcher thread (off the audio path) stats it and, on change, re-reads +
rebuilds the stream via the existing reopen worker -> a setting lands WITHOUT relaunch (~77 ms, inaudible).
Overrides applied at the top of mixer_open_stream so they win over launch config and re-apply on every reopen;
values <=0 / absent keys revert to launch config. Unset = feature off (byte-identical to v1.3.0).

Root-caused + fixed a mailbox PERF bug found on device: da_apply_runtime_overrides set mx->perf = raw 0/1/2, but
the stream needs the AAudio enum (NONE=10/POWER_SAVING=11/LOW_LATENCY=12). A PERF=0 write opened an invalid perf
mode -> data callback stalled -> watchdog reopen loop -> dead audio. Now mapped like read_config_from_env; also
reset overrides on each read so an absent key reverts. Device stress-proven: PERF toggles + bg/fg cycles, 0 stalls.
(POWER_SAVING is unstable for DirectAudio under box64/FEX and is handled host-side, not in the driver.)

---

# DirectAudio — Progress Log / Checkpoint

## 2026-08-14 — feat/live-runtime-config: live in-game "mailbox" (built, device test pending)

Config is env-read once at attach, so cog changes need a relaunch. This branch adds a live channel:
`BANNER_AUDIO_DIRECT_RUNTIME=<file>` names a flat KEY=VALUE mailbox (MS/MAXMS/PERF). A 1 s watcher thread
(off the audio path) stats it; on change it re-reads and calls mixer_request_reopen, so a setting lands
WITHOUT relaunch (the reopen worker rebuilds ~77 ms, inaudible). Overrides applied at the top of
mixer_open_stream, so they win over launch config and re-apply on every reopen. Unset = feature off
(byte-identical to v1.3.0). Keys<=0 revert to launch config. Build: run 31842661853 (sdk28/35).

TEST (device): hot-swap the build, set RUNTIME=<path> + LOG=1 on a shortcut, launch, then
`printf 'MS=8\n' > <path>` (chown to guest uid) and watch logcat for `runtime: reload` + a new `open:` at
8 ms — no relaunch. NEXT: app-side writeDirectAudioRuntime() (sibling of applyAlsaAudioConfig, writes the file
instead of a JNI call) hooked into the in-game cog.

---

# DirectAudio — Progress Log / Checkpoint

## 2026-08-14 — CHECKPOINT: **v1.3.0 shipped** (resume here)

`main` = `31f42aba4`, tag `directaudio-v1.3.0` (Wine 11.0). GoW is long solved; the driver is
a stable, low-latency, self-healing shared-mixer backend.

### Shipped since the 2026-08-12 checkpoint below
- **v1.2** (`directaudio-v1.2`) — `mmdevapi_midi_n` spin fix: `unix_midi_get_driver` returns
  `L"alsa"` so mmdevapi delegates MIDI to winealsa instead of DirectAudio becoming its own
  MIDI driver and spinning a whole CPU core. GoW renders. Returned a core to **every** DA title.
- **v1.2.1** (`directaudio-v1.2.1`) — dead-AAudio-callback watchdog: a background/foreground
  cycle could starve the stream so AudioTrack self-disabled and the data callback never
  resumed (no error raised) → permanent silence. Per-period `mixer_watchdog()` rebuilds after
  1 s of silence-with-voices; `DA_EVENT` reopen lines are on in the release build.
- **v1.2.2** (`directaudio-v1.2.2`) — adaptive **decay** (a grown buffer comes back down when
  calm), **millisecond latency** knobs (`_MS`/`_MAXMS`, `_PERIOD_MS`), the rest of the tuning
  exposed to the environment, and the new **12 ms / 33 ms shipped default** (was 62.5 ms/83 ms).
- **v1.3.0** (`directaudio-v1.3.0`) — the four post-v1.2.2 wins:
  1. **Soft-knee limiter** on the 5.1→stereo downmix (was clipping at ~2.41× full scale) —
     roadmap item "downmix headroom", **done**.
  2. **Exclusive-mode honesty** — stopped claiming EXCLUSIVE support the driver never provided;
     the open log now reports granted vs requested sharing mode (`sharing req=/got=`).
  3. **`daprobe`** — a WASAPI capability-probe exe on its own workflow (accepted/native/rendered).
  4. Sharing `req=/got=` logging.

### Device-proven at the new default
7-game sweep: 5/7 titles hold the 4 ms floor (**25 ms total**); GoW 384 fr / 29 ms, DiRT 3
576 fr / 33 ms, zero underruns, no MIDI spin anywhere. New-default (12 ms) validated on GoW at
light load (voices≈1–2, xruns 0, decay idle); **high-voice combat stress not yet captured**.

### Three-engine probe baseline (`daprobe`)
DA: 10 ms period, renders native **48 kHz** (no resample). winealsa: honest stereo-only, ≤48 kHz,
10 ms period. winepulse: 20 ms period, **44.1 kHz → resamples** 48 kHz audio. See README + the
`reference_directaudio_probe_three_engine_baseline` note.

### Roadmap — where it stands
Done: downmix headroom (v1.3.0). Next: **route-change format handling** → **real surround**
(Android Spatializer 5.1) → **mic capture**. Plus: Mali verification, a lower host preset rung.

### Branches
`main`/tags = ship code. `diagnostics` = main + 1 instrumentation commit (23 logcat probes),
kept rebased on main — `git rebase main` after each release, then dispatch its build.

---

## 2026-08-12 — CHECKPOINT (resume here)

Native Wine mmdevapi backend → Android AAudio (one shared AAudio output + in-process
mixer; each guest WASAPI stream = a "voice"; a per-stream timer thread signals the
client's event handle each period).

### Shipped
- **v1.1** (tag `directaudio-v1.1`): audio switching (broadened AAudio error-callback
  recovery + stream-identity guard + no-lost-wakeup reopen gate) and guarded
  `AAudioStreamBuilder_setUsage` (weak symbol, safe on minSdk-26). Merged upstream into
  GameNative via joshuatam/GameNative#7 -> utkarshdalal/GameNative#1806.
- **v1.1.1** (tag `directaudio-v1.1.1`, main): fix `release_stream` teardown deadlock.
  A game that creates+starts+RELEASES a transient event-driven stream during init
  (God of War via FAudio/XAudio2) deadlocked its main thread on the unbounded
  `NtWaitForSingleObject(timer_thread)` join -> black-screen hang while audio played.
  Fix: atomic `please_quit` + 500 ms bounded join; on timeout unblock + leak rather than
  deadlock/UAF. Device-proven to clear THIS hang.

### Branches
- `main` / tags = ship code (clean, no logging).
- `feat/diagnostics` = latest + all logcat probes (tag `DirectAudio`, no WINEDEBUG). Not
  for release; hot-swap onto a container to trace on-device. Keep rebased on main.

### Open: God of War second stall (unsolved)
GoW gets past the release deadlock, then its MAIN thread hangs again in
`NtWaitForSingleObject` — waiting on a GoW-INTERNAL object (it makes zero driver calls
after FAudio's device-details format sweep; invisible under FEX/arm64ec). Audio plays
fine. Boots fine on winepulse/winealsa. Ruled out: latency, endpoint properties,
`get_position` (unused by GoW), `is_format_supported` PCM-vs-float (winealsa also S_OK's
it). Remaining difference is architectural (shared mixer vs per-stream backends).

### Next steps (both, later)
1. Instrument winealsa, run GoW on it (boots), capture its exact mmdevapi call sequence,
   diff vs ours -> the divergence = the specific trigger. Decisive.
2. Fix `is_format_supported` shared-mode closest-match: return S_FALSE for non-exact so
   mmdevapi's PE side (dlls/mmdevapi/client.c) hands the client the real float mix format
   (winepulse/winealsa behavior). Correctness toward making DirectAudio a full
   replacement for winepulse/winealsa. Don't regress DiRT 3 (which needed S_OK).

Long-term goal: DirectAudio becomes a drop-in REPLACEMENT for winepulse/winealsa.

---

## 2026-08-13 — v1.2 SHIPPED. GoW second stall SOLVED: `mmdevapi_midi_n` spin loop.

The "GoW second stall" above is **closed**, and the cause was not architectural, not
`is_format_supported`, and not AAudio. It was our own unimplemented MIDI vtable slot.

### Root cause
`mmdevapi` picks a MIDI driver in `init_driver()` (`dlls/mmdevapi/main.c`):

```c
midi_drvname[0] = 0;
wine_unix_call( midi_get_driver, midi_drvname );
if (midi_drvname[0]) load_driver( midi_drvname, &midi_driver );
else                 midi_driver = drvs;      // <-- us
```

We stubbed `midi_get_driver`, so DirectAudio became its OWN MIDI driver.
`DriverProc(DRV_LOAD)` then spawned `notify_thread()`:

```c
while (1) { MIDI_CALL( midi_notify_wait, &params );
            if (quit) break;                 // <-- `quit` is UNINITIALISED stack
            if (notify.send_notify) notify_client(&notify); }
```

`midi_notify_wait` is contractually BLOCKING (winealsa's waits on a real event and sets
`*quit`). Our stub returned `STATUS_SUCCESS` instantly and never wrote `*quit` -> tight
infinite spin, one core pegged for process lifetime, hammering the PE->Unix boundary.

On device: thread `mmdevapi_midi_n`, state `R`, holding **34079 of 34314** utime jiffies.

### Why every earlier theory missed it
- **"CPU 17%" was misread.** One pegged core of eight is ~12.5%; it read as "idle,
  therefore deadlocked" when it was actually "spinning".
- **Audio played fine** because the audio path was never involved.
- **The relay PoC and PERFORMANCE_MODE_NONE never helped** because both were about
  AAudio, and AAudio was never the problem.
- **All thread-state diagnostics were CONTAMINATED**: inspecting via the bridge means the
  user is in Termux, so the game is backgrounded and frozen (`State: T`). The fix was
  foreground-automated capture — that is what found the spinning thread in one look.

### Fix (`a350c9d`, on main, tagged `directaudio-v1.2`)
Mirror `winepulse.drv`: implement `midi_get_driver` -> `L"alsa"` so mmdevapi loads
winealsa for MIDI. Plus a defensive `midi_notify_wait` that sets `*quit` on first call.
Both native and wow64 vtables. **Audio path untouched.**

### Validation — 7 games, all zero underruns, all zero spin threads
| game | graphics | audio API | buffer | track latency | was |
|---|---|---|---|---|---|
| Insane 2 | D3D9 | FAudio | 4 ms | **25.00 ms** | - |
| GTA V Enhanced | D3D12/VKD3D | WASAPI | 4 ms | **25.00 ms** | - |
| DiRT Showdown | D3D11 | WASAPI | 4 ms | **25.00 ms** | 83.50 |
| Hades | D3D11 | FAudio | 4 ms | **25.00 ms** | 81.00 |
| GTA IV | D3D9 | **DirectSound** | 4 ms | **25.00 ms** | 81.00 |
| God of War | D3D11 | FAudio/XAudio2 | 8 ms | 29.00 ms | 45.00 |
| DiRT 3 | D3D11 | WASAPI | 12 ms | 33.00 ms | 87.50 |

GoW before/after: black screen -> renders; 0 -> 26.9 fps; GPU 0% -> 70%; CPU 17% -> 97%.
Human listening test across all titles: no crackling. Ninja Gaiden: untested (skipped).

### Latency framing — IMPORTANT
The historical "4.00 ms" figure is a **buffer size**, not end-to-end delay. AudioFlinger
adds a fixed **21.00 ms** (mixer + HAL) that no app can remove.
`4 ms buffer + 21 ms floor = 25.00 ms track latency` — verified exact on 3 games, and
verified additive within a single run (buffer 1152->1248 fr moved latency 45.00->47.00).
**Quote 25 ms.** Pulse's default `PULSE_LATENCY_MSEC=100` ~= 121 ms, so ~5x better.

### winealsa-absent test (post-release, PASSED)
Hid BOTH halves (`winealsa.drv` + `winealsa.so`) in the 11.0-5 layer, launched Hades:
DirectAudio still loaded, in-process AAudio present, **no MIDI thread**. Confirms
`load_driver` failing leaves `midi_driver` zeroed and `DriverProc` returns early.
Files restored, hashes verified against baseline.

### Release
`directaudio-v1.2` — 4 assets (release + diagnostics, sdk28/sdk35). Diagnostics branch is
`feat/diagnostics-v1.2` (`d4e13b8`) = v1.2 + 23 `DA_LOG` probes.

### Open / next
1. **Preset rework** (biggest user-visible win): default `stable`->`auto` (62.5->26 ms);
   add a "Minimum" rung at `bf=192, adaptive=true`. **NEVER put bf=192 on `low`** — `low`
   has `adaptive=false`, and every 25 ms result depended on adaptive (GoW and DiRT 3 could
   not hold 4 ms and grew to 8/12 ms). Reaching the floor currently requires hand-written
   `PRESET=custom ... BF=192` in the shortcut's envVars.
2. Downmix headroom (5.1 fold peaks ~2.41x full scale -> clips), route rate/burst
   re-derive, Spatializer/multichannel, mic capture. See the feature roadmap.
3. Mali GPUs still untested. Everything above is one device (Adreno 750 / Android 14).

---

## 2026-08-13 (later) — v1.2.1 SHIPPED. Dead AAudio data callback -> permanent audio loss.

Downstream bug report (JT, GameNative): "rapidly pause/resume the game and audio is
lost forever until you reopen it." Reproduced here on Bannerlator with v1.2, so it is
**driver-side, not app-specific**.

### Correction to the report
The trigger is **rapid BACKGROUND/FOREGROUND of the app**, not pause/resume. The
in-drawer Pause/Resume (`SIGSTOP`/`SIGCONT` on the guest) does NOT reproduce it. Rapid
bg/fg does, every time. (GameNative's "pause" may simply be backgrounding.)

### Root cause
Backgrounding freezes the guest, so it cannot feed the mixer and the in-process AAudio
stream starves. AudioTrack eventually disables itself and auto-restarts, but the data
callback never resumes:

```
19:50:20  hb: cb=19000 buf=5568(116ms) xruns=28    <-- last heartbeat ever
19:50:23  W AudioTrack: restartIfDisabled(263): releaseBuffer() track
          disabled due to previous underrun, restarting
          -- data callback never fires again --
19:50:36+ pad=1536 held=1536 playing=1             guest ring full, frozen
```

AudioFlinger agrees independently: track frames climb 576 -> 5760, underruns hit
442176, then the track goes ABSENT. This raises **no error**, so `mixer_error_cb` --
the only path that rebuilt the stream -- never runs.

### Three defects, all fixed (`de24081`, `7b9afff`)
1. **No stall detection.** `mixer_watchdog()`, called once per period from
   `unix_timer_loop` (which keeps ticking when audio is dead). Callback silent 1 s with
   voices playing -> rebuild via the existing reopen worker. A disabled AAudio stream
   can never be restarted; recreate is the only recovery, same as a route change.
2. **`cb_count` never advanced.** It was incremented INSIDE the `TRACE_ON()` test, so
   short-circuit meant it never ran with tracing off -- a dead callback looked identical
   to a live one. Now unconditional; this is what makes the watchdog work in RELEASE.
3. **Adaptive inflated on suspension.** Frozen guest -> xruns climb anyway -> monotonic
   growth -> permanent inflation (192 -> 5568 fr, 4 ms -> 116 ms). Now re-baselines on a
   gap > 500 ms instead of growing.

The watchdog **re-baselines rather than trips** when its OWN cadence jumps, so a normal
bg/fg cycle does not force a needless rebuild.

### Also: rebuilds are now visible in the RELEASE build
`mixer_request_reopen` only logged via Wine `WARN()` (needs WINEDEBUG, goes to stderr),
so a rebuild was invisible in logcat and unattributable. Added `DA_EVENT` (always on,
event-level only -- a few lines per session, not telemetry):
`I DirectAudio: reopen: data callback stalled` / `reopen: stream error`.
Needs `-llog` in `UNIX_LIBS`. Heartbeats/per-call tracing stay in the diagnostics build.

### Verified BOTH directions on device (DiRT 3)
**Recovers** (abuse run): heartbeats unbroken cb=1000->21000 (was: stop at 19000
forever); ring draining 199/1344/1/177 (was: pinned 1536); buffer resets to 192 fr
(4 ms) each rebuild (was: 5568 fr / 116 ms, never shrinks); 5 rebuilds, every old stream
closed 4->9->11->12 (no leak); **user heard NO dropout at all**. Inaudible because the
swap is ~77 ms and the new stream is promoted BEFORE the old is destroyed, so the guest
ring covers it.

**Does not misfire** (5 min clean gameplay, no backgrounding): `reopen:` events = **0**;
stream opens = **1**; buffer **384 fr / 8.00 ms flat** the whole session; xruns = **1**
(at startup); 77,000 callbacks. This also confirms defect 3 retroactively -- the growth
in the abuse run came from freezing, not from the game being hard to feed.

### Release
`directaudio-v1.2.1` -- 4 assets: `-sdk28/35` (release) and `-diagnostics-sdk28/35`.
Device restored to the shipped release driver (`9817a941`).

### Open
1. **SHIPPING GAP (biggest):** `proton_11.0` does not carry `dlls/winedirectaudio.drv`
   at all, its `mmdevapi` `default_list` has no `directaudio`, and the submodule pin on
   `feat/directaudio-submodule` is STALE at `cd6b4a3`. A Proton rebuild today ships
   neither v1.2 nor v1.2.1 -- everything on device is hot-swapped.
2. Preset rework: default `stable`->`auto`; add "Minimum" (`bf=192, adaptive=true`);
   **NEVER `bf=192` on `low`** (it has `adaptive=false`).
3. Downmix headroom, route rate/burst re-derive, Spatializer, mic capture.
4. Mali untested. Ninja Gaiden untested. Upstream to GameNative needs a NEW PR (#7 merged).

---

## 2026-08-13 (end of day) — branch cleanup + where to pick up

### Repo hygiene
Branches 18 -> 13. Deleted only what was merged into main or superseded:
`feat/directaudio-switching-usage`, `feat/fix-release-deadlock`,
`fix/midi-notify-spin`, `fix/aaudio-callback-watchdog` (all merged);
`feat/diagnostics`, `feat/diagnostics-v1.2`, `fix/aaudio-callback-watchdog-diag`
(instrumentation carried forward). All 9 GoW investigation branches KEPT --
they are the record of what was ruled out.

**New permanent `diagnostics` branch** = main + one instrumentation commit.
Refresh it with `git rebase main` after each release. This replaces the
per-release naming that produced a new stale branch every time.

Deleted SHAs (recoverable ~90d via `git push origin <sha>:refs/heads/<name>`):
8d47e2d9 2acab88c a350c9d1 7b9affff 4a9ba787 d4e13b8e 774344aa

### Shipped today
- **v1.2** — `mmdevapi_midi_n` spin fix. Root cause of the long-running GoW
  black screen; every DirectAudio title had been losing a CPU core since v1.
- **v1.2.1** — dead AAudio data-callback watchdog. Fixes JT's permanent audio
  loss on rapid background/foreground.
Both shipped with release + diagnostics builds, sdk28 and sdk35.

### PICK UP HERE (nothing is blocked)
1. **Shipping gap (biggest).** `proton_11.0` carries no `dlls/winedirectaudio.drv`
   at all, its mmdevapi `default_list` has no `directaudio`, and the submodule
   pin on `feat/directaudio-submodule` is stale at `cd6b4a3`. A Proton rebuild
   today ships NEITHER release -- everything on device is hot-swapped.
2. **GameNative PR** joshuatam/GameNative#8 open (both tzst, JT chooses via the
   `DIRECTAUDIO_ASSET` constant). When JT merges, utkarshdalal#1806 updates
   itself -- it tracks his branch, no upstream action needed. Open question for
   him: SDK 28 vs 35 for the bundled asset.
3. **Preset rework** -- default `stable`->`auto` (62.5 -> 26 ms), add a
   "Minimum" rung (`bf=192, adaptive=true`). NEVER `bf=192` on `low` -- it has
   `adaptive=false` and every 25 ms result depended on adaptive.
4. **Proton gate + runtime fallback.** Bannerlator offers DirectAudio on Proton
   10 containers where the ABI mismatches. A version gate alone is NOT enough
   (11.0-3 IS Proton 11 and still fails to load) -- needs a runtime fallback so
   a failed init lands on pulse instead of leaving the container with no audio.
5. Parked: cross-Proton-layer compat (works 11.0-5, `STATUS_DLL_NOT_FOUND` on
   11.0-3, cause unresolved). Downmix headroom, route rate/burst re-derive,
   Spatializer, mic capture. Mali untested. Ninja Gaiden untested.

---

## 2026-08-14 — adaptive DECAY: the buffer can come back down (branch, unmerged)

Branch `feat/adaptive-decay` (`e55375b`, off `main` `3d78ffc`). Answers a direct
question: can a target latency be set at launch and *adapted to* during play?
Before this, no -- `BF` was only a starting point and `MBF` a ceiling, and the
loop moved one way. Growth is now reversible.

### What it does
After 10 s (`DA_DECAY_QUIET_NS`) with no xrun climb, hand one burst back.

Two guards, because naive shrinking oscillates (shrink -> underrun -> grow ->
shrink), each cycle an audible click -- the reason Oboe's `LatencyTuner` refuses
to shrink at all:

1. **Floor = the size the stream OPENED at** (`base_buf_frames`, read back
   post-open so it is a size AAudio actually rounds to). Decay can only undo
   growth; it can never probe below what the launch config asked for. A rebuild
   re-runs open, so a recovered stream starts low rather than inheriting growth.
2. **Punishment.** An xrun within 5 s (`DA_DECAY_PUNISH_NS`) of a step down
   means that step went too far: the level we climbed back to becomes the new
   floor (`decay_floor`) and the quiet period doubles, capped at 32x (~5 min).
   Once the floor is reached `cur > floor` stops holding and the loop quiesces,
   so a title that needs headroom settles after a probe or two.

Suspension is not calm: the freeze re-baseline path also restarts both decay
timers, so backgrounded wall-clock cannot buy a step down on resume.

`BANNER_AUDIO_DIRECT_DECAY=0` restores grow-only. Defaults ON -- the floor
guarantee bounds the worst case to handing back latency that growth took.
Floor discovery logs via `DA_EVENT`; individual steps are TRACE only.

### NOT YET DONE
- **Device test.** Needs a title that actually grows -- DiRT 3 loading is the
  known repro (2568 underruns during load, then hours of smooth play holding the
  inflated buffer). Confirm BOTH paths: reclaim after a transient, AND the
  punished floor on a title that cannot hold the lower level. Per standing rule,
  test the OFF state (`DECAY=0`) too.
- **UI.** Deliberately left for a follow-up discussion on where it belongs in
  the app (preset rung vs. its own control, and whether a ms-valued "target
  latency" box is honest given ~21 ms of the measured 25 ms is AudioFlinger's
  output latency, which the driver does not control).
- Not merged, not tagged, not in any Proton layer.

## 2026-08-14 (later) — full env control: ms latency + 9 more knobs (same branch)

`dfa2cb7` (ms) + `401bf36` (the nine). Same branch `feat/adaptive-decay`, still
unmerged and still untested on device.

### Millisecond latency, with no UI
`_MS` / `_MAXMS` mirror `_BF` / `_MBF` in milliseconds and are read LAST so they
win. That precedence is load-bearing: `applyDirectAudioConfig` writes `_BF` into
the env from the selected preset on EVERY launch, so a hand-typed frame count
loses to the preset every time. Nothing but a person sets `_MS`.

ms->frames conversion happens AFTER open, not at config read, because it needs
the device burst. Rounds UP to a burst multiple (never below one burst): asking
5 ms on a 4 ms-burst device gives 8 ms. Rounding down under-serves a burst and
underruns; not rounding leaves decay chasing a size the stream cannot hold.

`_MS` is also the decay floor, so "target a latency and adapt around it" is now
literally true rather than aspirational.

### The nine
| knob | was | why it matters |
|---|---|---|
| `_PERIOD_MS` / `_MINPERIOD_MS` | `def_period` 10 ms / `min_period` 5 ms, compiled in | **the guest half of latency** - `get_latency` = buffer + period, and games size their buffers from the reported period. Every other knob steered only the AAudio half. Read at process attach: `get_device_period` is asked before any stream exists. min clamped to def (WASAPI contract). |
| `_EXCLUSIVE` | sharing mode hardcoded SHARED | never-tested lever; EXCLUSIVE can go lower where granted, AAudio falls back silently - hence the open log now reports GRANTED perf + sharing, not requested |
| `_WATCHDOG` / `_STALL_MS` | watchdog always on, 1 s | could not be A/B'd or its off state tested |
| `_DECAY_QUIET_MS` / `_DECAY_PUNISH_MS` / `_DECAY_MAXBACKOFF` | 10 s / 5 s / 32x | all three were reasoned guesses; now tunable in one device session instead of five build cycles |
| `_LOG` | diagnostics build only | heartbeats + growth + decay steps on a RELEASE build (`DA_LOG` = `DA_EVENT` behind the flag). Field diagnosis with no special binary. |

Parsing rule: `<= 0` means "not set" and falls back to the built-in, so a
malformed value can never request a 0 ms timeout or a zero-length buffer.
`_WATCHDOG` is the exception (boolean, 0 is an answer).

### Deliberately NOT exposed
Mix format, output rate, channel count, AAudio usage tag, device pinning
(`setDeviceId` is still never called), downmix gain, adaptive step size. Each
changes what the driver DOES rather than how it is tuned, and each belongs to a
roadmap item with its own device test.

### Still open
Device test for everything on this branch. The app also needs a plumbing fix:
`persistAudioToShortcut` drops EVERY `BANNER_AUDIO_DIRECT_*` token and re-emits
only the six keys it knows, so hand-typed `_MS`/`_MAXMS`/`_DECAY` survive
launches but are silently deleted the first time the in-game audio cog is
applied. Fix = drop only the keys being rewritten.

## 2026-08-14 (later still) — shipping defaults changed: 83 ms -> 33 ms total

Compiled-in defaults, used whenever a host sets no buffer config at all:

| | was | now |
|---|---|---|
| start buffer | 3000 fr / 62.5 ms (`RATE/16`) | **576 fr / 12 ms** (`DA_DEFAULT_MS`) |
| **total latency** | **83 ms** | **33 ms** |
| capacity / ceiling | 12000 fr / 250 ms (`RATE/4`) | **4800 fr / 100 ms** (`DA_DEFAULT_MAX_MS`) |

12 ms is the highest sustained floor in the 7-game sweep - the smallest buffer no
tested title had to grow away from, so a fresh launch neither crackles nor runs
adaptive on its first loading screen. NOT one burst (25 ms total): five of seven
titles held it but GoW needed 8 ms and DiRT 3 needed 12 ms, and DiRT 3 took 2568
underruns during loading before settling. n=1 device, and hardware with a
256-frame burst cannot do 4 ms at all. One burst stays the right opt-in.

The default goes through the same ms->burst-rounding path as `_MS`, so it lands
on a burst boundary on hardware whose burst is not 192.

Precedence is now: `_MS` > `_BF` > `DA_DEFAULT_MS`.

**This matters most for hosts that bundle the driver and wire no env at all** -
GameNative gets the new default directly. Bannerlator does NOT: every non-custom
preset writes `_BF`, so it keeps its 62.5 ms "stable" default until the app-side
preset rework (roadmap item 0) lands.
