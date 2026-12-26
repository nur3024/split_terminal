# split_terminal

**[Ptyxis](https://gitlab.gnome.org/chergert/ptyxis), the default Ubuntu terminal, with split panes. Nothing else.**

![Three terminals in one window, divided by thin lines](docs/screenshots/splits.png)

Ptyxis is a fast, clean GNOME terminal, but it has no split view. This fork adds
one and leaves the rest alone: no new toolbars, no status bar, just a thin line
between terminals.

It installs as a separate app called **split_terminal**, with its own settings, so
your normal terminal stays as it is.

> This is an unofficial fork, based on Ptyxis 50.1. It is not made or supported
> by the Ptyxis or GNOME developers. Please report problems with it
> [here](https://github.com/nur3024/split_terminal/issues), not to them.

## Features

- Split any terminal to the right or downwards, as many times as you like
- Every split has its own shell, zoom level, scrollback and title
- Move between splits with the keyboard or by clicking
- Drag the divider to resize
- Closing a tab or window warns you if a program is running in *any* split
- Search, copy, paste and zoom act on the split you are in
- Split tabs can be reordered or moved to another window as a whole
- Everything Ptyxis already does: tabs, tab overview, profiles, colour palettes,
  and Podman, Toolbox and Distrobox containers

## Shortcuts

| Action | Keys |
|---|---|
| Split right | `Ctrl+Shift+R` |
| Split down | `Ctrl+Shift+D` |
| Move between splits | `Alt+Left` / `Right` / `Up` / `Down` |
| Resize a split | Drag the divider |
| Close a split | `exit` or `Ctrl+D` |
| Close the tab and all its splits | `Ctrl+Shift+W` |

You can change the `Ctrl+Shift` and `Alt` shortcuts in **Preferences → Shortcuts**.
The original Ptyxis shortcuts are unchanged.

## Install

You need GTK 4.14+, libadwaita 1.8+, VTE 0.79+ (GTK 4 version), GLib 2.80+,
JSON-GLib 1.6+ and libportal. It has been built and tested only on
**Ubuntu 26.04** with GNOME 50 on Wayland.

**1. Install the build tools** (Ubuntu package names):

```bash
sudo apt install git meson ninja-build pkgconf gettext desktop-file-utils appstream \
  libglib2.0-dev libgtk-4-dev libadwaita-1-dev libvte-2.91-gtk4-dev \
  libjson-glib-dev libportal-gtk4-dev
```

**2. Build and install** for your user (no `sudo`):

```bash
git clone https://github.com/nur3024/split_terminal.git
cd split_terminal
./install.sh
```

To bring over your font, theme and profiles from Ptyxis, use
`./install.sh --copy-settings` instead. It overwrites the matching settings in
split_terminal.

**3. Open "split_terminal"** from your app menu.

Programs go in `~/.local/opt/ptyxis-split`; the launcher, icon and settings
schema go in `~/.local/share`.

### Open it with Ctrl+Alt+T (Ubuntu)

```bash
echo 'org.gnome.PtyxisSplit.desktop:new-window' > ~/.config/ubuntu-xdg-terminals.list
```

This replaces that file if you already have one. To go back to your normal
terminal, delete it.

### Update

```bash
git pull && ./install.sh
```

### Uninstall

Run this in the same folder you installed from:

```bash
./install.sh --uninstall
```

## Known limits

- Reopened sessions restore each split tab as a single terminal.
- **Undo Close Tab** brings each terminal of a split tab back as its own tab.
- While a tab is split, `Alt+arrows` moves between splits, so programs in that
  tab do not receive those keys. Without a split they work as usual.
- A new split opens in the current folder only if your shell reports it to the
  terminal. If it does not, source `/etc/profile.d/vte.sh` in your shell's
  startup file.
- Splits are turned off in single-command windows (`ptyxis -- command`).

## How it works

Ptyxis assumes one terminal per tab. Here, each tab page holds a `PtyxisPanes`
widget instead: a tree of `GtkPaned` dividers whose leaves are ordinary
`PtyxisTab` objects. Each leaf keeps its own process and terminal, and the
window follows whichever one was focused last.

| File | Role |
|---|---|
| [`src/ptyxis-panes.c`](src/ptyxis-panes.c) | The split tree: splitting, removing, moving focus |
| [`src/ptyxis-window.c`](src/ptyxis-window.c) | Actions, closing, and following the active split |
| [`src/ptyxis-tab.c`](src/ptyxis-tab.c) | Closing one split when its shell exits |

To see every change against the original:

```bash
git diff 0f045a653db114e22fe7bf4b409fcb30d7763fa9 -- src data meson.build
```

## Credits and licence

Ptyxis is written by **Christian Hergert** and contributors, and nearly all of
the code here is theirs. Its full commit history is kept in this repository, and
its original README is in [docs/PTYXIS-README.md](docs/PTYXIS-README.md).

Split panes were added in December 2026.

Licensed under the **GNU General Public License v3.0 or later**, the same as
Ptyxis. See [COPYING](COPYING).
