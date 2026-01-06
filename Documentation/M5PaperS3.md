# M5Stack Paper S3

## SD Card

### Format

The firmware mounts the SD card using ESP-IDF's FAT VFS (`esp_vfs_fat_sdspi_mount`), so the SD card must be formatted with a **FAT filesystem**.

Recommended:

- FAT32
- MBR partition table
- Single partition

If mounting fails, the firmware logs: "Ensure the card is formatted with FAT."

### Mount point

On device, the SD card is mounted at:

- `/sdcard`

If multiple SD card devices exist, mount points can be numbered:

- `/sdcard0`, `/sdcard1`, ...

### Folder / file layout

Create these directories at the root of the SD card:

- `/settings/`
- `/app/` (optional; only if you want apps on SD)

#### Boot configuration (optional)

Tactility tries to load `boot.properties` from SD first, and falls back to `/data/settings/boot.properties`.

- Path on SD:
  - `/sdcard/settings/boot.properties`

Example `boot.properties`:

```properties
launcherAppId=Launcher
# autoStartAppId=SomeAppId
```

#### Wi-Fi provisioning (optional)

Provisioning files are imported from the `settings` folder on boot.

- Path on SD:
  - `/sdcard/settings/*.ap.properties`

Example `/sdcard/settings/home.ap.properties`:

```properties
ssid=SomeWifiName
password=yourplaintextpassword
autoConnect=true
autoRemovePropertiesFile=false
channel=0
```

If `autoRemovePropertiesFile=true`, the provisioning file is deleted after successful import.

#### Apps on SD card (optional)

Apps can be placed on the SD card and will be discovered at boot.

- Path on SD:
  - `/sdcard/app/<AppFolder>/manifest.properties`

Where `<AppFolder>` is a directory containing an app. The app must contain `manifest.properties`.

### Notes

- Tactility creates `/sdcard/tmp` automatically at runtime; you do not need to create it.
- Always eject/unmount the SD card cleanly to avoid corruption.

## Configuration

### Boot settings

The system tries to load boot settings from SD first, then falls back to the data partition.

Locations:

- `/sdcard/settings/boot.properties` (optional override)
- `/data/settings/boot.properties`

Properties:

- `launcherAppId` (required)
- `autoStartAppId` (optional)

### System settings

Location:

- `/data/settings/system.properties`

Properties:

- `language` (default: `en-US`; supported: `en-US`, `en-GB`, `nl-NL`, `nl-BE`, `fr-FR`)
- `timeFormat24h` (`true`/`false`, default: `true`)

### Wi-Fi settings

Location:

- `/data/settings/wifi.properties`

Properties:

- `enableOnBoot` (`true`/`false`)

### Wi-Fi provisioning (AP files)

Provisioning files are imported from the `settings` folder on boot.

Locations:

- `/data/settings/*.ap.properties`
- `/sdcard/settings/*.ap.properties`

Supported keys:

- `ssid`
- `password`
- `autoConnect`
- `autoRemovePropertiesFile`
- `channel` (optional)

## Development (install/run apps over Wi-Fi)

Tactility includes an experimental Development feature that starts an unsecured HTTP server on the device to install and run apps over Wi-Fi.

### Enable it

Option A: On-device UI

- Open the **Development** app.
- Toggle **Enable** to start the server.
- Toggle **Enable on boot** to persist the setting.

Option B: Settings file

- Create/edit `/data/settings/development.properties`:

```properties
enableOnBoot=true
```

### What it exposes

When enabled, the device listens on:

- `http://<device-ip>:6666`

Endpoints:

- `GET /info`
- `PUT /app/install` (multipart upload; part name must be `elf`)
- `POST /app/run?id=<AppId>`
- `PUT /app/uninstall?id=<AppId>`
