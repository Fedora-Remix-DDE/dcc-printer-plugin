# DCC Printer Plugin

A CUPS front-end for DDE Control Center.  It adds **Printers** to the
**Bluetooth and Devices** group and manages the printers already known to
CUPS.

This is deliberately a CUPS front-end, not a vendor driver installer:

- it does **not** download vendor drivers;
- it does **not** install packages;
- it uses IPP Everywhere, the PPDs already installed on the system, or a local
  PPD file selected by the user.

## Current scope

- Printer list with status, default marker, model and address.
- Printer detail: default / shared / enabled / accepting-jobs switches,
  test page, rename and delete.
- Add printer: automatic discovery (through `cups-pk-helper`, with a direct
  CUPS fallback), manual address/URI, IPP Everywhere, installed system PPDs,
  and local PPD files.
- Print queue: active / completed / all jobs, cancel / hold / release /
  restart.
- PPD options: single-choice and boolean options, grouped by PPD section,
  with batched Apply.
- Supplies from CUPS `marker-*` attributes when the printer reports them.
- A small troubleshooting page with queue state and direct links to the
  queue, properties and the CUPS web interface.

Not included yet:

- online driver search / package installation;
- SMB credentials and network share browsing;
- vendor management tools;
- background notifications and a resident daemon;
- server-wide settings UI (use the CUPS web interface for now).

## Build

Dependencies on Debian/Deepin:

```bash
sudo apt build-dep dde-control-center
sudo apt install qt6-base-dev qt6-declarative-dev qt6-tools-dev \
    libdtk6core-dev libdtk6gui-dev libdtk6declarative-dev \
    dde-control-center-dev libcups2-dev
```

Configure and build:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j$(nproc)
```

For a system installation, configure with `-DCMAKE_INSTALL_PREFIX=/usr` so the
DConfig metadata is installed under `/usr/share/dsg` next to the control
center's own metadata.

The plugin is written to:

```text
build/lib/plugins_v1.1/printer/
├── qmldir
├── libprinter_qml.so
├── printer.so
└── ...
```

## Run without installing

Use the control center's `--spec` option.  This does not require root and
does not touch the system plugin directory:

```bash
dde-control-center --spec "$PWD/build/lib/plugins_v1.1"
```

List the loaded module tree without opening the UI:

```bash
QT_QPA_PLATFORM=offscreen dde-control-center \
    --spec "$PWD/build/lib/plugins_v1.1" --list
```

To test a specific page while the control center is running:

```bash
dbus-send --session --print-reply \
  --dest=org.deepin.dde.ControlCenter1 \
  /org/deepin/dde/ControlCenter1 \
  org.deepin.dde.ControlCenter1.ShowPage \
  string:"printer"
```

## Installation

`cmake --install build` installs into the normal control-center plugin and
translation directories.  It requires root and should only be done after the
local `--spec` run has been verified.

## Virtual printer for local testing

`tools/virtual-printer.sh` starts a user-space IPP Everywhere printer and
registers it with CUPS.  It does not run as root; the current user must have
CUPS administration rights (for example, be in the `lpadmin` group).

```bash
tools/virtual-printer.sh start
tools/virtual-printer.sh add
tools/virtual-printer.sh status
tools/virtual-printer.sh stop
tools/virtual-printer.sh remove
```

The queue name defaults to `DCC_Virtual_Printer` and can be changed with
`DCC_VIRTUAL_PRINTER_NAME`.

## Privileges

The plugin itself never runs as root.  Administrative CUPS operations go
through `cups-pk-helper` (`org.opensuse.CupsPkHelper.Mechanism`) on Fedora and
other systems where it is available.  If the helper is not available, the
plugin falls back to `lpadmin` and the other standard CUPS commands, which
work on systems where the desktop user is in the CUPS administration group.

Read operations (printer list, jobs, PPD options, supplies, test page) use
`libcups` directly and do not require elevation.  The plugin does not spawn a
shell; external commands are started with argument lists.

## Structure

```text
src/
  printerplugin.*       DCC plugin object, models and QML-facing API
  cupsservice.*         worker-thread facade over libcups / cups-pk-helper
  cupsclient.*          read-only libcups helpers
  cupspkhelper.*        D-Bus client for cups-pk-helper
  maplistmodel.*        small role-based model used by all lists
qml/
  Printer.qml           plugin metadata, parentName: "device"
  PrinterMain.qml       printer list, add, jobs, help tree
  Printer*Page.qml      detail, add wizard, properties, jobs, supplies,
                        troubleshooting, help
  *.dci                 theme-aware icons
misc/configs/printer/   DConfig module-path metadata
translations/           Chinese translation source
```

## Known limitations

- Automatic discovery uses `cups-pk-helper` first.  Without the helper, the
  direct CUPS fallback can only list devices that the local CUPS server
  already exposes; manual URI input remains available.
- Queue names are restricted to letters, digits, `.`, `_` and `-` for safe
  DccObject URLs.  The display description can be any text.
- PPD options are read through the deprecated `cupsGetPPD`/`ppdOpenFile` API;
  this is the simplest way to preserve the full option tree on CUPS 2.4.
- Renaming requires `cups-pk-helper`; the `lpadmin` fallback cannot rename a
  queue.
- The code is GPL-3.0-or-later, matching DDE Control Center and the reference
  dde-printer source.
