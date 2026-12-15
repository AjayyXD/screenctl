# screenctl

Share your laptop's screen with your phone over your tailnet, from one command.

`screenctl` is a small C command-line tool for **Hyprland** + **wayvnc**. It can mirror a screen you already have, or create a **virtual second screen** next to yours and share that, so your phone or tablet becomes an extra monitor. It only listens on your Tailscale address by default, so nothing is exposed to the wider network.

It is built to be driven by other programs (for example over SSH from a phone remote):

- every call prints **exactly one JSON object** and exits
- it **never uses a shell**: every external program is started with `fork` + `exec` and an argument array
- every value it is given (or reads back from `hyprctl`) is **validated** before it is reused
- it finds your Wayland/Hyprland session by itself, so it works from a **plain SSH login**

---

## Contents

- [Requirements](#requirements)
- [Build and install](#build-and-install)
- [Quick start](#quick-start)
- [Commands](#commands)
- [Options for `start`](#options-for-start)
- [JSON output](#json-output)
- [Error codes](#error-codes)
- [Exit codes](#exit-codes)
- [How it works](#how-it-works)
- [Security notes](#security-notes)
- [Using it from scripts](#using-it-from-scripts)
- [Troubleshooting](#troubleshooting)
- [Project layout](#project-layout)

---

## Requirements

| Needed for | Program |
|---|---|
| Listing outputs, creating/removing virtual screens | `hyprctl` (comes with [Hyprland](https://hyprland.org)) |
| Serving the screen over VNC | [`wayvnc`](https://github.com/any1/wayvnc) |
| Finding the tailnet address | `tailscale` (the machine must be connected to a tailnet) |
| Building | `gcc` (or any C compiler) and `make` |

On Arch Linux:

```sh
sudo pacman -S hyprland wayvnc tailscale base-devel
```

Run `screenctl doctor` at any time to see what is missing.

> Tailscale is only needed to find the default listen address. If you pass `--bind IP` yourself, `screenctl` does not need it to start sharing.

---

## Build and install

```sh
make                 # builds to build/screenctl
sudo make install    # installs to /usr/local/bin/screenctl (mode 755)
```

This replaces the old one-liner:

```sh
gcc -O2 -o screenctl screenctl.c && sudo install -m755 screenctl /usr/local/bin/
```

Run `make` as your normal user first, then `sudo make install`, so the build itself does not happen as root.

Other targets and variables:

```sh
make clean                         # remove build output (keeps build/.gitkeep)
sudo make uninstall                # remove the installed binary
make PREFIX=$HOME/.local install   # install somewhere else
make install DESTDIR=/tmp/pkg      # staged install, for packaging
make CC=clang CFLAGS="-O2 -g"      # override compiler / flags
```

Default flags are `-O2 -Wall`. Header changes trigger the right rebuilds automatically.

---

## Quick start

```sh
screenctl doctor                                  # is everything installed and reachable?
screenctl start mirror                            # share the screen you are looking at
screenctl start extend                            # or: add a virtual screen to the right and share that
screenctl status                                  # what is shared, and the vnc:// address to connect to
screenctl stop                                    # stop sharing and remove the virtual screen
```

Then open the `url` from the output (for example `vnc://100.101.102.103:5900`) in any VNC client on a device that is on the same tailnet.

---

## Commands

| Command | What it does |
|---|---|
| `screenctl status` | Reports whether anything is shared, plus the tailnet address, all outputs, and any problem it can detect. |
| `screenctl start mirror [options]` | Shares an existing screen. Defaults to the focused one. |
| `screenctl start extend [options]` | Creates a virtual (headless) screen next to yours and shares that. |
| `screenctl stop` | Stops sharing and removes the virtual screen if one was created. Safe to run when nothing is shared. |
| `screenctl outputs` | Lists the laptop's outputs. |
| `screenctl doctor` | Checks that `wayvnc`, `hyprctl`, `tailscale` and the Hyprland session are all available. |

### Behaviour worth knowing

- **`start` is idempotent.** If the same share (same mode, output or size/position, fps, cursor and bind address) is already running, it just returns the current status. If you ask for something different, the old share is stopped and replaced.
- **`stop` is also safe to repeat.** Calling it when nothing runs still returns a normal status.
- **Mirror** picks the focused physical output. If none is focused, it falls back to the first non-virtual one. `--output NAME` overrides this.
- **Extend** places the new screen relative to your existing layout, using logical (scaled) sizes:
  `right` and `below` go past the far edge of your current screens, `left` and `above` go before the origin.
- **Ports:** if you do not pass `--port`, the first free port from 5900 upward is used (up to ten are tried). If you do pass `--port`, only that port is tried.
- **Crash recovery:** if `wayvnc` died on its own, the next `status`, `start` or `stop` notices, cleans up the leftover virtual screen, and removes the stale state.

---

## Options for `start`

| Option | Applies to | Default | Meaning |
|---|---|---|---|
| `--output NAME` | mirror | focused output | Which output to share. |
| `--size WxH` | extend | `1920x1080` | Size of the virtual screen (320x200 up to 7680x4320). |
| `--pos right\|left\|above\|below` | extend | `right` | Where the virtual screen sits. |
| `--fps N` | both | `30` | Frame-rate cap, 1-120. |
| `--cursor` / `--no-cursor` | both | `--cursor` | Draw the pointer into the stream. |
| `--port N` | both | `5900` | First port to try (1024-65535). |
| `--bind IP` | both | this machine's tailnet IPv4 | Address to listen on. |

Examples:

```sh
screenctl start mirror --output HDMI-A-1 --fps 60
screenctl start mirror --no-cursor
screenctl start extend --size 2560x1600 --pos left
screenctl start extend --size 1280x720 --fps 24 --port 5950
screenctl start mirror --bind 127.0.0.1          # local testing, no tailnet needed
```

> For a virtual screen, the refresh rate given to Hyprland is never lower than 30 Hz, even if `--fps` is lower. The stream itself still respects `--fps`.

---

## JSON output

Success and failure are both a single JSON object on stdout, followed by a newline.

### `status` / `start` / `stop`

```json
{
  "ok": true,
  "cmd": "start",
  "running": true,
  "mode": "extend",
  "output": "HEADLESS-2",
  "size": "1920x1080",
  "pos": "right",
  "fps": 30,
  "cursor": true,
  "bind": "100.101.102.103",
  "port": 5900,
  "url": "vnc://100.101.102.103:5900",
  "pid": 48213,
  "tailnet": "100.101.102.103",
  "problem": "",
  "outputs": [
    { "name": "eDP-1", "width": 1920, "height": 1200, "focused": true, "headless": false },
    { "name": "HEADLESS-2", "width": 1920, "height": 1080, "focused": false, "headless": true }
  ]
}
```

When nothing is shared, `running` is `false`, the share fields are empty or zero, and `problem` contains a human-readable hint if something is wrong (for example, `wayvnc` not installed or Tailscale not up).

### `outputs`

```json
{ "ok": true, "cmd": "outputs", "outputs": [ { "name": "eDP-1", "width": 1920, "height": 1200, "focused": true, "headless": false } ] }
```

### `doctor`

```json
{
  "ok": true,
  "cmd": "doctor",
  "wayvnc": "/usr/bin/wayvnc",
  "wayvnc_version": "wayvnc: 0.9.1",
  "hyprctl": "/usr/bin/hyprctl",
  "tailscale": "/usr/bin/tailscale",
  "tailnet": "100.101.102.103",
  "wayland_display": "wayland-1",
  "hyprland_signature": "…",
  "hyprland_reachable": true,
  "outputs": 1,
  "ready": true
}
```

`ready` is `true` only when `wayvnc`, `hyprctl`, a tailnet address and a reachable Hyprland session are all present. Empty strings mean "not found".

### Errors

```json
{ "ok": false, "cmd": "start", "error": "NO_TAILNET", "message": "no tailnet address - is tailscale up on the laptop? (or pass --bind IP)" }
```

---

## Error codes

| `error` | Meaning |
|---|---|
| `USAGE` | Bad command, missing option value, unknown option, or a value out of range. |
| `NO_WAYVNC` | `wayvnc` is not installed. |
| `NO_HYPRCTL` | `hyprctl` was not found; Hyprland is probably not installed. |
| `NO_TAILNET` | No tailnet address. Bring Tailscale up, or pass `--bind IP`. |
| `NO_HYPRLAND` | Hyprland could not be reached (not running, or not logged in on the machine). |
| `NO_OUTPUT` | Hyprland reports no outputs, or the requested `--output` does not exist. |
| `CREATE_FAILED` | The virtual output could not be created or did not appear in time. |
| `CONFIG_FAILED` | Hyprland rejected the virtual output's size/position settings. |
| `PORT_BUSY` | The requested port is in use, or no free port was found in the range. |
| `SYSTEM` | A system call such as `fork` failed. |
| `WAYVNC_FAILED` | `wayvnc` did not start listening; the message includes the tail of its log. |

## Exit codes

| Code | Meaning |
|---|---|
| `0` | OK |
| `1` | Runtime error (JSON `error` explains which) |
| `2` | Usage error |

---

## How it works

1. **Finds your session.** It sets `XDG_RUNTIME_DIR` if missing, picks a live `wayland-*` socket for `WAYLAND_DISPLAY`, and picks the newest live Hyprland instance for `HYPRLAND_INSTANCE_SIGNATURE`. This is why it works from SSH. Existing environment values are respected.
2. **Reads outputs** with `hyprctl -j monitors` using a small built-in JSON reader (no extra libraries).
3. **For `extend`**, runs `hyprctl output create headless`, detects the new `HEADLESS-N` name, then applies size, refresh rate and position with `hyprctl keyword monitor`, and waits until Hyprland reports the new size.
4. **Starts `wayvnc`** detached from your SSH session (`setsid`), bound to the chosen address and port, and waits until the port is really listening before reporting success.
5. **Remembers what it started** in a small state file so that `status`, `stop` and later `start` calls know what to clean up.

Runtime files live in `$XDG_RUNTIME_DIR/screenctl/` (normally `/run/user/<uid>/screenctl/`), created with mode `0700`:

| File | Contents |
|---|---|
| `state` | Plain `key=value` description of the current share (pid, mode, output, port, ...). |
| `wayvnc.log` | Output of the last `wayvnc` run; the tail is included in `WAYVNC_FAILED` errors. |

This lives on tmpfs, so it is cleared on reboot (and when your user session ends), which suits a screen share.

---

## Security notes

- **No shell, ever.** Programs are launched with argument arrays, so there is nothing to inject into.
- **Inputs are validated.** Output names, sizes, positions, ports, fps and IP addresses are all checked, including names that come *back* from `hyprctl`.
- **Only signals its own process.** Before stopping anything, it confirms the stored pid really is `wayvnc` (via `/proc`), so a stale pid can never make it kill something unrelated.
- **Tailnet-only by default.** It binds to your Tailscale IPv4 address, not `0.0.0.0`.
- **No VNC password is set by `screenctl`.** Access control is your tailnet: traffic is encrypted by Tailscale, and only devices on your tailnet can reach the port. Use [Tailscale ACLs](https://tailscale.com/kb/1018/acls) to limit which devices may connect. If you configure authentication in wayvnc's own config file, that still applies.
- **`--bind` can widen exposure.** Passing something like `--bind 0.0.0.0` makes the screen reachable on every network the machine is on. Only do that on purpose.

---

## Using it from scripts

Because output is always one JSON object, it combines well with `jq`:

```sh
# start a second screen and print where to connect
screenctl start extend --size 1920x1080 | jq -r '.url'

# fail loudly if something went wrong
out=$(screenctl start mirror) || { echo "$out" | jq -r '.message' >&2; exit 1; }

# is anything shared right now?
screenctl status | jq -e '.running' >/dev/null && echo "sharing"
```

Over SSH from another device (no extra setup needed, the session is auto-detected):

```sh
ssh laptop screenctl start extend --pos right
ssh laptop screenctl status
ssh laptop screenctl stop
```

Check the **exit code** first (`0` / `1` / `2`) and parse the JSON second; the JSON always includes `"ok"`.

---

## Troubleshooting

| Symptom | What to check |
|---|---|
| `NO_HYPRLAND` | You must be logged in to a Hyprland session on the laptop. Over SSH, the session has to already be running. |
| `NO_TAILNET` | `tailscale status`. Bring it up with `sudo tailscale up`, or pass `--bind IP`. |
| `NO_WAYVNC` | Install it: `sudo pacman -S wayvnc`. |
| `WAYVNC_FAILED` | Read `message` (it contains the end of the wayvnc log), or open `/run/user/$UID/screenctl/wayvnc.log`. |
| `PORT_BUSY` | Something else is on that port. Drop `--port` to let it pick the next free one, or choose another. |
| Virtual screen appears but is the wrong size | Run `screenctl outputs` to see what Hyprland actually applied. |
| Anything unclear | `screenctl doctor` shows what is found and what is missing. |

---

## Project layout

```
screenctl/
├── Makefile
├── README.md
├── .gitignore
├── build/            build output (git-ignored; folder kept via .gitkeep)
├── include/          headers, one per module
│   ├── commands.h    command entry points
│   ├── env.h         session environment and runtime paths
│   ├── hypr.h        Hyprland outputs
│   ├── json.h        JSON writer/reader and FAIL/USAGE helpers
│   ├── net.h         tailnet address and port checks
│   ├── proc.h        running programs without a shell
│   ├── state.h       state file and process cleanup
│   ├── status.h      status / outputs JSON printing
│   └── util.h        time, validation, PATH lookup
└── src/
    ├── main.c        argument dispatch (and the full usage text in its header comment)
    ├── cmd_start.c   `start mirror|extend`
    ├── cmd_misc.c    `stop`, `status`, `outputs`, `doctor`
    ├── env.c  hypr.c  json.c  net.c  proc.c  state.c  status.c  util.c
```
