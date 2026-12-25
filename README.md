# wecom-linux

`wine-wecom`: unofficial Arch Linux package of WeCom (企业微信) 5 on a Wine that is patched for it, with working screen sharing in WeCom meetings under Wayland.

This repository contains packaging files and Wine patches only. WeCom is proprietary software by Tencent; the build downloads it from Tencent.

## Install

> **Warning:** WeCom 5 opens the chat history that an older WeCom left in `~/Documents/WXWork`. Back that directory up first. An older version may not be
> able to read it afterwards.

```sh
cp -a --reflink=auto ~/Documents/WXWork ~/WXWork-backup
```

From the [AUR](https://aur.archlinux.org/packages/wine-wecom), with any AUR helper:

```sh
yay -S wine-wecom
```

Or from this repository:

```sh
git clone https://github.com/0ekk/wecom-linux.git
cd wecom-linux
makepkg -si
```

The build downloads about 800 MB and the installed package takes 2.4 GB. If the download of `InstMsiA.exe` from web.archive.org stops with error 503, run the same
command again; that server is overloaded at times. Start WeCom from the application menu afterwards. The first start takes about
20 seconds longer, because it creates the Windows environment.

If `deepin-wine-wecom` is installed, quit WeCom from its tray icon before you start. pacman then asks whether to remove that package. Its settings in
`~/.deepinwine/Deepin-WXWork` stay where they are. You have to log in again.

## Upgrade

Upgrade with your AUR helper, or run `git pull` and `makepkg -si` in this repository. Then quit WeCom from its tray icon and start it again. WeCom's own updater is switched off, because the program directory
belongs to the package.

## Uninstall

```sh
sudo pacman -R wine-wecom
```

This keeps your data. Delete it yourself if you no longer need it:

| Directory | Content |
| --- | --- |
| `~/.local/share/wine-wecom` | Login and settings |
| `~/Documents/WXWork` | Chat history and received files |

## Screen sharing under Wayland

WeCom reads the screen in a way that only returns black under Wayland. A small preloaded library takes the picture from the desktop's own screen sharing
service instead.

**First use:** share the screen in a meeting. Your desktop asks which monitors to share. Select every monitor you may want to show and confirm. Later shares
start without asking.

**Ask again next time**, for example to choose other monitors:

```sh
/usr/lib/wecom-share/wecom-share-helper --forget
```

Until you do this, programs running as your user can trigger a screen capture through the same mechanism without a new question.

| Setup | Status |
| --- | --- |
| KDE Plasma | Tested |
| Other desktops with a ScreenCast portal | Not tested. Viewers may see a second, frozen cursor |
| Xwayland scale other than 100% | Not tested. The picture may be offset or have the wrong size |

## Known problems

- Articles of official accounts open as a white window. Other links work.

## Troubleshooting

**Viewers see a black screen**

1. Quit WeCom from its tray icon and start it again from the application menu.
2. Check the log: `journalctl --user -u wecom-share -n 30`
3. If the log shows no `capture requested` line, record what WeCom reads. Quit WeCom, then run:

   ```sh
   WECOM_SHARE_LOG=/tmp/wecom-share.log wine-wecom
   ```

## Files

| File | Purpose |
| --- | --- |
| `patches/`, `ci/` | Our Wine: patches and the build on GitHub Actions |
| `extract-client.sh`, `patch-client.py` | Unpack Tencent's installer and change a few bytes that do not work under Wine |
| `wine-wecom`, `settings.reg`, `xresources` | Start script and the settings it applies |
| `wecom-share-shim.c`, `wecom-streams.c`, `wecom-caption.c` | Library preloaded into Wine: screen sharing, downloads, title bars |
| `wecom-share-helper` | Gets the picture from the desktop (user service `wecom-share.service`) |
| `wecom-share.tmpfiles` | Keeps Wine's sockets out of the periodic `/tmp` cleanup |

Design, decisions and known limits: [package](docs/plans/2026-12-24-wecom5-package.md), [Wine build](docs/plans/2026-12-24-wine-ci-build.md),
[screen sharing](docs/plans/2026-12-23-wayland-screen-share.md)

## Licences

The Wine patches are LGPL-2.1-or-later. The releases contain the Wine binaries together with their source. WeCom and Microsoft's files are not part of this
repository or its releases.
