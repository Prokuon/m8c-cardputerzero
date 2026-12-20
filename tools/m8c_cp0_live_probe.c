#include <errno.h>
#include <poll.h>
#include <pwd.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#include "m8c_cp0/evdev_input.h"
#include "m8c_cp0/hud.h"
#include "m8c_cp0/keymap.h"
#include "m8c_cp0/linux_fbdev.h"
#include "m8c_cp0/linux_ili9341.h"
#include "m8c_cp0/linux_serial.h"
#include "m8c_cp0/slip_decoder.h"
#include "m8c_cp0/stream_renderer.h"
#include "m8c_cp0/system_telemetry.h"

#define LIVE_SERIAL_BUFFER 4096u
#define LIVE_KEYMAP_ACTION_COUNT 8u
#define DISPLAY_WARMUP_DRAW_PACKETS 32u
#define EXT_USB_MODE_PATH \
  "/sys/class/leds/ext_usb_gpio_fun/brightness"

static const uint8_t kKeymapActions[LIVE_KEYMAP_ACTION_COUNT] = {
    M8C_CP0_KEY_UP,
    M8C_CP0_KEY_DOWN,
    M8C_CP0_KEY_LEFT,
    M8C_CP0_KEY_RIGHT,
    M8C_CP0_KEY_SELECT,
    M8C_CP0_KEY_START,
    M8C_CP0_KEY_OPT,
    M8C_CP0_KEY_EDIT,
};

static volatile sig_atomic_t stop_requested;

static void handle_signal(int signal_number) {
  (void)signal_number;
  stop_requested = 1;
}

static double monotonic_seconds(void) {
  struct timespec now;
  clock_gettime(CLOCK_MONOTONIC, &now);
  return (double)now.tv_sec + (double)now.tv_nsec / 1000000000.0;
}

static unsigned parse_unsigned(
    const char *program,
    const char *text) {
  char *end = NULL;
  errno = 0;
  const unsigned long value = strtoul(text, &end, 0);
  if (errno != 0 || end == text || *end != '\0' ||
      value > 0xFFFFFFFFul) {
    fprintf(stderr, "%s: invalid number: %s\n", program, text);
    exit(2);
  }
  return (unsigned)value;
}

static void usage(const char *program) {
  fprintf(
      stderr,
      "usage: %s [options]\n"
      "  --serial PATH       M8 CDC path; auto-detect by default\n"
      "  --seconds N         run duration; 0 means until SIGINT/SIGTERM\n"
      "  --no-hat-power      do not enable EXT 5VOUT\n"
      "  --no-ext-usb        do not switch HAT pins to USB4\n"
      "  --no-audio          do not route M8 USB Audio to ES8389\n"
      "  --dump-frame PATH   save the final 320x240 RGB565 frame\n",
      program);
}

static void render_packet(
    void *context,
    const uint8_t *packet,
    size_t length) {
  m8c_cp0_stream_renderer *renderer =
      (m8c_cp0_stream_renderer *)context;
  (void)m8c_cp0_stream_renderer_process_packet(
      renderer, packet, length);
}

static bool present_dirty(
    m8c_cp0_linux_ili9341 *display,
    m8c_cp0_stream_renderer *renderer) {
  m8c_cp0_rect rect;
  if (!m8c_cp0_stream_renderer_take_dirty_rect(renderer, &rect)) {
    return true;
  }
  const uint16_t *origin =
      renderer->pixels +
      (size_t)rect.y * renderer->stride +
      rect.x;
  return m8c_cp0_linux_ili9341_present_rect(
      display, rect, origin, renderer->stride);
}

static void keymap_path(char *path, size_t size) {
  const char *home = getenv("HOME");
  if (home == NULL || home[0] == '\0') {
    const struct passwd *passwd = getpwuid(getuid());
    home = passwd != NULL ? passwd->pw_dir : "/tmp";
  }
  char directory[512];
  snprintf(directory, sizeof(directory),
           "%s/.config/m8c-cardputerzero", home);
  (void)mkdir(directory, 0755);
  snprintf(path, size, "%s/keymap.conf", directory);
}

static void restore_ext_usb_mode(bool changed, int previous_value) {
  if (changed) {
    (void)m8c_cp0_hat_power_set(
        EXT_USB_MODE_PATH, previous_value != 0);
  }
}

typedef struct audio_route {
  pid_t recorder;
  pid_t player;
  bool pipewire;
  bool native_pipewire;
} audio_route;

