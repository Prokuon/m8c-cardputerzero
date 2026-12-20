# M8CZ Data Contract

This file defines what the CardputerZero UI may claim to know. UI features must
be based on one of the sources below.

## Source Classes

### Class A: Protocol facts

These are available directly from m8c or its M8 command stream:

- Device connected/disconnected state
- USB serial port name and reconnect state
- M8 hardware type from the `0xFF` system-info command
- M8 firmware major, minor, and build values from the same command
- M8 font mode from the same command
- Rectangle draw commands
- Character draw commands
- Oscilloscope waveform commands
- Raw display pixel commands after rendering

The native CardputerZero backend decodes the current system-info values in
`platform/cardputerzero/src/stream_renderer.c`. The upstream
`src/command.c` remains the protocol reference. The M8 command set does not
include semantic song or sequencer state.

### Class B: Local M8CZ state

These values exist in or can be derived from the local M8CZ process:

- Controller bitmask sent to M8
- Shift/Play/Opt/Edit state
- Direction state
- Keyjazz enabled flag
- Keyjazz base octave
- Keyjazz velocity
- Input event history
- Serial queue depth
- Reconnect count
- Effective display FPS
- SPI write duration and error counters

The controller bitmask describes the input M8CZ sends. It is not a guarantee
that the M8 accepted or acted on a key event.

### Class C: Host measurements

CardputerZero system information is available from Linux:

- Battery percentage and voltage when the battery driver is present
- CPU usage, frequency, and temperature
- Memory usage
- Audio playback and capture device presence
- USB device enumeration

These measurements are sampled and are not real-time M8 state.

### Class D: Conditional audio data

If the M8 Headless firmware exposes a USB audio capture device and CardputerZero
can open it, the following become available:

- PCM samples
- VU levels
- Peak and clipping detection
- Basic waveform rendering
- Spectrum analysis
- Optional WAV recording

Without the M8 USB audio interface, none of these are available. The rest of
the application must continue without audio.

### Class E: Screen inference only

The following can only be guessed by inspecting character and rectangle draw
commands:

- Current M8 page
- Current track, chain, phrase, or instrument context
- Playback state
- Edit state
- Cursor position

Such inference is version-sensitive and must not be a core dependency. It may
be added as an experimental feature after capturing samples from multiple M8
firmware versions.

### Class F: Not available

The current protocol does not expose:

- Song or project name
- Full song structure
- Current tempo and playback time
- Instrument and effect parameter values
- Automation data
- Complete filesystem contents
- M8 internal key-resolution state

## UI Rules

- Label protocol values as device information.
- Label local values as "sent to M8", not "accepted by M8".
- Label host measurements as CardputerZero telemetry.
- Hide or gracefully disable audio pages when no M8 audio device exists.
- Do not display inferred tracker state without an explicit "estimated" label.
- Never block launch on optional M8 audio.
