# deepin-wine-wecom

Unofficial Arch Linux package of WeCom (企业微信) running on Deepin Wine, with working screen sharing in WeCom
meetings under Wayland.

This repository contains packaging files only. WeCom is proprietary software by Tencent.

## Install

From the [AUR](https://aur.archlinux.org/packages/deepin-wine-wecom), with any AUR helper:

```sh
yay -S deepin-wine-wecom
```

Or from this repository. Two dependencies come from the AUR, so install them first:

```sh
yay -S --needed deepin-wine8-stable spark-dwine-helper
git clone -b 4.1.32.6005 https://github.com/0ekk/wecom-linux.git
cd wecom-linux
makepkg -si
```

The build downloads a deb of about 600 MB. Start WeCom from the application menu afterwards.

## Upgrade

Upgrade with your AUR helper, or run `git pull` and `makepkg -si` in this repository. Then quit WeCom from its tray icon and start it again.

> **Note:** when the bundled WeCom version changes, WeCom's own start script recreates the Wine prefix
> `~/.deepinwine/Deepin-WXWork` on the next start. Settings and login may be lost, so back the directory up first.

## Switching from `com.qq.weixin.work.deepin`

> **Warning:** removing the old package runs a script that deletes `~/.deepinwine/Deepin-WXWork` of every user under
> `/home`: settings, login and everything stored only there. `--noscriptlet` skips that script. Chat history is
> usually in `~/Documents/WXWork`, outside that directory, but check before you rely on it.

Quit WeCom from its tray icon first, then:

```sh
cp -a ~/.deepinwine/Deepin-WXWork ~/wecom-backup
sudo pacman -R --noscriptlet com.qq.weixin.work.deepin
yay -S deepin-wine-wecom
```

Without the removal step, pacman stops with "exists in filesystem" errors and changes nothing.

## Uninstall

```sh
sudo pacman -R deepin-wine-wecom
```

This keeps `~/.deepinwine/Deepin-WXWork` and `~/Documents/WXWork`. Delete them yourself if you no longer need them.

## Screen sharing under Wayland

WeCom reads the screen in a way that only returns black under Wayland. This package starts it with a small preloaded
library that takes the picture from the desktop's own screen sharing service instead. No WeCom file is modified. X11
sessions do not need this and start WeCom the usual way.

**First use:** share the screen in a meeting. Your desktop asks which monitors to share. Select every monitor you may
want to show and confirm. Later shares start without asking.

**Ask again next time**, for example to choose other monitors:

```sh
/usr/lib/wecom-share/wecom-share-helper --forget
```

Until you do this, programs running as your user can trigger a screen capture through the same mechanism without a new
question.

| Setup | Status |
| --- | --- |
| KDE Plasma | Tested |
| Other desktops with a ScreenCast portal | Not tested. Viewers may see a second, frozen cursor |
| Xwayland scale other than 100% | Not tested. The picture may be offset or have the wrong size |

## Troubleshooting

**Viewers see a black screen**

1. Quit WeCom from its tray icon and start it again from the application menu.
2. Check the log: `journalctl --user -u wecom-share -n 30`
3. If the log shows no `capture requested` line, record what WeCom reads. Quit WeCom, then run:

   ```sh
   WECOM_SHARE_LOG=/tmp/wecom-share.log /usr/lib/wecom-share/wecom-share-launch
   ```

**"WeCom is already running without screen-share support"**

WeCom was started some other way, or before the upgrade. Quit it from the tray icon and start it again.

**`fix-comctl32.sh`**

Not installed by the package. It replaces two empty `comctl32.dll` files in the Wine prefix with links to Wine's own
copies. Run it only if you need that, once, after the first start and with WeCom closed.

## Files

| File | Purpose |
| --- | --- |
| `wecom-share-shim.c` | Library preloaded into Wine |
| `wecom-share-helper` | Gets the picture from the desktop (user service `wecom-share.service`) |
| `wecom-share-launch` | Starts WeCom, used by the menu entry |
| `wecom-share.tmpfiles` | Keeps Wine's sockets out of the periodic `/tmp` cleanup |

Design, decisions and known limits: [docs/plans/2026-12-23-wayland-screen-share.md](docs/plans/2026-12-23-wayland-screen-share.md)