static bool find_pulse_node(
    const char *kind,
    bool source,
    char *name,
    size_t name_size) {
  char command[64];
  const int command_length = snprintf(
      command, sizeof(command), "pactl list short %s", kind);
  if (command_length <= 0 ||
      (size_t)command_length >= sizeof(command)) {
    return false;
  }
  FILE *list = popen(command, "r");
  if (list == NULL) {
    return false;
  }
  char line[512];
  while (fgets(line, sizeof(line), list) != NULL) {
    char *node = strchr(line, '\t');
    if (node == NULL) {
      continue;
    }
    ++node;
    char *end = strchr(node, '\t');
    if (end != NULL) {
      *end = '\0';
    }
    node[strcspn(node, "\r\n")] = '\0';
    const bool matches =
        source
            ? strstr(node, "usb-") != NULL &&
                  strstr(node, "M8") != NULL &&
                  strstr(node, "analog-stereo") != NULL &&
                  strstr(node, ".monitor") == NULL
            : strstr(node, "alsa_output.platform-sound") != NULL;
    if (!matches) {
      continue;
    }
    if (strlen(node) >= name_size) {
      continue;
    }
    strcpy(name, node);
    (void)pclose(list);
    return true;
  }
  (void)pclose(list);
  return false;
}

static void stop_audio(audio_route *audio) {
  if (audio->recorder > 0) {
    kill(audio->recorder, SIGTERM);
  }
  if (audio->player > 0) {
    kill(audio->player, SIGTERM);
  }
  if (audio->recorder > 0) {
    waitpid(audio->recorder, NULL, 0);
  }
  if (audio->player > 0) {
    waitpid(audio->player, NULL, 0);
  }
  audio->recorder = -1;
  audio->player = -1;
  audio->pipewire = false;
  audio->native_pipewire = false;
}

static bool start_audio(audio_route *audio, const char *program) {
  char source[256] = {0};
  char sink[256] = {0};
  bool pipewire = false;
  const bool native_pipewire =
      access("/usr/bin/pactl", X_OK) == 0 &&
      access("/usr/bin/pw-record", X_OK) == 0 &&
      access("/usr/bin/pw-play", X_OK) == 0;
  const bool pulse_compat =
      access("/usr/bin/pactl", X_OK) == 0 &&
      access("/usr/bin/parecord", X_OK) == 0 &&
      access("/usr/bin/paplay", X_OK) == 0;
  if (native_pipewire || pulse_compat) {
    for (unsigned attempt = 0; attempt < 20; ++attempt) {
      if (find_pulse_node(
              "sources", true, source, sizeof(source)) &&
          find_pulse_node(
              "sinks", false, sink, sizeof(sink))) {
        pipewire = true;
        break;
      }
      usleep(100000);
    }
  }

  int pipe_fds[2];
  if (pipe(pipe_fds) < 0) {
    return false;
  }

  const pid_t recorder = fork();
  if (recorder == 0) {
    close(pipe_fds[0]);
    if (dup2(pipe_fds[1], STDOUT_FILENO) < 0) {
      _exit(127);
    }
    close(pipe_fds[1]);
    if (native_pipewire) {
      execlp(
          "pw-record", "pw-record",
          "--target", source,
          "--latency", "30ms",
          "--rate", "44100",
          "--channels", "2",
          "--format", "s16",
          "--raw", "-",
          (char *)NULL);
    } else if (pipewire) {
      execlp(
          "parecord", "parecord",
          "--raw",
          "--device", source,
          "--format=s16le",
          "--rate=44100",
          "--channels=2",
          (char *)NULL);
    } else {
      execlp(
          "arecord", "arecord",
          "-q",
          "-D", "hw:CARD=M8,DEV=0",
          "-f", "S16_LE",
          "-r", "44100",
          "-c", "2",
          "-t", "raw",
          "-",
          (char *)NULL);
    }
    _exit(127);
  }
  if (recorder < 0) {
    close(pipe_fds[0]);
    close(pipe_fds[1]);
    return false;
  }

  const pid_t player = fork();
  if (player == 0) {
    close(pipe_fds[1]);
    if (dup2(pipe_fds[0], STDIN_FILENO) < 0) {
      _exit(127);
    }
    close(pipe_fds[0]);
    if (native_pipewire) {
      execlp(
          "pw-play", "pw-play",
          "--target", sink,
          "--latency", "30ms",
          "--rate", "44100",
          "--channels", "2",
          "--format", "s16",
          "--raw", "-",
          (char *)NULL);
    } else if (pipewire) {
      execlp(
          "paplay", "paplay",
          "--raw",
          "--device", sink,
          "--format=s16le",
          "--rate=44100",
          "--channels=2",
          (char *)NULL);
    } else {
      execlp(
          "aplay", "aplay",
          "-q",
          "-D", "plughw:CARD=ES8389Audio,DEV=0",
          "-f", "S16_LE",
          "-r", "44100",
          "-c", "2",
          "-t", "raw",
          "-",
          (char *)NULL);
    }
    _exit(127);
  }
  close(pipe_fds[0]);
  close(pipe_fds[1]);
  if (player < 0) {
    kill(recorder, SIGTERM);
    waitpid(recorder, NULL, 0);
    return false;
  }

  audio->recorder = recorder;
  audio->player = player;
  audio->pipewire = pipewire;
  audio->native_pipewire = native_pipewire;
  fprintf(
      stderr,
      "%s: audio route started (%s)\n",
      program,
      native_pipewire
          ? "native PipeWire M8 -> ES8389, 30ms"
          : pipewire ? "PulseAudio-compatible M8 -> ES8389"
                     : "ALSA M8 -> ES8389 fallback");
  return true;
}

