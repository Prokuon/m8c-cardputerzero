# CardputerZero Test Plan

## Host Tests Available Without Hardware

The preparation library and CTest suite verify:

- Dirty rectangle addition, merging, and overflow fallback
- RGB565 conversion and framebuffer drawing
- ILI9341 reset, initialization, address-window, and pixel byte ordering
- Mock display rectangle accounting
- CardputerZero key mapping and multi-key combinations
- Serial reconnect state transitions and retry backoff
- M8 command-stream accounting and system-info extraction
- SDL3 offscreen 320x240 rendering, when SDL3 is available

## Hardware Bring-Up Tests

### Display

- Correct 320x240 orientation
- Red, green, blue, white, and black screens
- Corner markers
- Checkerboard
- Rectangle update
- Full-frame update
- Stable image at 20 MHz
- Stability sweep at 30, 40, and 60 MHz

### Keyboard

- F/X/Z/C direction mapping
- Shift, Space, Alt, and Ctrl mapping
- Simultaneous Shift+Play+Opt+Edit
- Keyjazz toggle and note entry
- No ghosting or stuck keys

### Serial

- Teensy automatic detection
- Explicit `--dev` selection
- Cable removal and reconnect
- Twelve consecutive reconnect cycles
- Queue overflow and backoff behavior

### Displays

- External M8 screen and built-in HUD update together
- No tearing or SPI corruption
- Long ESC returns to APPLaunch
- APPLaunch restores its home screen after exit

### Audio

- M8 USB audio capture is enumerated
- Default CardputerZero playback works
- 44.1 kHz stereo stream remains stable
- No audio device degrades gracefully
- Recording and analyzer work do not block serial input

## Performance Targets

The following are initial targets, not guarantees:

- 320x240 full-frame output at 20 MHz remains visible and stable.
- Partial updates at 40 MHz approach 25-30 effective FPS.
- Input-to-serial latency remains below 50 ms.
- 10 Hz analyzer updates do not increase M8 input latency.

## Long-Run Acceptance

- Two-hour continuous M8 session
- External display error counter remains zero
- No unbounded memory growth
- Teensy reconnect works after repeated removal
- APPLaunch launch and return works after reboot

