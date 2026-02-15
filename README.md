# libappid-notifier

## Overview

This library replaces `org.kde.StatusNotifierItem-x-y` with `$FLATPAK_ID.StatusNotifierItem-x-y` to prevent D-Bus name conflicts.

## Limitations

This library uses `LD_PRELOAD` to hook D-Bus functions and only works with applications that use libdbus.

## Build and Install

Install build dependencies:

```bash
sudo apt install libdbus-1-dev
```

Build:

```bash
make clean
make
# sudo make install
cp build/libappid_notifier.so ~
```

## Usage

Grant filesystem access to the library and set the LD_PRELOAD environment variable for your Flatpak app:

```bash
# Grant access to the library file
flatpak override --user --filesystem=~/libappid_notifier.so <your.app.id>

# Set LD_PRELOAD environment variable
flatpak override --user --env=LD_PRELOAD=$HOME/libappid_notifier.so <your.app.id>
```

To verify the settings:

```bash
flatpak override --user --show your.app.id
```

To remove the override:

```bash
flatpak override --user --reset your.app.id
```

## Supported Applications

| App ID | Supported | Notes |
|--------|-----------|-------|
| com.dingtalk.DingTalk | ✅ | |
| com.synology.SynologyDrive | ✅ | |
| com.tencent.WeChat | ✅ | |
| us.zoom.Zoom | ✅ | |
| me.timschneeberger.GalaxyBudsClient | ❌ | Uses Tmds.DBus (.NET), not compatible with libdbus hooks |