static bool audio_process_alive(pid_t *pid) {
  if (pid == NULL || *pid <= 0) {
    return false;
  }
  int status = 0;
  const pid_t result = waitpid(*pid, &status, WNOHANG);
  if (result == 0) {
    return true;
  }
  if (result == *pid) {
    *pid = -1;
  }
  return false;
}

static bool audio_route_healthy(audio_route *audio) {
  const bool recorder_alive = audio_process_alive(&audio->recorder);
  const bool player_alive = audio_process_alive(&audio->player);
  return recorder_alive && player_alive;
}

int main(int argc, char **argv) {
  const char *program = argv[0];
  char serial_path[160] = {0};
  unsigned run_seconds = 0;
  bool enable_hat_power = true;
  bool enable_ext_usb = true;
  bool enable_audio = true;
  char dump_frame_path[512] = {0};

  for (int index = 1; index < argc; ++index) {
    if (strcmp(argv[index], "--serial") == 0 && index + 1 < argc) {
      snprintf(serial_path, sizeof(serial_path), "%s", argv[++index]);
    } else if (strcmp(argv[index], "--seconds") == 0 &&
               index + 1 < argc) {
      run_seconds = parse_unsigned(program, argv[++index]);
    } else if (strcmp(argv[index], "--no-hat-power") == 0) {
      enable_hat_power = false;
    } else if (strcmp(argv[index], "--no-ext-usb") == 0) {
      enable_ext_usb = false;
    } else if (strcmp(argv[index], "--no-audio") == 0) {
      enable_audio = false;
    } else if (strcmp(argv[index], "--dump-frame") == 0 &&
               index + 1 < argc) {
      snprintf(
          dump_frame_path, sizeof(dump_frame_path), "%s", argv[++index]);
    } else {
      usage(program);
      return 2;
    }
  }

  signal(SIGINT, handle_signal);
  signal(SIGTERM, handle_signal);

  if (enable_hat_power &&
      !m8c_cp0_hat_power_set(
          "/sys/class/leds/ext_5v_out/brightness", true)) {
    fprintf(stderr, "%s: warning: could not enable EXT 5VOUT\n", program);
  }

  m8c_cp0_linux_ili9341_config display_config;
  m8c_cp0_linux_ili9341_config_default(&display_config);
  m8c_cp0_linux_ili9341 display;
  if (!m8c_cp0_linux_ili9341_start(&display, &display_config)) {
    fprintf(stderr, "%s: failed to initialize external ILI9341\n", program);
    return 1;
  }

  const bool serial_auto_detect = serial_path[0] == '\0';
  bool ext_usb_mode_changed = false;
  int previous_ext_usb_value = 0;
  char detected_serial_path[160] = {0};
  const bool serial_present =
      serial_auto_detect
          ? m8c_cp0_find_m8_serial(
                detected_serial_path, sizeof(detected_serial_path))
          : access(serial_path, R_OK | W_OK) == 0;
  if (!serial_present && serial_auto_detect &&
      enable_hat_power && enable_ext_usb &&
      m8c_cp0_read_first_int(
          EXT_USB_MODE_PATH, &previous_ext_usb_value) &&
      previous_ext_usb_value == 0 &&
      m8c_cp0_hat_power_set(EXT_USB_MODE_PATH, true)) {
    ext_usb_mode_changed = true;
    fprintf(stderr, "%s: switched HAT pins to USB4, waiting for M8\n",
            program);
  }

  m8c_cp0_linux_serial serial;
  m8c_cp0_linux_serial_init(&serial);
  bool serial_opened = false;

  m8c_cp0_evdev_input input;
  m8c_cp0_evdev_input_init(&input);
  if (!m8c_cp0_evdev_input_open_default(&input)) {
    fprintf(stderr, "%s: CardputerZero keyboard not found\n", program);
    restore_ext_usb_mode(
        ext_usb_mode_changed, previous_ext_usb_value);
    m8c_cp0_linux_ili9341_stop(&display);
    return 1;
  }

  audio_route audio = {
      .recorder = -1,
      .player = -1,
  };
  bool audio_intended = enable_audio;
  bool audio_routing_enabled = false;

  const size_t pixel_count =
      M8C_CP0_DISPLAY_WIDTH * M8C_CP0_DISPLAY_HEIGHT;
  uint16_t *pixels = calloc(pixel_count, sizeof(*pixels));
  if (pixels == NULL) {
    stop_audio(&audio);
    m8c_cp0_evdev_input_close(&input);
    m8c_cp0_linux_serial_close(&serial);
    restore_ext_usb_mode(
        ext_usb_mode_changed, previous_ext_usb_value);
    m8c_cp0_linux_ili9341_stop(&display);
    return 1;
  }
  if (!m8c_cp0_linux_ili9341_present_rect(
          &display,
          (m8c_cp0_rect){
              .x = 0,
              .y = 0,
              .w = M8C_CP0_DISPLAY_WIDTH,
              .h = M8C_CP0_DISPLAY_HEIGHT,
          },
          pixels,
          M8C_CP0_DISPLAY_WIDTH)) {
    fprintf(stderr, "%s: failed to clear external display\n", program);
  }

  m8c_cp0_stream_renderer renderer;
  if (!m8c_cp0_stream_renderer_init(
          &renderer,
          pixels,
          pixel_count,
          M8C_CP0_DISPLAY_WIDTH,
          M8C_CP0_DISPLAY_HEIGHT,
          M8C_CP0_DISPLAY_WIDTH)) {
    fprintf(stderr, "%s: failed to initialize M8 renderer\n", program);
    free(pixels);
    stop_audio(&audio);
    m8c_cp0_evdev_input_close(&input);
    m8c_cp0_linux_serial_close(&serial);
    restore_ext_usb_mode(
        ext_usb_mode_changed, previous_ext_usb_value);
    m8c_cp0_linux_ili9341_stop(&display);
    return 1;
  }
  m8c_cp0_stream_renderer_set_content_y_offset(&renderer, -1);

  m8c_cp0_slip_decoder slip;
  m8c_cp0_slip_decoder_init(&slip);
  m8c_cp0_keymap keymap;
  m8c_cp0_keymap_init(&keymap);
  char binding_path[1024];
  keymap_path(binding_path, sizeof(binding_path));
  (void)m8c_cp0_keymap_load_file(&keymap, binding_path);
  uint8_t sent_controller = 0;
  bool settings_open = false;
  bool settings_capturing = false;
  bool settings_dirty = true;
  unsigned settings_selected = 0;
  enum m8c_cp0_settings_page settings_page =
      M8C_CP0_SETTINGS_KEYMAP;
  uint16_t settings_latched_code = 0;

  uint16_t *hud_pixels =
      calloc(320u * 170u, sizeof(*hud_pixels));
  m8c_cp0_linux_fbdev hud_framebuffer;
  m8c_cp0_linux_fbdev_init(&hud_framebuffer);
  bool hud_enabled =
      hud_pixels != NULL &&
      m8c_cp0_linux_fbdev_start(&hud_framebuffer, "/dev/fb0") &&
      m8c_cp0_linux_fbdev_require_size(
          &hud_framebuffer, 320, 170);
  if (!hud_enabled) {
    fprintf(stderr, "%s: warning: built-in HUD unavailable\n", program);
  }

  const uint8_t enable = 'E';
  const uint8_t reset = 'R';
  const uint8_t disconnect = 'D';
  const double started = monotonic_seconds();
  const double first_present_at = started + 1.25;
  static const double display_reset_offsets[] = {0.5, 0.6, 1.0};
  const size_t display_reset_count =
      sizeof(display_reset_offsets) / sizeof(display_reset_offsets[0]);
  size_t display_reset_index = display_reset_count;
  bool serial_ever_connected = false;
  unsigned serial_reconnect_count = 0;
  double serial_connected_at = 0.0;
  double next_serial_scan = 0.0;
  double next_enable_retry_at = 0.0;
  unsigned enable_retry_count = 0;

  double last_present = 0.0;
  double last_hud = -1.0;
  double next_audio_check = started + 2.0;
  double next_full_refresh = started + 0.8;
  double escape_pressed_at = -1.0;
  double fps_started = started;
  unsigned fps_frames = 0;
  unsigned display_fps = 0;
  bool hud_key_state_valid = false;
  uint8_t rendered_controller_bits = 0;
  uint8_t buffer[LIVE_SERIAL_BUFFER];
  printf("M8C live: serial=%s display=%s mode=0x%02X\n",
         serial_auto_detect ? "auto" : serial_path,
         display_config.spidev_path,
         display_config.madctl);
  printf("M8C keymap: %s (Shift+Esc opens settings)\n", binding_path);
  fprintf(stderr, "%s: waiting for M8 Headless USB serial device\n", program);
  fflush(stdout);

  while (!stop_requested &&
         (run_seconds == 0 ||
          monotonic_seconds() - started < (double)run_seconds)) {
    double now = monotonic_seconds();
    bool serial_lost = false;

    if (!serial_opened && now >= next_serial_scan) {
      next_serial_scan = now + 0.25;
      bool serial_available;
      if (serial_auto_detect) {
        serial_available = m8c_cp0_find_m8_serial(
            serial_path, sizeof(serial_path));
      } else {
        serial_available = access(serial_path, R_OK | W_OK) == 0;
      }
      if (serial_available &&
          m8c_cp0_linux_serial_open(&serial, serial_path)) {
        (void)m8c_cp0_linux_serial_write(&serial, &disconnect, 1);
        (void)m8c_cp0_linux_serial_drain(&serial);
        usleep(100000);
        serial_connected_at = monotonic_seconds();
        next_enable_retry_at = serial_connected_at + 1.0;
        enable_retry_count = 0;
        display_reset_index = 0;
        sent_controller = 0;
        m8c_cp0_slip_decoder_init(&slip);
        m8c_cp0_stream_renderer_clear(&renderer);
        m8c_cp0_stream_renderer_set_content_y_offset(&renderer, -1);
        settings_dirty = true;
        last_hud = -1.0;
        if (m8c_cp0_linux_serial_write(&serial, &enable, 1)) {
          serial_opened = true;
          if (serial_ever_connected) {
            serial_reconnect_count++;
          }
          serial_ever_connected = true;
          fprintf(stderr, "%s: M8 connected on %s\n", program, serial_path);
          if (audio_intended) {
            audio_routing_enabled = start_audio(&audio, program);
            if (!audio_routing_enabled) {
              fprintf(
                  stderr,
                  "%s: warning: M8 audio route unavailable\n",
                  program);
              stop_audio(&audio);
            }
            next_audio_check = now + 2.0;
          }
        } else {
          fprintf(stderr, "%s: failed to enable M8 display\n", program);
          m8c_cp0_linux_serial_close(&serial);
        }
      }
    }

    if (serial_opened) {
      struct pollfd serial_poll = {
          .fd = serial.fd,
          .events = POLLIN,
      };
      const int poll_result = poll(&serial_poll, 1, 20);
      if (poll_result < 0 && errno != EINTR) {
        fprintf(stderr, "%s: serial poll failed: %s\n",
                program, strerror(errno));
        serial_lost = true;
      } else {
        if (poll_result > 0 &&
            (serial_poll.revents & (POLLERR | POLLHUP | POLLNVAL))) {
          fprintf(stderr, "%s: M8 serial disconnected\n", program);
          serial_lost = true;
        }
        if (!serial_lost && poll_result > 0 &&
            (serial_poll.revents & POLLIN)) {
          const ssize_t count = m8c_cp0_linux_serial_read(
              &serial, buffer, sizeof(buffer));
          if (count < 0 && errno != EAGAIN && errno != EINTR) {
            fprintf(stderr, "%s: serial read failed: %s\n",
                    program, strerror(errno));
            serial_lost = true;
          } else if (count > 0) {
            for (ssize_t index = 0; index < count; ++index) {
              (void)m8c_cp0_slip_decoder_feed(
                  &slip, buffer[index], render_packet, &renderer);
            }
          }
        }
      }
    } else {
      usleep(20000);
    }

    if (serial_lost && serial_opened) {
      m8c_cp0_linux_serial_close(&serial);
      serial_opened = false;
      stop_audio(&audio);
      audio_routing_enabled = false;
      sent_controller = 0;
      display_reset_index = display_reset_count;
      m8c_cp0_slip_decoder_init(&slip);
      m8c_cp0_stream_renderer_clear(&renderer);
      m8c_cp0_stream_renderer_set_content_y_offset(&renderer, -1);
      settings_dirty = true;
      last_hud = -1.0;
      now = monotonic_seconds();
      next_serial_scan = now + 0.25;
      next_enable_retry_at = 0.0;
      enable_retry_count = 0;
      fprintf(stderr, "%s: waiting for M8 Headless reconnect\n", program);
    }

    now = monotonic_seconds();
    if (display_reset_index <
            display_reset_count &&
        serial_opened &&
        now - serial_connected_at >=
            display_reset_offsets[display_reset_index]) {
      (void)m8c_cp0_linux_serial_write(&serial, &reset, 1);
      display_reset_index++;
    }
    const uint32_t display_draw_packets =
        renderer.rectangles + renderer.characters + renderer.waveforms;
    if (serial_opened &&
        display_draw_packets < DISPLAY_WARMUP_DRAW_PACKETS &&
        now >= next_enable_retry_at) {
      next_enable_retry_at = now + 1.0;
      enable_retry_count++;
      if (m8c_cp0_linux_serial_write(&serial, &enable, 1)) {
        (void)m8c_cp0_linux_serial_drain(&serial);
        if (enable_retry_count == 1) {
          fprintf(
              stderr,
              "%s: retrying M8 display enable until drawing packets arrive\n",
              program);
        }
      }
    }

    if (m8c_cp0_evdev_input_poll(&input, &keymap, 0) < 0) {
      fprintf(stderr, "%s: keyboard disconnected\n", program);
      break;
    }
    if (input.last_key_released &&
        input.last_released_key_code == settings_latched_code) {
      settings_latched_code = 0;
    }
    bool settings_opened_this_poll = false;
    if (keymap.settings_requested) {
      keymap.settings_requested = false;
      settings_open = true;
      settings_opened_this_poll = true;
      settings_capturing = false;
      settings_selected = 0;
      settings_page = M8C_CP0_SETTINGS_KEYMAP;
      settings_dirty = true;
      settings_latched_code = M8C_CP0_LINUX_KEY_ESC;
      if (serial_opened && sent_controller != 0) {
        const uint8_t release[] = {'C', 0};
        (void)m8c_cp0_linux_serial_write(
            &serial, release, sizeof(release));
        sent_controller = 0;
      }
      keymap.controller_bits = 0;
    }

    if (!settings_open && input.last_key_pressed &&
        input.last_key_code != settings_latched_code &&
        input.last_key_code >= M8C_CP0_LINUX_KEY_4 &&
        input.last_key_code <= M8C_CP0_LINUX_KEY_8) {
      settings_latched_code = input.last_key_code;
      settings_open = true;
      settings_opened_this_poll = true;
      settings_capturing = false;
      settings_selected = 0;
      settings_page = (enum m8c_cp0_settings_page)(
          input.last_key_code - M8C_CP0_LINUX_KEY_4);
      settings_dirty = true;
      if (serial_opened && sent_controller != 0) {
        const uint8_t release[] = {'C', 0};
        (void)m8c_cp0_linux_serial_write(
            &serial, release, sizeof(release));
        sent_controller = 0;
      }
      keymap.controller_bits = 0;
    }

    if (settings_open && input.last_key_pressed &&
        !settings_opened_this_poll &&
        input.last_key_code != settings_latched_code) {
      const uint16_t code = input.last_key_code;
      settings_latched_code = code;
      if (settings_capturing) {
        if (code == M8C_CP0_LINUX_KEY_ESC) {
          keymap.keyjazz_enabled = !keymap.keyjazz_enabled;
          settings_capturing = false;
        } else if (m8c_cp0_keymap_set_code_for_bit(
                       &keymap,
                       kKeymapActions[settings_selected],
                       code)) {
          (void)m8c_cp0_keymap_save_file(&keymap, binding_path);
          settings_capturing = false;
        }
        settings_dirty = true;
      } else if (code >= M8C_CP0_LINUX_KEY_4 &&
                 code <= M8C_CP0_LINUX_KEY_8) {
        settings_page = (enum m8c_cp0_settings_page)(
            code - M8C_CP0_LINUX_KEY_4);
        settings_dirty = true;
      } else if (code == M8C_CP0_LINUX_KEY_ESC) {
        keymap.keyjazz_enabled = !keymap.keyjazz_enabled;
        settings_open = false;
        settings_capturing = false;
        settings_dirty = true;
        last_hud = -1.0;
      } else if (settings_page == M8C_CP0_SETTINGS_KEYMAP &&
                 code == M8C_CP0_LINUX_KEY_F &&
                 settings_selected > 0) {
        settings_selected--;
        settings_dirty = true;
      } else if (settings_page == M8C_CP0_SETTINGS_KEYMAP &&
                 code == M8C_CP0_LINUX_KEY_X &&
                 settings_selected + 1 < LIVE_KEYMAP_ACTION_COUNT) {
        settings_selected++;
        settings_dirty = true;
      } else if (settings_page == M8C_CP0_SETTINGS_KEYMAP &&
                 code == M8C_CP0_LINUX_KEY_SPACE) {
        settings_capturing = true;
        settings_dirty = true;
      } else if (settings_page == M8C_CP0_SETTINGS_DISPLAY &&
                 code == M8C_CP0_LINUX_KEY_SPACE) {
        m8c_cp0_stream_renderer_invalidate_all(&renderer);
        settings_dirty = true;
      } else if (settings_page == M8C_CP0_SETTINGS_AUDIO &&
                 code == M8C_CP0_LINUX_KEY_SPACE) {
        if (audio_intended) {
          audio_intended = false;
          stop_audio(&audio);
          audio_routing_enabled = false;
        } else {
          audio_intended = true;
          if (serial_opened) {
            audio_routing_enabled = start_audio(&audio, program);
            if (!audio_routing_enabled) {
              fprintf(
                  stderr,
                  "%s: warning: M8 audio route unavailable\n",
                  program);
            }
          }
        }
        settings_dirty = true;
      } else if (settings_page == M8C_CP0_SETTINGS_LINK &&
                 code == M8C_CP0_LINUX_KEY_SPACE) {
        if (serial_opened) {
          (void)m8c_cp0_linux_serial_write(&serial, &reset, 1);
        }
        settings_dirty = true;
      }
    }

    if (serial_opened && !settings_open &&
        keymap.controller_bits != sent_controller) {
      const uint8_t controller[] = {
          'C',
          keymap.controller_bits,
      };
      (void)m8c_cp0_linux_serial_write(
          &serial, controller, sizeof(controller));
      sent_controller = keymap.controller_bits;
    }
    if (keymap.reset_requested) {
      keymap.reset_requested = false;
      if (serial_opened) {
        (void)m8c_cp0_linux_serial_write(&serial, &reset, 1);
      }
    }

    if (hud_enabled && hud_key_state_valid && !settings_open &&
        keymap.controller_bits != rendered_controller_bits) {
      m8c_cp0_rect key_rect;
      if (m8c_cp0_hud_render_key_states(
              hud_pixels,
              320,
              170,
              keymap.controller_bits) &&
          m8c_cp0_hud_key_update_rect(&key_rect)) {
        const uint16_t *key_origin =
            hud_pixels +
            (size_t)key_rect.y * 320u +
            key_rect.x;
        (void)m8c_cp0_linux_fbdev_present_rect(
            &hud_framebuffer, key_rect, key_origin, 320);
      }
      rendered_controller_bits = keymap.controller_bits;
    }

    if (keymap.escape_pressed) {
      if (escape_pressed_at < 0.0) {
        escape_pressed_at = now;
      } else if (now - escape_pressed_at >= 0.8) {
        stop_requested = 1;
      }
    } else {
      escape_pressed_at = -1.0;
    }
    if (serial_opened && audio_intended && now >= next_audio_check) {
      if (!audio_routing_enabled || !audio_route_healthy(&audio)) {
        fprintf(stderr, "%s: audio route stopped, restarting\n", program);
        stop_audio(&audio);
        audio_routing_enabled = start_audio(&audio, program);
        if (!audio_routing_enabled) {
          fprintf(
              stderr,
              "%s: warning: M8 audio route unavailable\n",
              program);
        }
      }
      next_audio_check = now + 2.0;
    }
    if (now - fps_started >= 1.0) {
      display_fps = fps_frames;
      fps_frames = 0;
      fps_started = now;
    }
    if (now >= next_full_refresh) {
      m8c_cp0_stream_renderer_invalidate_all(&renderer);
      next_full_refresh =
          now - started < 3.0 ? now + 0.8 : now + 10.0;
    }
    if (now >= first_present_at &&
        now - last_present >= 0.05 &&
        m8c_cp0_stream_renderer_has_dirty(&renderer)) {
      if (!present_dirty(&display, &renderer)) {
        fprintf(stderr, "%s: display update failed\n", program);
        break;
      }
      fps_frames++;
      last_present = now;
    }
    if (hud_enabled &&
        (settings_dirty || now - last_hud >= 1.0)) {
      int ext_power_brightness = 0;
      (void)m8c_cp0_read_first_int(
          "/sys/class/leds/ext_5v_out/brightness",
          &ext_power_brightness);
      m8c_cp0_hud_status status = {
          .connected = serial_opened,
          .audio_ok = audio_routing_enabled &&
                      audio.recorder > 0 && audio.player > 0,
          .ext_power = ext_power_brightness > 0,
          .hardware_type = renderer.hardware_type,
          .firmware_major = renderer.firmware_major,
          .firmware_minor = renderer.firmware_minor,
          .firmware_build = renderer.firmware_build,
          .controller_bits = keymap.controller_bits,
          .keyjazz_enabled = keymap.keyjazz_enabled,
          .keyjazz_octave = 2,
          .keyjazz_velocity = 127,
          .battery_percent = -1,
          .cpu_temperature_c = 0,
          .display_fps = display_fps,
          .serial_reconnects = serial_reconnect_count,
          .spi_speed_mhz = display_config.spi_speed_hz / 1000000u,
          .packet_count = renderer.packets,
          .invalid_packets = renderer.invalid_packets,
          .slip_errors = slip.errors,
          .serial_path = serial_path[0] != '\0' ? serial_path : "waiting",
      };
      (void)m8c_cp0_read_first_int(
          "/sys/class/power_supply/bq27220-0/capacity",
          &status.battery_percent);
      (void)m8c_cp0_read_thermal_file(
          "/sys/class/thermal/thermal_zone0/temp",
          &status.cpu_temperature_c);
      if (settings_open) {
        if (m8c_cp0_hud_render_settings(
                hud_pixels,
                320,
                170,
                settings_page,
                &keymap,
                settings_selected,
                settings_capturing,
                &status)) {
          (void)m8c_cp0_linux_fbdev_present_rect(
              &hud_framebuffer,
              (m8c_cp0_rect){0, 0, 320, 170},
              hud_pixels,
              320);
        }
        settings_dirty = false;
        last_hud = now;
        continue;
      }
      if (m8c_cp0_hud_render(
              hud_pixels, 320, 170, &status)) {
        (void)m8c_cp0_linux_fbdev_present_rect(
            &hud_framebuffer,
            (m8c_cp0_rect){0, 0, 320, 170},
            hud_pixels,
            320);
        hud_key_state_valid = true;
        rendered_controller_bits = status.controller_bits;
      }
      last_hud = now;
      settings_dirty = false;
    }
  }

  if (serial_opened) {
    const uint8_t release[] = {'C', 0};
    (void)m8c_cp0_linux_serial_write(&serial, release, sizeof(release));
    (void)m8c_cp0_linux_serial_write(&serial, &disconnect, 1);
    (void)m8c_cp0_linux_serial_drain(&serial);
    usleep(100000);
  }
  printf(
      "M8C live stopped: packets=%u draw=%u invalid=%u slip_errors=%u\n",
      renderer.packets,
      renderer.rectangles + renderer.characters + renderer.waveforms,
      renderer.invalid_packets,
      slip.errors);
  if (dump_frame_path[0] != '\0') {
    FILE *dump = fopen(dump_frame_path, "wb");
    if (dump != NULL) {
      (void)fwrite(pixels, sizeof(*pixels), pixel_count, dump);
      fclose(dump);
      fprintf(stderr, "%s: saved frame to %s\n",
              program, dump_frame_path);
    }
  }

  free(pixels);
  stop_audio(&audio);
  if (hud_enabled) {
    m8c_cp0_linux_fbdev_stop(&hud_framebuffer);
  }
  free(hud_pixels);
  m8c_cp0_evdev_input_close(&input);
  m8c_cp0_linux_serial_close(&serial);
  restore_ext_usb_mode(ext_usb_mode_changed, previous_ext_usb_value);
  m8c_cp0_linux_ili9341_stop(&display);
  return 0;
}
