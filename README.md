<div align="center">

# 🐔 Redneck Rampage for the WiFi Pineapple Pager 🍍

**Shotguns, moonshine and aliens in your pocket. Yeehaw.** 🤠

![Redneck Rampage running on a WiFi Pineapple Pager](img/hero.gif)

**[🚀 Get playing](#-get-playing)** ·
**[🎮 Buttons](#-buttons)** ·
**[💡 Tips](#-tips)** ·
**[🧠 How it works](#-how-it-works)** ·
**[🚧 Not done yet](#-not-done-yet)** ·
**[🔒 Why no download?](#-why-there-is-no-download)**

[![tests](https://github.com/lmacken/redneck-pager/actions/workflows/tests.yml/badge.svg)](https://github.com/lmacken/redneck-pager/actions/workflows/tests.yml)

</div>

Redneck Rampage (1997) on the Hak5 WiFi Pineapple Pager. It is
[Rednukem](https://github.com/NBlood/NBlood)'s game code on the engine of the
[Duke Nukem 3D port](https://github.com/lmacken/duke-pager). You build it yourself, with
two commands, and copy it over by USB. The free demo from 1997 is all you need.

## 💥 What you get

- 🖥️ **A sharp, full-screen picture** at the panel's own 480×222
- ⚡ **25 frames a second**, measured on a Pager, which is as fast as the panel goes
- 🌈 **Smooth light** in the panel's 65,536 colours, not the game's 256
- 🎮 **Six buttons that do it all**: fire while you sidestep, jump, crouch, items, map
- 🔊 **Sound effects** through the Pager's buzzer (no music)
- 📳 **It shakes** when Leonard gets hurt
- 💾 **Saved games**, and a USB keyboard if one is plugged in before the start
- 🐔 **Chickens**

## 🎬 In action

| | |
|:---:|:---:|
| ![Dynamite is lit with a match and thrown at a silo with a bullseye on it, which blows a hole into it](img/silo.gif)<br>🧨 Hit the bullseye, open the silo | ![Two big bearded men with shotguns, up close, while mosquitos fly in](img/billy-rays.gif)<br>🧔 Billy Ray, and Billy Ray |
| ![A mosquito the size of a dog is shot out of the air, and more come](img/mosquitos.gif)<br>🦟 Skeeter shootin' | ![An alien under a sign: he'll kick yer ass in the full game](img/alien.gif)<br>👽 The boss sends his regards |
| ![The player looks around on a road, is run over by a truck, and falls over](img/truck.gif)<br>🛻 Look both ways | ![A shotgun fired at an old man in a field, with chickens behind him](img/chickens.gif)<br>🐔 Get off my land |
| ![A shootout with the man behind the counter of a country store](img/store.gif)<br>🏪 No refunds | ![A fight between the hay bales in a barn](img/barn.gif)<br>🌾 Barn dance |

These come from the port itself, dot for dot, brightened a little for this page. Some of
the scenes were set up with cheats.

## 🚀 Get playing

**You need** Linux (or Windows with WSL), `git`, `curl`, `python3`, and
[Podman](https://podman.io) or Docker. On the Pager, firmware 2.1.0 or later.

### 1️⃣ Build it 🔨

```bash
git clone https://github.com/lmacken/redneck-pager
cd redneck-pager
tools/get-demo      # the demo from 1997, into data/
tools/package       # the program, into build/package/redneck/
```

☕ The first time, this downloads OpenWrt's compiler: 700 MB.

### 2️⃣ Copy it to the Pager 🔌

Connect the Pager by USB, then:

```bash
ssh root@172.16.52.1 mkdir -p /root/payloads/user/games
scp -O -r build/package/redneck root@172.16.52.1:/root/payloads/user/games/
scp -O data/REDNECK.GRP root@172.16.52.1:/root/payloads/user/games/redneck/
```

### 3️⃣ Play 🕹️

On the Pager: **Payloads → Games → Redneck Rampage**, and press any button.

> 💿 **Do you own the full game?** Copy its `REDNECK.GRP` instead. It should work, but
> nobody has tried it yet. If you do, please open an issue and say how it went!

## 🎮 Buttons

![What every button does](img/buttons.svg)

| | Press | To |
|:---:|---|---|
| 🚶 | D-pad | walk and turn |
| 🔫 | 🔴 Red | fire, also with Green held |
| 🚪 | 🟢 Green | open doors, press switches; after dying, start again |
| ↔️ | 🟢 Green + left / right | sidestep |
| 🦘 | 🟢 Green + up | jump |
| 🦆 | 🟢 Green + down | crouch, and again to stand up |
| 🔁 | ⚡ Power | next weapon |
| ↩️ | ⚡ Power + down | previous weapon |
| 🎒 | ⚡ Power + left / right | choose an item: moonshine, beer, moon pies ... |
| 🥃 | ⚡ Power, held and let go | use it |
| 🗺️ | ⚡ Power + up | map: over the game, by itself, off |
| 💾 | 🟢 Green + ⚡ Power | save (D-pad let go) |
| 📋 | 🔴 Red + 🟢 Green at once | menu (D-pad let go), also to load and to quit |

In menus and for questions, 🟢 is **yes** and 🔴 is **no**.

| | |
|:---:|:---:|
| ![The row of items at the bottom of the screen, with the moon pies chosen](img/items.png)<br>🥧 Power + left / right: your groceries | ![The map, seen from above](img/map.png)<br>🗺️ Power + up, twice: the map |

## 💡 Tips

- 🛻 **Stay off the road.** The truck does not brake.
- 🧨 **Dynamite takes two presses**: one lights it, the next throws it. Then look for
  something with a bullseye on it.
- 👽 **Find the alien.** The demo has no boss to fight, but one is waiting in the woods
  with a message.
- 💾 **Save often.** Green + Power. The first time it asks where: press Green twice.
  From then on it takes a short pause, and no questions.
- 🤫 **Cheating?** With a USB keyboard, type `rdall` for every weapon and item, or
  `rdelvis` to be invincible. The demo's own weapons are the crowbar, the pistol, the
  shotgun and the dynamite. The others do shoot, but it has no pictures of them. On
  the hardest level, cheats don't work.
- ⏱️ **How fast is it?** Put an empty file called `fpslog` in the game's folder on the
  Pager. After you quit, `fps.log` is next to it.
- 🕹️ **Rather like 1997?** An empty file called `classic` in the same place brings the
  256 colours back.

## 🧠 How it works

The Pager is a small machine: a 580 MHz MIPS processor without floating point, and a
screen that is mounted sideways and takes 39 ms to receive a picture. A frame of this
game takes it about 16 ms of work, so there is time to spare.

| | |
|---|---|
| 🤠 **The game** | [Rednukem](https://github.com/NBlood/NBlood) by sirlemonhead and Nuke.YKT, who worked out Redneck Rampage's rules on top of Duke Nukem 3D's source. |
| 🔩 **The glue** | [frank-redneck](https://github.com/rh1tech/frank-redneck) by Mikhail Matveev had moved it onto [JFBuild](https://github.com/jonof/jfbuild), Jonathon Fowler's Build engine. |
| 🏎️ **The engine** | JFBuild as tuned for the [Duke port](https://github.com/lmacken/duke-pager): walls, floors and sprites go straight into the panel's own sideways 16-bit image, without floating point, while a second thread sends the last one. |
| 📟 **The Pager** | Its screen, buttons, buzzer and motor are in [`engine/pager/`](engine/pager), also from there. |

### 🐛 Squashed on the way

Found with the compiler's memory checkers on, in every corner of the demo's level, with
buttons pressed at random, and while filming the scenes above:

- 🕳️ The demo's scripts have one setting less than the full game's, so the ones after it
  went to the wrong places, and in some rooms the first bullet hole stopped the game.
- 🧨 Height counted 16 times too much in distances, so explosions hardly reached anything
  above or below them. The silo in the demo could not be opened.
- 👻 A sprite was still read after it had been deleted.
- 🎬 The movie player read words from odd addresses, which crashes on a MIPS processor.
- ➗ A missing picture in the menu led to a division by zero.
- 📏 Tables for the joystick, the mouse and the colours were read past their ends.

And by the tests, once there were some:

- 🔫 The demo has its own numbers for three kinds of shot. Billy Ray's shotgun and the
  old man's rifle never hit anything, and Leonard's shotgun and crowbar did next to no
  damage. **It is a harder game now, and a fairer one.**
- 🐌 It played 25 steps a second instead of 30, as many as there were pictures.
- 🚪 There was no way out of the help pages and the credits.
- 🌑 The game was not darkened behind the menu, which made it hard to read.
- 📼 Recording a demo crashed on a MIPS processor, for those odd addresses again.
- 🤴 The V in `rdelvis` opened the console.

Every file that was changed says so at its top, and [`engine/UPSTREAM`](engine/UPSTREAM)
has the exact versions to compare with.

## 🚧 Not done yet

- 💿 Only the free demo was tried so far.
- 🎵 There is no music.
- ❓ The help screen shows a PC's keys, and some options (video mode, controls, sound
  device) make no sense here.
- 📼 The demo's own recorded game (`DEMO1.DMO`) is not played: Rednukem's are different.
- 🎚️ What you change in the options, keys aside, lasts until you quit.

## 🔒 Why there is no download

A built copy of this game cannot be passed on without breaking a licence:

- **The game's code** is under the [GNU GPL](engine/GPL.TXT), version 2. A program with
  GPL code in it may only be passed on under the GPL as a whole, with no further
  restrictions (sections 2 and 6).
- **The Build engine** it runs on is under Ken Silverman's
  [own licence](engine/jfbuild/buildlic.txt): over the internet only, free of charge,
  nothing commercial. Those are further restrictions.

The source is another matter: here every file stays under its own licence, and both let
you change it, build it and run it for yourself. So that is what is published, and the
building is left to you. **Please don't pass on what you built**, as a file or on a
Pager, sold or free.

**The game's data** belongs to its owners and is not here either. `tools/get-demo`
downloads the demo from the Internet Archive and unpacks it on your computer.

This is a careful reading of the licences, not legal advice. If you hold rights in any of
this and see something wrong, or would allow more, please open an issue.

## 🔧 Hacking on it

| | |
|---|---|
| 🎯 `engine/` | Rednukem and its libraries (`UPSTREAM` says which commits) |
| 📟 `engine/pager/` | everything that is the Pager's: screen, buttons, sound |
| 📦 `payloads/` | the payload |
| 🛠️ `tools/` | getting the demo, packaging |
| 🧪 `tests/` | what has to work, tried in an emulator of the Pager's processor ([how](tests/README.md)) |

```bash
tests/setup     # once: a compiler and a container, with podman or docker
tests/run       # builds it four ways and plays the demo, in two minutes or so
```

GitHub runs the same tests for every push to `main` and every pull request.

`engine/Makefile.pager` also builds the game for your own computer and without a screen:
it then takes its buttons from the command line and writes pictures to files. That is how
the scenes above were made. [`pager_headless.c`](engine/pager/pager_headless.c) lists the
options.

## 📜 Licence

- The game: GNU GPL, version 2. Its libraries, and what was written for the Pager, with
  the tools: version 2 or later.
- `engine/jfbuild/`, and in `engine/pager/` `pager_layer.c` and `direct*`: the Build
  engine's licence.
- The pictures of the game in `img/` show Redneck Rampage, © 1997 Xatrix Entertainment.
  They are here to show what this is, and are not under the GPL.

[LICENSE.txt](LICENSE.txt) says where each licence is, and [NOTICE.txt](NOTICE.txt) names
everybody whose work is in this.

Made by a fan, for nothing. Redneck Rampage and WiFi Pineapple are trademarks of their
owners, who have nothing to do with it. 🍍
