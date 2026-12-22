# Sound stays off after one failed audio start (#22)

**Report.** No audio on SteamOS (ROG Ally) with the port.16 AppImage, on every launch. No log was attached.

**What was found.** When the audio device failed to open, `Audio::InitAudioPlayer` (libultraship) switched to the Null
backend through `SetCurrentAudioBackend`, which also saves the config. From then on `"AudioBackend": "null"` was read at
every launch and no device was tried again. No menu offers the setting, so the only way out was to edit or delete
`BattleShip.cfg.json`. The published port.16 binary reproduces it: one launch with an unavailable SDL driver, then a
normal launch, which stays silent.

**Fix.**

- The fallback to Null lasts for the session and is not saved.
- A saved `"null"` is ignored, so installs that are already stuck recover by themselves.
- When the default SDL driver fails, `SDLAudioPlayer` tries the other real drivers (PulseAudio, ALSA, PipeWire...) before
  giving up.

**Open.** What made the first launch fail on the reporter's device is unknown, so this is a proven cause of permanent
silence and not yet a confirmed cause of that report. The SDL bundled in the AppImage opens PulseAudio, ALSA and PipeWire
on an Arch system with PipeWire. A log from the device is needed.

**Source parity.** Host audio output only. No game audio logic changes.

**Validation.** Linux: with every driver unreachable the config keeps `sdl`; the next launch uses SDL; a config edited to
`null` goes back to `sdl`; an unavailable `SDL_AUDIODRIVER` falls through to PulseAudio. Not run on SteamOS.
