# PlankSaver

A screen saver for the TV in [Plasma Bigscreen](https://plasma-bigscreen.org), which has none: after a while with nothing pressed, the screen just stays as it is until it turns off. PlankSaver shows a clock, the picture of the day, pictures from a folder, a fireplace, or waves of light with the time, the weather and what's on your media server instead. It waits while a film is open, and the first press of the remote takes it away without doing anything else.

Not made by KDE.

Written with the assistance of Claude, an AI model by Anthropic.

## How it works

- A small part runs in the background in Plasma Bigscreen. After the chosen minutes with nothing pressed (10 by default), it covers the screen.
- It doesn't come on while something keeps the screen on, as video players do while a film is open (paused too). It looks again every 30 seconds, and comes on once the film is closed, if still nothing has been pressed. If a film starts while it shows, as from a phone, it goes away.
- The first key on the remote (or the keyboard, or moving the mouse) takes it away. That key does nothing else, so it can't start or stop anything by accident.
- Plasma's own power settings still turn the screen off later; the screen saver shows until then.

What it shows:

| | |
|---|---|
| A clock | The time and date, large, on black. It moves to a new place each minute, so nothing stays long enough on one spot to mark the screen. |
| The picture of the day | Today's picture from Bing, NASA's Astronomy Picture of the Day, Wikimedia Commons, Flickr or Simon Stålenhag, with its title and who took it. It comes through Plasma's Picture of the Day wallpaper, so it needs the `kdeplasma6-addons` package; the clock shows until then, and when no picture can be had. |
| Pictures from a folder | The pictures in a folder and its folders inside, in a shuffled order, each fading into the next and drawing slowly closer. Drives and network shares mounted on the computer work too. |
| A fireplace | A fire burning in a brick fireplace: flames rising from the logs, glowing coals, sparks now and then, and the bricks flickering in its light. The flames are drawn by the computer's graphics chip as it goes, so they never repeat. |
| Waves | Rows of glowing dots on a sheet that ripples slowly, lit like folds of cloth, with four boxes along the bottom or across the middle of the screen: the time and date, the weather now, what's newest on your Jellyfin server and what was watched last. The boxes slide in from the right one at a time, stay three minutes, slide away to the left and come back 15 seconds later, so they don't mark the screen. |

A small clock can show over the pictures, or by the fire.

### Waves: where the boxes get their news

- **The weather** comes from [Open-Meteo](https://open-meteo.com), which is free and needs no account: pick your town in the settings, and it's asked every half hour, told only where the town is. Or it comes from a weather entity in Home Assistant, using the sign-in [PlankSecurity](https://github.com/plankstream/planksecurity) keeps on the TV, so nothing has to be signed in twice.
- **Newest and last watched** come from your Jellyfin server, using the sign-in [Plank Stream](https://github.com/plankstream/plank-stream) keeps (its Media Server settings). PlankSaver only asks; it never marks anything as played. An episode shows its show's poster, and something not finished shows how far it got.

## Settings

Open **PlankSaver** from the launcher.

| Setting | |
|---|---|
| Show it now | Shows the screen saver at once; any key takes it away |
| Screen saver | On or off |
| Starts after | 5, 10, 15, 30 or 60 minutes with nothing pressed |
| Shows | A clock, the picture of the day, pictures from a folder, a fireplace, or waves with the time, weather and media server |
| Picture of the day from | Where today's picture comes from |
| Folder | Pictures, a folder inside it, a mounted drive or share, or another folder typed in |
| Each picture shows for | 10 or 30 seconds, or 1 or 5 minutes |
| Clock on the pictures (Clock by the fire) | A small clock in the corner over the pictures or the fire |
| Boxes | For waves: along the bottom, or across the middle |
| Weather from | For waves: Open-Meteo, or Home Assistant |
| Town | For Open-Meteo: type the name and pick it from the list |
| Temperatures in | For Open-Meteo: from the region, Celsius or Fahrenheit |
| Weather entity | For Home Assistant: one of its weather entities |

The choices are kept in `~/.config/planksaverrc`.

After PlankSaver is updated, the part running in the background starts again as the new version by itself, once the screen saver isn't showing, so a new choice works without signing in again.

## Installing on openSUSE

```
sudo zypper ar -f https://download.opensuse.org/repositories/home:nhaas1234:PlankStream/openSUSE_Tumbleweed/ plank-stream
sudo zypper ref
sudo zypper in plasma6-bigscreen planksaver
```

On Slowroll, use `openSUSE_Slowroll` in the address instead. It starts by itself at the next sign-in to Plasma Bigscreen; opening **PlankSaver** from the launcher starts it at once.

### On Kalpa

Kalpa's system is read-only, so packages go in with `transactional-update` and take effect after a restart. Plasma Bigscreen isn't there at first, so it goes in too:

```
sudo zypper ar -f https://download.opensuse.org/repositories/home:nhaas1234:PlankStream/openSUSE_Tumbleweed/ plank-stream
sudo transactional-update --continue pkg install plasma6-bigscreen planksaver
sudo reboot
```

`--continue` builds on the newest snapshot, so an update Kalpa has installed but not yet started isn't lost. It starts by itself when you sign in to Plasma Bigscreen.

## Building

Needs Qt 6 (with Qt Shader Tools to build), KDE Frameworks 6 (CoreAddons, I18n, IdleTime, Kirigami), [LayerShellQt](https://invent.kde.org/plasma/layer-shell-qt) and [bigscreen-ui](https://invent.kde.org/libraries/bigscreen-ui). The picture of the day uses Plasma's Picture of the Day wallpaper (kdeplasma-addons) when it's there, at run time.

```
cmake -B build -DCMAKE_INSTALL_PREFIX=/usr
cmake --build build
sudo cmake --install build
```

## Languages

PlankSaver is in English. In the settings, **Language** chooses the language, or follows the system's. It changes after a restart, which the setting offers.

### Adding a language

No building needed:

1. Copy the template, [`po/planksaver.pot`](po/planksaver.pot), and name it for the language: `de.po`, `es.po`, `pt_BR.po` and so on. A translation tool such as Lokalize or Poedit can start one from the template too.
2. Translate what you like. Lines left empty show in English.
3. Put the file in `~/.local/share/planksaver/translations/` (for everyone on the computer: `/usr/share/planksaver/translations/`).
4. Restart PlankSaver. The language is in the list; choose it.

PlankSaver compiles the file itself at start-up, so gettext's tools aren't needed. Compiled `.mo` files work as well.

To share a translation, send the `.po` file or open a pull request adding it as `po/LANG/planksaver.po`. When the text changes, `po/update.sh` refreshes the template and every translation from the source.

The screen saver picks up a new language at the next sign-in, as it runs in the background.

## Licence

GPL-2.0-or-later. The metadata and icon are CC0-1.0.
