"""cases.py - what is tested. See README.md.

Copyright (C) 2026 Luke Macken. GNU General Public License, version 2 or later.
"""
import math
import os
import re
import shutil
import signal
import struct
import subprocess
import time
import zipfile

from harness import DEVICE_PER_MODEL, ENGINE, PANEL_MS, WORK, model_ms

E1L1 = ["-v1", "-l1", "-s1"]
CASES = []


class Case:
    def __init__(self, name, func, cost, doc):
        self.name, self.func, self.cost, self.doc = name, func, cost, doc


def case(name, cost=1):
    def add(f):
        CASES.append(Case(name, f, cost, (f.__doc__ or "").strip().splitlines()[0]))
        return f
    return add


class Check(list):
    """Problems found; check(True) finds none."""

    def __call__(self, ok, problem):
        if not ok:
            self.append(problem)
        return ok

    def ran(self, r, code=0):
        if r.code == code:
            return True
        last = [x for x in r.out.splitlines() if x.strip()][-3:]
        self.append(f"exit {r.code}, not {code}; the last it said: " + " | ".join(last))
        return False


def clean(r):
    """What the sanitizers had to say."""
    found = re.findall(r"^(\S+:\d+:\d+: runtime error: .*|SUMMARY: .*Sanitizer.*)$", r.out, re.M)
    return sorted(set(found))


# Everything a case plays in the emulator is played once more on this machine,
# in a build that watches every memory access. PLAYS collects them.
PLAYS = []


def play(name, args, cost=1):
    PLAYS.append((name, args, cost))
    return args


# ---- it starts, and shows what it should ------------------------------------------------

TITLE = play("boot-title", ["--frames", "160", "--hash", "1", "--state", "5", "--dump", "10,150"])
LEVEL = play("boot-e1l1", E1L1 + ["--frames", "300", "--hash", "1", "--state", "20",
                                  "--dump", "60,280", "--sndout", "sound.wav"])


@case("boot-title")
def _(lab, golden, notes):
    """Starts without arguments, up to the menu"""
    c = Check()
    r = lab.run("boot-title", TITLE)
    if c.ran(r):
        c(r.at(5)["menu"] == -1, f"a menu before the title: {r.at(5)}")
        c(r.end["menu"] == 0, f"no menu after it: {r.end}")
        c.extend(golden.text("boot-title", r.hashes, 20))
    return c


@case("boot-e1l1")
def _(lab, golden, notes):
    """The demo's level comes up, with Leonard in it, and looks as it did"""
    c = Check()
    r = lab.run("boot-e1l1", LEVEL)
    if c.ran(r):
        e = r.end
        c(e["gm"] == 4 and e["level"] == "E1L1", f"not in E1L1: {e}")
        c(e["health"] == 100 and e["ammo"] == 48, f"not Leonard as he starts: {e}")
        c(350 < e["tics"] < 365, f"{e['tics']} tics in 12 seconds, not 360: the wrong speed")
        c.extend(golden.text("boot-e1l1", r.hashes, 20))
    return c


@case("boot-again")
def _(lab, golden, notes):
    """Two runs are the same run: what the other cases compare is worth comparing"""
    a = lab.run("boot-again-1", LEVEL)
    b = lab.run("boot-again-2", LEVEL)
    c = Check()
    c(a.hashes and a.hashes == b.hashes, "two runs of the same thing differ")
    c(a.wav() == b.wav(), "two runs sound different")
    return c


@case("boot-host")
def _(lab, golden, notes):
    """The Pager's processor draws and plays the same as this machine's"""
    c = Check()
    a, b = lab.run("boot-host", LEVEL), lab.run("boot-host", LEVEL, "host")
    pix = lambda r: [h.split()[4] for h in r.hashes]
    c(pix(a) and pix(a) == pix(b), "the pictures differ")
    c(a.wav() == b.wav(), "the sound differs")
    return c


# ---- the menus -----------------------------------------------------------------------------

MENU = play("menu-new-game", ["--frames", "560", "--state", "5", "--hash", "1",
    "--buttons", "80:green,140:green,200:up,220:green"])
QUIT = play("menu-quit", E1L1 + ["--frames", "700", "--state", "5", "--buttons",
    "120:red:6,122:green:4,150:up,180:green,220:green,300:green"])
BACK = play("menu-back", E1L1 + ["--frames", "330", "--state", "5", "--buttons",
    "120:red:6,122:green:4,160:down,170:down,180:down,200:green,240:red,280:red"])
# into the box that wants a password, and out of it again with the Pager's buttons
PASSWORD = play("menu-password", E1L1 + ["--frames", "330", "--state", "5", "--buttons",
    "60:red:6,62:green:4,80:down,90:down,100:down,110:green,130:green,150:green,"
    "180:red,240:red,270:red,300:red"])
# the pages of help, turned with down, and from the title those of the credits
HELP = play("menu-help", E1L1 + ["--frames", "330", "--state", "5", "--buttons",
    "60:red:6,62:green:4,80:down,90:down,100:down,110:down,120:green,160:down,200:red,250:red"])
CREDITS = play("menu-credits", ["--frames", "260", "--state", "5", "--buttons",
    "60:up,70:up,90:green,140:down,190:red"])
# records a game, ends it, waits for the demo of it, and quits from the menu over it
DEMO_QUIT = play("menu-demo-quit", E1L1 + ["-r", "--frames", "1200", "--state", "5", "--buttons",
    "100:up:30,150:red:6,152:green:4,180:up,195:up,210:green,250:green,"
    "750:red:3,765:up,780:green,810:green,890:green"], 2)


@case("menu-new-game")
def _(lab, golden, notes):
    """From the title to a level with the Pager's buttons, on the skill that was chosen"""
    c = Check()
    r = lab.run("menu-new-game", MENU)
    if c.ran(r):
        seen = [s["menu"] for s in r.states.values()]
        for m in (0, 100, 110):
            c(m in seen, f"menu {m} never came up")
        c(r.end["gm"] == 4 and r.end["level"] == "E1L1", f"no game started: {r.end}")
        c.extend(golden.text("menu-new-game", r.hashes, 40))
    return c


@case("menu-back")
def _(lab, golden, notes):
    """Red goes back out of the menus, and the game goes on where it stopped"""
    c = Check()
    r = lab.run("menu-back", BACK)
    if c.ran(r):
        c(r.at(150)["menu"] == 50, f"Red with Green is not the menu: {r.at(150)}")
        c(r.at(230)["menu"] == 202, f"Green did not open the options: {r.at(230)}")
        c(r.at(270)["menu"] == 50, f"Red did not go back: {r.at(270)}")
        c(r.end["gm"] == 4, f"still not back in the game: {r.end}")
        c(r.at(150)["tics"] == r.at(270)["tics"], "the game went on behind the menu")
    return c


@case("menu-password")
def _(lab, golden, notes):
    """The parental lock's password box can be left with the Pager's buttons"""
    c = Check()
    r = lab.run("menu-password", PASSWORD)
    if c.ran(r):
        c(r.at(170)["menu"] == 10001, f"no password box: {r.at(170)}")
        c(r.at(190)["menu"] == 200, f"Red did not close it: {r.at(190)}")
        c(r.end["gm"] == 4, f"not back in the game: {r.end}")
    return c


@case("menu-help")
def _(lab, golden, notes):
    """There is a way out of the pages of help and of the credits: Red"""
    c = Check()
    r = lab.run("menu-help", HELP)
    if c.ran(r):
        c((r.at(150)["menu"], r.at(190)["menu"]) == (400, 401), f"no pages of help: {r.at(150)}, {r.at(190)}")
        c(r.at(240)["menu"] == 50, f"Red does not leave the help: {r.at(240)}")
        c(r.end["gm"] == 4, f"not back in the game: {r.end}")
    r = lab.run("menu-credits", CREDITS)
    if c.ran(r):
        c(r.at(130)["menu"] >= 960 and r.at(180)["menu"] > r.at(130)["menu"], f"no credits: {r.at(130)}, {r.at(180)}")
        c(r.end["menu"] == 0, f"Red does not leave the credits: {r.end}")
    return c


@case("menu-quit")
def _(lab, golden, notes):
    """The menu's way out ends the program, which is how the payload gets the Pager back"""
    c = Check()
    r = lab.run("menu-quit", QUIT)
    if c.ran(r):
        c(r.end is None, "it was still running at the last frame")
        c((r.dir / "rednukem.cfg").exists(), "the settings were not written")
    return c


@case("menu-demo-quit", 2)
def _(lab, golden, notes):
    """Recording a demo, and quitting while it is shown"""
    c = Check()
    r = lab.run("menu-demo-quit", DEMO_QUIT)
    if c.ran(r):
        c(r.at(300)["gm"] == 2 and r.at(300)["tics"] > r.at(270)["tics"], f"no demo played: {r.at(300)}")
        c(r.end is None, "it was still running at the last frame")
    return c


# ---- the buttons ------------------------------------------------------------------------------

ALL = "40:r:2,43:d:2,46:a:2,49:l:2,52:l:2"          # RDALL: every weapon, every item
MOVE = play("play-move", E1L1 + ["--frames", "330", "--state", "1", "--hash", "1", "--buttons",
    "100:up:30,140:down:20,170:left:15,200:right:15,240:green:30,243:left:20,290:green:30,293:right:20"])
JUMP = play("play-jump-crouch", E1L1 + ["--frames", "300", "--state", "1", "--hash", "1",
    "--buttons", "100:green:20,103:up:15,150:green:10,153:down:3,220:green:10,223:down:3"])
FIRE = play("play-weapons", E1L1 + ["--frames", "300", "--state", "1", "--hash", "1",
    "--keys", "100:r:2,103:d:2,106:a:2,109:l:2,112:l:2",
    "--buttons", "80:red:3,150:power,200:power,250:red:12"])
# up to the store's door, press Green, and in; and the same without Green
DOOR = play("play-door", E1L1 + ["--frames", "240", "--state", "1", "--hash", "1",
    "--place", "349,0", "--buttons", "40:up:50,95:green,120:up:110"])
SHUT = E1L1 + ["--frames", "240", "--state", "1",
    "--place", "349,0", "--buttons", "40:up:50,120:up:110"]
SAVE = play("play-save-load", E1L1 + ["--frames", "620", "--state", "1", "--hash", "1", "--buttons",
    "80:up:30,120:green:20,125:power,180:green,200:green,"       # the first asks: new, and a name
    "250:up:40,310:green:20,315:power,"                          # the next does not
    "400:up:40,460:red:3,461:green:3,480:down,500:green,520:green,540:green"])
FIGHT = play("play-fight", E1L1 + ["--frames", "600", "--state", "1", "--hash", "1",
    "--keys", ALL, "--buttons",
    # sidestepping, then fire; firing, then sidestep; both at once and a direction at once after
    "64:green:36,66:left:26,74:red:15,110:red:40,120:green:25,122:right:20,"
    "170:red:20,171:green:20,172:left:15,"
    # another weapon while firing, while sidestepping, and right after it
    "210:red:55,213:power,270:green:40,272:right:15,280:power,284:power,288:power,"
    "420:power,424:power,428:power,432:power,436:power,"
    # Red and Green, but not at once; then at once
    "340:red:12,350:green:4,560:green:4,562:red:4"])
ITEMS = play("play-items", E1L1 + ["--frames", "560", "--state", "1", "--hash", "1",
    "--keys", ALL,
    "--buttons", "100:power:30,105:right,115:right,150:power:10,154:left,180:power:20,"
    # the map, twice more to put it away; the weapon before; walking on with Power
    "230:power:6,232:up,250:power:6,252:up,270:power:6,272:up,300:power:6,302:down,"
    "340:up:60,350:power:3,380:power:12,383:left:20,430:power:20"])
KEYBOARD = play("play-keyboard", E1L1 + ["--frames", "300", "--state", "1", "--keys",
    "100:up:30,140:down:20,170:left:15,200:right:15,230:rctrl:3,260:esc,275:down,285:down"])
# every letter, number and sign once, and then some steps
EVERY = play("play-every-key", E1L1 + ["--frames", "330", "--state", "1", "--keys",
    ",".join(f"{40 + i * 5}:{k}:2" for i, k in enumerate("1234567890-=qwertyuiop[]asdfghjkl;'`\\zxcvbnm./")) +
    ",290:up:30"])


def turned(a, b):
    return (b - a + 1024) % 2048 - 1024


@case("play-move")
def _(lab, golden, notes):
    """D-pad: walk and turn; with Green held, sidestep"""
    c = Check()
    r = lab.run("play-move", MOVE)
    if not c.ran(r):
        return c

    def step(a, b):
        """how far it went between two frames: ahead, and to the right"""
        s, e = r.at(a), r.at(b)
        dx, dy, t = e["x"] - s["x"], e["y"] - s["y"], s["ang"] * math.pi / 1024
        return dx * math.cos(t) + dy * math.sin(t), -dx * math.sin(t) + dy * math.cos(t)

    c(step(99, 130)[0] > 1000, f"up did not walk: {step(99, 130)}")
    c(step(141, 160)[0] < -300, f"down did not back up: {step(141, 160)}")
    c(turned(r.at(169)["ang"], r.at(190)["ang"]) < -100, "left did not turn left")
    c(turned(r.at(199)["ang"], r.at(220)["ang"]) > 100, "right did not turn right")
    c(step(242, 268)[1] < -300, f"Green and left did not step left: {step(242, 268)}")
    c(step(292, 318)[1] > 300, f"Green and right did not step right: {step(292, 318)}")
    c(r.at(242)["ang"] == r.at(318)["ang"], "it turned while stepping aside")
    c.extend(golden.text("play-move", r.hashes, 30))
    return c


@case("play-jump-crouch")
def _(lab, golden, notes):
    """Green with up jumps, Green with down crouches until pressed again"""
    c = Check()
    r = lab.run("play-jump-crouch", JUMP)
    if c.ran(r):
        eye = lambda f: r.at(f)["eye"]
        c(max(eye(f) for f in range(103, 125)) > eye(99) + 4000, "it did not jump")
        c(r.at(118)["x"] != r.at(100)["x"], "it did not go forward while jumping")
        c(eye(200) < eye(99) * 0.6, f"it did not crouch: eye {eye(200)}, standing {eye(99)}")
        c(eye(290) > eye(99) * 0.9, f"it did not stand up again: eye {eye(290)}")
        c.extend(golden.text("play-jump-crouch", r.hashes, 30))
    return c


@case("play-weapons")
def _(lab, golden, notes):
    """Red fires, Power takes the next weapon; RDALL works from a keyboard"""
    c = Check()
    r = lab.run("play-weapons", FIRE)
    if c.ran(r):
        c(r.at(99)["ammo"] < 48, "Red did not fire the pistol")
        c(r.at(148)["ammo"] == 200, "RDALL gave no ammunition")
        c(r.at(190)["weapon"] == 2, f"Power did not change the weapon: {r.at(190)['weapon']}")
        c(r.at(240)["weapon"] == 3, f"nor a second time: {r.at(240)['weapon']}")
        c(r.at(290)["ammo"] < 200, "the third weapon did not fire")
        c.extend(golden.text("play-weapons", r.hashes, 30))
    return c


@case("play-fight")
def _(lab, golden, notes):
    """Firing, sidestepping and changing weapons at the same time is no menu; Red and Green at once is"""
    c = Check()
    r = lab.run("play-fight", FIGHT)
    if c.ran(r):
        opened = [f for f, s in r.states.items() if s["menu"] != -1]
        c(opened and min(opened) >= 562, f"a menu in the middle of a fight, at frame {min(opened or [0])}")
        c(r.end["menu"] == 50, f"Red and Green at once is not the menu: {r.end}")
        for a, b, what in ((73, 90, "sidestepping"), (109, 150, "standing"), (169, 192, "both at once")):
            c(r.at(b)["ammo"] < r.at(a)["ammo"], f"no shot fired, {what}")
        for a, b, what in ((73, 90, "with a shot"), (121, 143, "after the first shot"), (171, 188, "both at once")):
            s, e = r.at(a), r.at(b)
            c(s["ang"] == e["ang"] and math.hypot(e["x"] - s["x"], e["y"] - s["y"]) > 300,
              f"no sidestep, {what}: {s} {e}")
        c([r.at(f)["weapon"] for f in (212, 235, 338)] == [1, 2, 5],
          f"Power four times: {[r.at(f)['weapon'] for f in (212, 235, 338)]}, not 1, 2, 5")
        went = [s["weapon"] for f, s in sorted(r.states.items()) if 419 <= f < 555]
        went = [w for i, w in enumerate(went) if not i or w != went[i - 1]]
        c(len(went) == 6, f"Power five times, quickly, gave {len(went) - 1} changes: {went}")
        c(r.at(262)["ammo"] < r.at(235)["ammo"], "Red did not go on firing with the new weapon")
        c.extend(golden.text("play-fight", r.hashes, 30))
    return c


@case("play-items")
def _(lab, golden, notes):
    """Power with the D-pad: choose an item, the map, the weapon before; held, it uses the item"""
    c = Check()
    r = lab.run("play-items", ITEMS)
    if c.ran(r):
        items = [r.at(f)["item"] for f in (99, 112, 125, 165)]
        c(items[1] != items[0] and items[2] != items[1], f"right does not choose: {items}")
        c(items[3] == items[1], f"left does not go back: {items}")
        c(r.at(99)["ang"] == r.at(170)["ang"], "it turned while choosing")
        c([r.at(f)["map"] for f in (229, 245, 265, 285)] == [0, 1, 2, 0], "the map did not come and go")
        c(r.at(299)["weapon"] != r.at(330)["weapon"], "down did not change the weapon")
        c(r.at(349)["weapon"] != r.at(375)["weapon"], "Power did not, walking")
        c(r.at(349)["y"] != r.at(395)["y"] or r.at(349)["x"] != r.at(395)["x"], "it stopped walking")
        c(r.at(379)["ang"] == r.at(391)["ang"], "it turned with Power held")
        c(r.at(393)["ang"] != r.at(402)["ang"], "it did not turn with Power let go")
        c.extend(golden.text("play-items", r.hashes, 30))
    return c


@case("play-keyboard")
def _(lab, golden, notes):
    """A USB keyboard: the arrows walk and turn, the right Ctrl fires, Esc is the menu"""
    c = Check()
    r = lab.run("play-keyboard", KEYBOARD)
    if c.ran(r):
        way = lambda a, b: math.hypot(r.at(b)["x"] - r.at(a)["x"], r.at(b)["y"] - r.at(a)["y"])
        c(way(99, 130) > 1000 and way(141, 160) > 300, "the arrows do not walk")
        c(turned(r.at(169)["ang"], r.at(190)["ang"]) < -100, "left did not turn left")
        c(turned(r.at(199)["ang"], r.at(220)["ang"]) > 100, "right did not turn right")
        c(r.at(250)["ammo"] < r.at(229)["ammo"], "the right Ctrl did not fire")
        c(r.end["menu"] == 50, f"Esc is not the menu: {r.end}")
    return c


@case("play-every-key")
def _(lab, golden, notes):
    """None of a keyboard's keys opens the console, where all the others would end up"""
    c = Check()
    r = lab.run("play-every-key", EVERY)
    if c.ran(r):
        way = math.hypot(r.end["x"] - r.at(289)["x"], r.end["y"] - r.at(289)["y"])
        c(way > 1000, f"after all of them the arrows walk only {way:.0f}: {r.end}")
    return c


@case("play-door")
def _(lab, golden, notes):
    """Green opens a door, and without it that stays shut"""
    c = Check()
    r, shut = lab.run("play-door", DOOR), lab.run("play-door-shut", SHUT)
    if c.ran(r) and c.ran(shut):
        way = lambda r: math.hypot(r.at(238)["x"] - r.at(119)["x"], r.at(238)["y"] - r.at(119)["y"])
        c(way(shut) < 150, f"he got {way(shut):.0f} far without Green: that proves nothing")
        c(way(r) > 1500, f"he got only {way(r):.0f} far with Green")
        c.extend(golden.text("play-door", r.hashes, 30))
    return c


@case("play-save-load")
def _(lab, golden, notes):
    """Green with Power saves: the first time with two more presses, then at once; the menu loads"""
    c = Check()
    r = lab.run("play-save-load", SAVE)
    if c.ran(r):
        first, saved, away, back = r.at(240), r.at(330), r.at(455), r.at(560)
        place = lambda s: (s["x"], s["y"], s["ang"])
        near = lambda a, b: math.hypot(a["x"] - b["x"], a["y"] - b["y"]) < 100
        c(r.at(150)["menu"] == 350 and r.at(210)["menu"] == -1, "the first time: no menu, or it stays")
        c(all(s["menu"] == -1 for f, s in r.states.items() if 210 < f < 455), "it asked again")
        c((r.dir / "save0000.esv").exists(), "no save0000.esv")
        c(not near(first, saved) and not near(away, saved), "it never went away from where it saved")
        c(near(back, saved), f"not back where it saved last: {place(saved)}, {place(back)}")
        c.extend(golden.text("play-save-load", r.hashes, 30))
    return c


# ---- what the others do to Leonard, and he to them ------------------------------------------------

# He is put next to somebody, and cannot be hurt there until RDELVIS is typed.
MORTAL = "45:r:2,48:d:2,51:e:2,54:l:2,57:v:2,60:i:2,63:s:2"
HARD = ["-v1", "-l1", "-s3"]
HURT = {}
for who, place in (("billy-ray", "9,3"), ("coot", "34,3"), ("mosquitos", "41,1")):
    HURT[who] = play(f"hurt-{who}", HARD + ["--place", place, "--frames", "900", "--state", "1",
        "--hash", "1", "--vibrate", "--keys", MORTAL, "--buttons", "700:green"])

    def hurt(lab, golden, notes, who=who):
        c = Check()
        r = lab.run(f"hurt-{who}", HURT[who])
        if c.ran(r):
            low = min(s["health"] for f, s in r.states.items() if s["gm"] == 4 and f < 700)
            c(low < 70, f"he is down to {low} only")
            c(re.search(r"^vibrate \d+ \d+$", r.out, re.M), "the motor never ran")
            notes.append(f"down to {max(low, 0)}")
            c.extend(golden.text(f"hurt-{who}", r.hashes, 50))
        return c
    hurt.__doc__ = {"billy-ray": "Billy Ray's shotgun hits, and the motor runs for it",
                    "coot": "So does the old man's rifle",
                    "mosquitos": "Mosquitos sting"}[who]
    case(f"hurt-{who}")(hurt)

# each weapon by its key, and somebody in front of it: the crowbar takes the longest, five a blow
SHOOT = {"crowbar": (1, "363,2", "80:left:4,88:up:300,100:red:290"),
         "pistol": (2, "9,3", "80:right:6," + ",".join(f"{f}:red:3" for f in range(100, 380, 15))),
         "shotgun": (3, "9,3", "80:right:3,100:red:3,130:red:3,160:red:3,190:red:3")}
for gun, (key, place, buttons) in SHOOT.items():
    SHOOT[gun] = play(f"shoot-{gun}", E1L1[:2] + ["-s1" if gun == "crowbar" else "-s3", "--place", place, "--frames", "400", "--state", "1", "--hash", "1",
        "--keys", f"45:r:2,48:d:2,51:a:2,54:l:2,57:l:2,75:{key}:2", "--buttons", buttons])

    def shoot(lab, golden, notes, gun=gun, key=key):
        c = Check()
        r = lab.run(f"shoot-{gun}", SHOOT[gun])
        if c.ran(r):
            c(r.at(99)["weapon"] == key - 1, f"that is weapon {r.at(99)['weapon']}")
            fell = [f for f, s in sorted(r.states.items()) if s["kills"]]
            if c(fell, "he only got angry"):
                notes.append(f"after {(fell[0] - 100) * .04:.1f} s")
            c.extend(golden.text(f"shoot-{gun}", r.hashes, 30))
        return c
    shoot.__doc__ = f"Leonard's {gun} gets somebody down"
    case(f"shoot-{gun}")(shoot)

DIE = play("play-die", E1L1 + ["--frames", "560", "--state", "1", "--hash", "1", "--keys", ALL,
    "--buttons", "80:power,120:power,160:power,220:red:3,500:green"])
ELVIS = play("play-elvis", E1L1 + ["--frames", "420", "--state", "1", "--hash", "1", "--keys",
    ALL + ",60:r:2,63:d:2,66:e:2,69:l:2,72:v:2,75:i:2,78:s:2",
    "--buttons", "90:power,130:power,170:power,230:red:3"])
SILO = play("play-silo", HARD + ["--place", "16500,-40928,0", "--frames", "400", "--state", "1", "--hash", "1",
    "--keys", "5:r:2,8:d:2,11:a:2,14:l:2,17:l:2,32:5:2", "--buttons", "130:red:4,176:red:4,300:up:60"])


@case("play-die")
def _(lab, golden, notes):
    """Dynamite that is lit and not thrown kills; Leonard stays dead until Green starts the level again"""
    c = Check()
    r = lab.run("play-die", DIE)
    if c.ran(r):
        c(r.at(260)["health"] == 100, f"dead before it went off: {r.at(260)}")
        c(r.at(320)["health"] <= 0 and r.at(499)["health"] <= 0, "Leonard did not die")
        c(r.end["gm"] == 4 and r.end["health"] == 100 and r.end["ammo"] == 48,
          f"Green did not start the level again: {r.end}")
        c.extend(golden.text("play-die", r.hashes, 40))
    return c


@case("play-elvis")
def _(lab, golden, notes):
    """RDELVIS can be typed on a keyboard, and then the same dynamite does nothing"""
    c = Check()
    r = lab.run("play-elvis", ELVIS)
    if c.ran(r):
        c(r.at(260)["weapon"] == 10, f"no dynamite was lit: {r.at(260)}")
        c(r.end["health"] == 100 and r.end["gm"] == 4, f"it hurt all the same: {r.end}")
        c.extend(golden.text("play-elvis", r.hashes, 40))
    return c


@case("play-silo")
def _(lab, golden, notes):
    """Dynamite thrown at the bullseye opens the silo, which is higher up: explosions reach up"""
    c = Check()
    r = lab.run("play-silo", SILO)
    if c.ran(r):
        c(r.at(170)["doors"] == 0, "it was open to begin with")
        c(r.at(280)["doors"] == 3, f"it did not open: {r.at(280)}")
        c.extend(golden.text("play-silo", r.hashes, 40))
    return c


# ---- all of the level ----------------------------------------------------------------------

SWEEP = play("level", ["-v1", "-l1", "-s4", "--sweep", "4", "--frames", "6000", "--hash", "1"], 5)


@case("level", 6)
def _(lab, golden, notes):
    """E1L1 on the hardest skill: a look into every one of its sectors, four ways"""
    c = Check()
    r = lab.run("level", SWEEP)
    if c.ran(r):
        m = re.search(r"^sweep: (\d+) views$", r.out, re.M)
        if c(m, "it did not get to the end of the level"):
            notes.append(f"{m[1]} views")
        c.extend(golden.text("level", r.hashes, 100))
    return c


for n in range(1, 7):
    # with every weapon and invincible in five places, and as he starts on the hardest skill
    place, seed = (("99,3", 7), ("363,3", 7), ("9,3", 8), ("41,1", 6), ("34,3", 9), (None, 5))[n - 1]
    monkey = play(f"monkey-{n}", ["-v1", "-l1", "--monkey", str(seed), "--frames", "3000", "--hash", "1",
        "--state", "10"] + (["-s3", "--place", place, "--keys", "5:r:2,8:d:2,11:a:2,14:l:2,17:l:2"]
                            if place else ["-s4"]), 3)

    def bash(lab, golden, notes, n=n, monkey=monkey):
        c = Check()
        r = lab.run(f"monkey-{n}", monkey)
        if c.ran(r):
            c(r.end, "it was quit before the end: take another number for this one")
            c.extend(golden.text(f"monkey-{n}", r.hashes, 200))
        return c
    bash.__doc__ = "Two minutes of random buttons, menus and saved games included: " + \
        ("the barn", "the store", "the bar", "a field", "a farm", "from the start, and mortal")[n - 1]
    case(f"monkey-{n}", 4)(bash)


# ---- sound ------------------------------------------------------------------------------------

SHOTS = play("sound-shots", E1L1 + ["--frames", "400", "--state", "20", "--sndout", "sound.wav",
    "--buttons", "150:red:3,200:red:3,250:red:3,300:red:3"])


def loudness(w, a, b):
    part = w[int(a * 16000):int(b * 16000)]
    return math.sqrt(sum(x * x for x in part) / max(1, len(part)))


def tone(w, hz):
    """how much of one frequency there is"""
    t = 2 * math.pi * hz / 16000
    k, a, b = 2 * math.cos(t), 0.0, 0.0
    for x in w:
        a, b = x + k * a - b, a
    return math.sqrt(max(0, a * a + b * b - k * a * b)) / len(w)


@case("sound-shots", 2)
def _(lab, golden, notes):
    """A shot is heard, in the band that the buzzer can play, without a click at full scale"""
    c = Check()
    r = lab.run("sound-shots", SHOTS)
    if not c.ran(r):
        return c
    w = r.wav()
    c(abs(len(w) / 16000 - 16) < 0.3, f"{len(w) / 16000:.2f} s of sound for 16 s of game")
    for f in (150, 200, 250, 300):
        c(loudness(w, f * .04, f * .04 + .4) > 2000, f"the shot at frame {f} is not heard")
    part = w[6 * 16000:6 * 16000 + 8000]
    low = sum(tone(part, f) for f in range(100, 500, 40)) / 10
    band = sum(tone(part, f) for f in range(1500, 4000, 250)) / 10
    c(band > 3 * low, f"most of it is too low for the buzzer: {low:.0f} below 500 Hz, {band:.0f} above 1500")
    top = sum(abs(x) >= 32767 for x in w) / len(w)
    c(top < .02, f"{top * 100:.1f}% of it is flat at full scale")
    c.extend(golden.metric("sound-shots.rms", round(loudness(w, 0, 16)), .02))
    notes.append(f"shot {loudness(w, 6, 6.4):.0f}, whole {loudness(w, 0, 16):.0f}, flat {top * 100:.2f}%")
    return c


# ---- a level drawn straight into the panel's image ------------------------------------------

# A place with a wall in front, looked up at and shot at.
LOOKUP = "[KeyDefinitions]\nAim_Up = \"R\", \"\"\nFire = \"LCtrl\", \"\"\n"
# I takes the crosshair away: it can be seen through, and is in every picture.
DRAWN = {
    # menus, the help pages, the full map and the lines over the view, there and back
    "screens": E1L1 + ["--frames", "420", "--hash", "1", "--keys",
        "10:i:2,50:f1,65:down,80:esc,90:esc,100:tab,130:tab,160:tab,190:esc,215:down,240:esc,280:f11,310:esc,340:tab,370:esc"],
    # every corner of the level
    "level": ["-v1", "-l1", "-s4", "--sweep", "2", "--frames", "4000", "--hash", "1", "--keys", "10:i:2"],
    # to death, with the view on its side, and into the level again
    "death": E1L1 + ["--frames", "560", "--hash", "1", "--keys", ALL + ",20:i:2",
        "--buttons", "80:power,120:power,160:power,220:red:3,500:green"],
    # a smaller view with the status bar takes the old way
    "small": HARD + ["--monkey", "2", "--frames", "300", "--hash", "1",
        "--keys", "10:i:2,100:-,120:-,200:=,220:="],
}
for name, args in DRAWN.items():
    for how in ("screen", "direct"):        # (light is how everything else is drawn)
        play(f"draw-{name}-{how}", ["--draw", how] + args)

    def drawn(lab, golden, notes, name=name, args=args):
        c = Check()
        a, b = (lab.run(f"draw-{name}-{how}", ["--draw", how] + args, "host")
                for how in ("screen", "direct"))
        if not (c.ran(a) and c.ran(b) and c(len(a.hashes) == len(b.hashes), "not as many frames")):
            return c
        a, b = ([h.split() for h in r.hashes] for r in (a, b))
        c(all(x[:4] == y[:4] for x, y in zip(a, b)), "the game went differently")
        # Not the same: what is seen through (mixed from real colours, not from
        # a table of the palette's), what is behind a menu (darkened likewise),
        # a fade (of the picture, not of its palette), and the tint of what
        # stays while the player is outside the map.
        n = sum(x[4] != y[4] for x, y in zip(a, b))
        c.extend(golden.metric(f"draw-{name}.other", n, 0))
        notes.append(f"{len(a) - n} of {len(a)} pictures the same")
        return c
    drawn.__doc__ = f"The old way and the direct one draw the same pictures: {name}"
    case(f"draw-{name}")(drawn)


@case("draw-light")
def _(lab, golden, notes):
    """Smoothed light is as bright as the game's, and near its colours"""
    c = Check()
    for place in ("99,3", "363,3", "9,3", "41,1", "208,2"):
        p = []
        for how in ("direct", "light"):
            r = lab.run(f"draw-light-{place}-{how}", ["--draw", how, "-v1", "-l1", "-s2",
                "--place", place, "--dump", "70", "--frames", "72"], "host")
            if not c.ran(r):
                return c
            p.append((r.dir / "frame-70.ppm").read_bytes()[-480 * 222 * 3:])
        a, b = (sum(x) / len(x) for x in p)
        far = sum(abs(x - y) for x, y in zip(*p)) / len(p[0])
        c(abs(a - b) < 4, f"at {place}: brightness {a:.1f} became {b:.1f}")
        c(far < 6, f"at {place}: a colour is {far:.1f} off on average")
        notes.append(f"{a:.0f}/{b:.0f}")
    return c


RECIP = r"""
#include <stdio.h>
#include <string.h>
static int reciptable[2048];
%s
#define PAGER
#define krecipasm krecipfast
%s
#undef krecipasm
int main(void)
{
	unsigned n, bad = 0, all = 0, step = 1;
	for (int i = 0; i < 2048; i++) reciptable[i] = (int)((2048LL << 30) / (i + 2048));   // as initksqrt() does
	// every number up to 26 bits, either sign, and one in 61 of the rest
	for (n = 1; ; n += step) {
		if (krecipfast((int)n) != krecipasm((int)n) || krecipfast(-(int)n) != krecipasm(-(int)n)) bad++;
		all++;
		if (n >= 1u << 26) step = 61;
		if (n > 0x7fffffffu - 61) break;
	}
	printf("%%u %%u\n", bad, all);
	return 0;
}
"""


@case("slope-maths", 2)
def _(lab, golden, notes):
    """What a sloped floor asks at every pixel is the same without floating point"""
    c = Check()
    src = (ENGINE / "jfbuild/src/engine.c").read_text("latin-1")
    f = re.search(r"^static inline int krecipasm\(int i\)\n\{.*?^\}\n", src, re.M | re.S)
    if not c(f and "#ifdef PAGER" in f[0], "krecipasm() is not where it was"):
        return c
    d = WORK / "run/slope-maths"
    d.mkdir(parents=True, exist_ok=True)
    (d / "t.c").write_text(RECIP % (f[0], f[0]))
    p = subprocess.run(["gcc", "-O2", "-fno-strict-aliasing", "-fwrapv", "-o", str(d / "t"), str(d / "t.c")],
                       capture_output=True, text=True)
    if c(p.returncode == 0, f"it does not build: {p.stderr[:300]}"):
        r = subprocess.run([str(d / "t")], capture_output=True, text=True, timeout=60)
        bad, tried = map(int, r.stdout.split())
        c(tried > 1 << 26, f"only {tried} numbers were tried")
        c(not bad, f"{bad} of {tried} numbers come out differently")
        notes.append(f"{tried * 2 / 1e6:.0f} million numbers")
    return c


@case("aim")
def _(lab, golden, notes):
    """Looking up, a shot goes where the crosshair is"""
    c = Check()

    def setup(d):
        (d / "rednukem.cfg").write_text(LOOKUP)
    r = lab.run("aim", E1L1 + ["-m", "--place", "9,3", "--keys", "60:r:4,100:ctrl:4",
        "--dump", "98,135", "--frames", "138"], "host", setup=setup)
    if not c.ran(r):
        return c
    a, b = ((r.dir / f"frame-{f}.ppm").read_bytes()[-480 * 222 * 3:] for f in (98, 135))
    # what is darker on the wall around the middle of the screen
    hole = [(i // 3 % 480, i // 3 // 480) for i in range(0, len(a), 3)
            if sum(a[i:i + 3]) - sum(b[i:i + 3]) > 60 and 180 < i // 3 % 480 < 300
            and 40 < i // 3 // 480 < 175]
    if c(hole, "no hole in the wall"):
        x, y = (sum(p[i] for p in hole) / len(hole) for i in (0, 1))
        c(abs(x - 240) < 20 and abs(y - 111) < 20, f"the hole is at {x:.0f},{y:.0f}, not near 240,111")
        notes.append(f"hole at {x:.0f},{y:.0f}, crosshair at 240,111")
    return c


# ---- how fast -----------------------------------------------------------------------------------

for n in (1,):
    def perf(lab, golden, notes, n=n):
        c = Check()
        r = lab.run(f"perf-{n}", ["-v1", f"-l{n}", "-s4", "--sweep", "1", "--frames", "4000"],
                    count="cache")
        if not c.ran(r):
            return c
        rows = [v for f, v in r.frames() if f >= 40]    # after the level is loaded
        ms = sorted(model_ms(*v) for v in rows)
        mean, p95 = sum(ms) / len(ms), ms[int(len(ms) * .95)]
        insns = sum(v[0] for v in rows) / len(rows)
        c.extend(golden.metric(f"perf-{n}.insns", round(insns), .01))
        c.extend(golden.metric(f"perf-{n}.model_ms", round(mean, 3), .02))
        dev, dev95 = mean * DEVICE_PER_MODEL, p95 * DEVICE_PER_MODEL
        fps = 1000 / max(dev, PANEL_MS)
        c(dev < PANEL_MS, f"an average frame would take {dev:.0f} ms, more than the panel does")
        c(dev95 < PANEL_MS * 1.1, f"one frame in twenty would take {dev95:.0f} ms or more")
        notes.append(f"{insns / 1e6:.2f}M instructions a frame; estimate for a Pager: {dev:.0f} ms, "
                     f"one in twenty over {dev95:.0f} ms; shown at {fps:.0f} fps (the panel's "
                     f"limit is {1000 / PANEL_MS:.0f})")
        return c
    perf.__doc__ = f"What a frame of E1L{n} costs, over all its sectors, and the frame rate that makes"
    case(f"perf-{n}", 9)(perf)


# ---- the program that goes on the Pager -----------------------------------------------------------

KEYS = {"up": 103, "down": 108, "left": 105, "right": 106, "power": 116, "red": 304, "green": 305}


class Device:
    """The Pager's own build, running in the emulator's own time, with files
    for the panel, the motor and the log, and a pipe for the buttons. How fast
    this machine is must not matter: whoever uses it waits for what has to
    happen, and does not sleep and hope."""

    def __init__(self, lab, name, args):
        self.dir = d = WORK / "run" / name / "pager"
        if d.exists():
            shutil.rmtree(d)
        d.mkdir(parents=True)
        for f in ("panel", "vib"):
            (d / f).touch()
        os.mkfifo(d / "buttons")
        (d / "REDNECK.GRP").symlink_to(lab.grp)
        self.log = open(d / "log", "w")
        self.p = subprocess.Popen(
            [lab.qemu, "-cpu", "24KEc", str(ENGINE / "build/pager/redneck")] + args +
            ["--fb", "panel", "--input", "buttons", "--vibrator", "vib", "--pcm", "/nonexistent",
             "--fpslog", "fps"], cwd=d, stdout=self.log, stderr=subprocess.STDOUT)
        # (opened for both, so that this does not wait for the game to open it)
        self.pipe = open(d / "buttons", "r+b", buffering=0)

    def __enter__(self):
        return self

    def __exit__(self, *_):
        if self.p.poll() is None:
            self.p.kill()
            self.p.wait()
        self.pipe.close()
        self.log.close()

    def hold(self, *names):
        for n in names:
            self.pipe.write(struct.pack("<iiHHi", 0, 0, 1, KEYS[n], 1))

    def let_go(self, *names):
        for n in names:
            self.pipe.write(struct.pack("<iiHHi", 0, 0, 1, KEYS[n], 0))

    def press(self, *names, seconds=.15):
        self.hold(*names)
        time.sleep(seconds)
        self.let_go(*names)

    def panel(self):
        return (self.dir / "panel").read_bytes()

    def tics(self):
        """tics a second, for each second of a level"""
        f = self.dir / "fps"
        t = [float(x) for x in re.findall(r"tics ([\d.]+)/s", f.read_text())] if f.exists() else []
        return [x for x in t if x > 0]

    def until(self, what, seconds=60):
        end = time.time() + seconds
        while time.time() < end and self.p.poll() is None:
            if what():
                return True
            time.sleep(.01)
        return bool(what())


def differ(a, b):
    return sum(a[i:i + 2] != b[i:i + 2] for i in range(0, min(len(a), len(b)), 2))


@case("device", 8)
def _(lab, golden, notes):
    """The Pager's own build draws on its panel, turns when told to, keeps time, and stops when killed"""
    c = Check()
    with Device(lab, "device", E1L1) as g:
        # Not before the ship has crashed: from then on nothing moves by itself.
        if not c(g.until(lambda: len(g.tics()) > 10), f"it did not play: exit {g.p.poll()}, {g.tics()}"):
            return c
        a = g.panel()
        c(len(a) == 222 * 480 * 2, f"{len(a)} bytes on the panel")
        c(len(set(struct.unpack(f"<{len(a) // 2}H", a))) > 40, "next to nothing on the panel")
        time.sleep(.5)
        still = differ(a, g.panel())
        g.hold("left")
        turned = g.until(lambda: differ(a, g.panel()) > 40000, 20)
        g.let_go("left")
        c(still < 2000, f"{still} pixels changed with no button pressed: then turning proves nothing")
        c(turned, f"holding left changed {differ(a, g.panel())} pixels, waiting {still}")
        c(g.until(lambda: len(g.tics()) > 13), "it stopped playing")
        g.p.send_signal(signal.SIGTERM)
        code = g.p.wait(20)
        c(code == 128 + signal.SIGTERM, f"exit {code} when told to stop")
        c((g.dir / "vib").read_bytes()[:1] == b"0", "the motor is not switched off at the end")
        t = g.tics()[1:]                # (the first second is not a whole one)
        mean = sum(t) / len(t)
        c(28.5 < mean < 31.5, f"{mean:.1f} tics a second, not 30: {t}")
        notes.append(f"{mean:.1f} tics a second; {still} pixels changed waiting, over 40000 turning")
    return c


@case("device-quit", 7)
def _(lab, golden, notes):
    """The Pager's own build is quit with its buttons, which takes Red, Green and up"""
    c = Check()
    with Device(lab, "device-quit", E1L1) as g:
        if not c(g.until(lambda: len(g.tics()) > 1), f"it did not play: exit {g.p.poll()}"):
            return c
        def paused():
            """The game stops behind the menu: a while with no tics."""
            n = len(g.tics())
            return not g.until(lambda: len(g.tics()) > n, 2.5)
        c(not paused(), "it stands still before the menu is open")
        g.press("red", "green")
        if not c(g.until(paused, 12), "Red and Green at once did not open the menu"):
            return c
        g.press("up")                   # the last line: Quit Game
        time.sleep(.5)
        g.press("green")                # really?
        time.sleep(.5)
        def yes():
            g.press("green")
            return g.until(lambda: g.p.poll() is not None, .7)
        c(g.until(yes, 40), "Green did not end the game")
        c(g.p.poll() == 0, f"exit {g.p.poll()}")
        c((g.dir / "rednukem.cfg").exists(), "the settings were not written")
        c((g.dir / "vib").read_bytes()[:1] == b"0", "the motor is not switched off at the end")
    return c


@case("device-new-game", 7)
def _(lab, golden, notes):
    """On the Pager's own build, Green alone starts a game, also when there is no sound to wait for"""
    c = Check()
    with Device(lab, "device-new-game", []) as g:
        def started():                  # (there are tics in a level only)
            g.press("green")
            return g.until(g.tics, .7)
        c(g.until(started, 40), "no game")
        c(g.until(lambda: len(g.tics()) > 3, 20), f"it does not go on: {g.tics()}")
        c(g.p.poll() is None, f"it ended: exit {g.p.poll()}")
        c("no sound" in (g.dir / "log").read_text(), "it does not say that there is no sound")
    return c


@case("device-motor", 7)
def _(lab, golden, notes):
    """On the Pager's own build, a hit starts the motor, and it stops again"""
    c = Check()
    with Device(lab, "device-motor", ["-v1", "-l1", "-s4"]) as g:       # stung where he starts
        motor = lambda: (g.dir / "vib").read_bytes()[:1]
        if c(g.until(lambda: motor() == b"1", 40), "Leonard is hit, and the motor does not run"):
            # (until he is dead and nothing hits him any more)
            c(g.until(lambda: motor() == b"0" and not g.until(lambda: motor() == b"1", 1.5), 40),
              "the motor does not stop")
            c(g.p.poll() is None, f"the game ended: exit {g.p.poll()}")
    return c


@case("package", 3)
def _(lab, golden, notes):
    """tools/package makes the folder for the Pager: the program and every licence, none of the game's data"""
    c = Check()
    d = WORK / "run/package"
    if d.exists():
        shutil.rmtree(d)
    p = subprocess.run([str(ENGINE.parent / "tools/package")], capture_output=True, text=True,
                       env=dict(os.environ, PACKAGE_TO=str(d), PAGER_SDK=str(lab.sdk)))
    if not c(p.returncode == 0, f"exit {p.returncode}: {p.stderr[-300:]}"):
        return c
    want = {"redneck", "payload.sh", "NOTICE.txt", "GPL.TXT", "BUILDLIC.TXT", "MUSL.TXT"}
    have = {f.name for f in (d / "package/redneck").iterdir()}
    with zipfile.ZipFile(d / "redneck-pager.zip") as z:
        packed = {n: z.read(n) for n in z.namelist()}
    c(have == want, f"in the folder: {sorted(have)}")
    c(set(packed) == {f"redneck/{n}" for n in want}, f"in the zip: {sorted(packed)}")
    exe = packed["redneck/redneck"]
    c(exe[:6] == b"\x7fELF\1\1" and struct.unpack_from("<H", exe, 18)[0] == 8, "not a program for the Pager")
    phoff, phsize, phnum = struct.unpack_from("<I", exe, 28)[0], *struct.unpack_from("<HH", exe, 42)
    kinds = [struct.unpack_from("<I", exe, phoff + i * phsize)[0] for i in range(phnum)]
    c(3 not in kinds, "it needs a dynamic linker, which the Pager may not have as this one wants it")
    c(not any(b"KenSilverman" == v[:12] for v in packed.values()), "the game's data is in it")
    c(re.search(rb"commit \S+", packed["redneck/NOTICE.txt"]), "NOTICE.txt does not say which source it is of")
    notes.append(f"the program is {len(exe) / 1e6:.2f} MB")
    return c


@case("get-demo")
def _(lab, golden, notes):
    """tools/get-demo knows the game when it is there, and does not touch another REDNECK.GRP"""
    c = Check()
    d = WORK / "run/get-demo"
    if d.exists():
        shutil.rmtree(d)
    d.mkdir(parents=True)
    get = lambda: subprocess.run([str(ENGINE.parent / "tools/get-demo"), str(d)], timeout=30,
                                 capture_output=True, text=True, env=dict(os.environ, https_proxy="http://0.0.0.0:9"))
    (d / "REDNECK.GRP").write_bytes(b"KenSilverman the full game")
    p = get()
    c(p.returncode == 1 and "it stays" in p.stderr, f"exit {p.returncode}: {p.stderr}")
    c((d / "REDNECK.GRP").read_bytes() == b"KenSilverman the full game", "it was overwritten")
    (d / "REDNECK.GRP").write_bytes(lab.grp.read_bytes())
    p = get()
    c(p.returncode == 0 and "is here already" in p.stdout, f"exit {p.returncode}: {p.stdout}{p.stderr}")
    return c


@case("scripts")
def _(lab, golden, notes):
    """shellcheck has nothing to say about the shell scripts"""
    c = Check()
    root = ENGINE.parent
    for f in ("payloads/user/games/redneck/payload.sh", "tools/get-demo", "tools/package",
              "tests/setup"):
        p = subprocess.run(["shellcheck", str(root / f)], capture_output=True, text=True)
        c(p.returncode == 0, p.stdout.strip()[:600])
    return c


@case("docs")
def _(lab, golden, notes):
    """What README.md and tests/README.md link to is there, and the table of cases has them all"""
    c = Check()
    root = ENGINE.parent
    n = 0
    for f in ("README.md", "tests/README.md"):
        text = (root / f).read_text()
        for to in re.findall(r"\]\(([^)\s]+)\)", text):
            to, _, part = to.partition("#")
            if re.match(r"https?:", to):
                continue
            n += 1
            at = (root / f).parent / to if to else root / f
            if c(at.exists(), f"{f}: no {to}") and part and at.suffix == ".md":
                # as GitHub makes them: lower case, no signs, - for each space
                have = [re.sub(r"[^\w\- ]", "", h.lower()).replace(" ", "-")
                        for h in re.findall(r"^#+ (.*)$", at.read_text(), re.M)]
                c(part in have, f"{f}: no heading for #{part}")
    table = re.findall(r"^\| (`[^|]*`) \|", (root / "tests/README.md").read_text(), re.M)
    told = [re.sub(r"\*", ".*", x) for row in table for x in re.findall(r"`([^`]+)`", row)]
    for x in CASES:
        c(any(re.fullmatch(t, x.name) for t in told), f"tests/README.md does not say what {x.name} is")
    notes.append(f"{n} links")
    return c


# ---- the payload script ----------------------------------------------------------------------------------

def pager_stage(d, game="exit 0", grp="REDNECK.GRP", idle=(), light=6, also=(), refuses=False):
    """A folder that is the Pager as the payload sees it: every command and
    service only adds a line to calls.txt. The services in idle do not run.
    The screen's light is a file, and the game notes what it says."""
    def tool(path, body=""):
        path.write_text(f'#!/bin/bash\necho "$(basename "$0")${{*:+ $*}}" >> "{d}/calls.txt"\n{body}\n')
        path.chmod(0o755)
    for sub in ("bin", "initd", "home"):
        (d / sub).mkdir(parents=True)
    for t in ("LOG", "WAIT_FOR_INPUT", "ERROR_DIALOG", "PINEAPPLE_PINEAPD_STOP",
              "PINEAPPLE_PINEAPD_RESPAWN", "UI_TAKEOVER", "UI_RELEASE", "START_SPINNER"):
        tool(d / "bin" / t, "exit 1" if refuses and t == "UI_TAKEOVER" else "")
    for n, v in (("up", 1), ("a", 0)):
        (d / "leds" / f"{n}-led-blue").mkdir(parents=True)
        (d / "leds" / f"{n}-led-blue/brightness").write_text(f"{v}\n")
    for s in ("php8-fpm", "nginx", "bluetoothd", "pineapplepager", "pineapd"):
        tool(d / "initd" / s, '[ "$1" != running ]' if s in idle else "")
    tool(d / "home/redneck", f'[ -f REDNECK.GRP ] || exit 9\necho "the last line"\n'
         f'echo "light $(cat "{d}/light")" >> "{d}/calls.txt"\n{game}')
    (d / "light").write_text(f"{light}\n")
    for f in also:
        (d / "home" / f).touch()
    if grp:
        (d / "home" / grp).write_bytes(b"KenSilverman")


def payload(name, takeover=None, kill=False, **stage):
    d = WORK / "run" / name
    if d.exists():
        shutil.rmtree(d)
    pager_stage(d, **stage)
    env = dict(os.environ, _PAYLOAD_HOME=str(d / "home"), INITD=str(d / "initd"),
               LIGHTS=str(d / "leds"),
               BACKLIGHT=str(d / "light"), TMPDIR=str(d), PATH=f"{d}/bin:{os.environ['PATH']}")
    env.pop("TAKEOVER", None)
    env.pop("BRIGHT", None)
    if takeover:
        env["TAKEOVER"] = takeover
    script = ENGINE.parent / "payloads/user/games/redneck/payload.sh"
    p = subprocess.Popen(["bash", str(script)], env=env, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
    if kill:
        end = time.time() + 20
        while time.time() < end and "redneck" not in (
                (d / "calls.txt").read_text().splitlines() if (d / "calls.txt").exists() else []):
            time.sleep(.02)
        p.send_signal(signal.SIGTERM)
    p.communicate(timeout=30)
    time.sleep(.3)                      # what it starts in the background
    f = d / "calls.txt"
    return p, f.read_text().splitlines() if f.exists() else []


def gave_back(c, calls):
    game = calls.index("redneck")
    for s in ("bluetoothd", "pineapplepager", "pineapd", "nginx", "php8-fpm"):
        c(f"{s} stop" in calls[:game], f"{s} was not stopped for the game")
        c(f"{s} start" in calls[game:], f"{s} was not started again after it")


@case("payload")
def _(lab, golden, notes):
    """The payload stops the Pager's program for the game and starts it again"""
    c = Check()
    p, calls = payload("payload", grp="redneck.grp")
    if c("LOG Redneck Rampage" in calls and "WAIT_FOR_INPUT" in calls, f"nothing is said first: {calls}"):
        said = calls[calls.index("LOG Redneck Rampage"):calls.index("WAIT_FOR_INPUT")]
        c(len(said) <= 8 and all(len(x) <= 34 for x in said[1:]), f"too much for the Pager's screen: {said}")
        spin = [x for x in calls if x.startswith("START_SPINNER")]
        c(len(spin) == 1 and calls.index("WAIT_FOR_INPUT") < calls.index(spin[0]) < calls.index("pineapplepager stop"),
          f"no spinner while it loads: {calls}")
    if c("redneck" in calls, f"the game was not started: {calls}"):
        gave_back(c, calls)
    c(p.returncode == 0, f"exit {p.returncode}")
    return c


@case("payload-services")
def _(lab, golden, notes):
    """A service that did not run before the game does not run after it"""
    c = Check()
    p, calls = payload("payload-services", idle=("bluetoothd", "nginx"))
    if c("redneck" in calls, f"the game was not started: {calls}"):
        after = calls[calls.index("redneck"):]
        for s, was in (("bluetoothd", 0), ("nginx", 0), ("php8-fpm", 1), ("pineapd", 1), ("pineapplepager", 1)):
            c((f"{s} start" in after) == bool(was), f"{s} {'ran' if was else 'did not run'} before: {after}")
    return c


@case("payload-light")
def _(lab, golden, notes):
    """The screen is brighter for the game, never darker, and afterwards as it was, also after a crash"""
    c = Check()
    for light, want, game in ((6, 12, "exit 0"), (6, 12, "kill -SEGV $$"), (14, 14, "exit 0")):
        p, calls = payload("payload-light", light=light, game=game)
        c(f"light {want}" in calls, f"set to {light}, in the game it is not {want}: {calls}")
        now = (WORK / "run/payload-light/light").read_text().strip()
        c(now == str(light), f"set to {light}, afterwards it is {now} ({game})")
    return c


@case("payload-leds")
def _(lab, golden, notes):
    """The D-pad's lights are afterwards as they were"""
    c = Check()
    p, calls = payload("payload-leds", game='for f in ../leds/*/brightness; do echo 7 > "$f"; done')
    now = {f.parent.name: f.read_text().strip() for f in (WORK / "run/payload-leds/leds").glob("*/brightness")}
    c(now == {"up-led-blue": "1", "a-led-blue": "0"}, f"afterwards they are {now}")
    return c


@case("payload-killed")
def _(lab, golden, notes):
    """Told to stop in the middle of the game, the payload gives everything back once that has ended"""
    c = Check()
    p, calls = payload("payload-killed", kill=True, game='sleep 1; echo 7 > ../leds/up-led-blue/brightness')
    if c("redneck" in calls, f"the game was not started: {calls}"):
        gave_back(c, calls)
    d = WORK / "run/payload-killed"
    c((d / "light").read_text().strip() == "6", "the screen's light stays up")
    c((d / "leds/up-led-blue/brightness").read_text().strip() == "1", "a D-pad light stays on")
    return c


@case("payload-ui")
def _(lab, golden, notes):
    """TAKEOVER=ui: the Pager lends its screen and gets it back; if it will not, it is stopped after all"""
    c = Check()
    p, calls = payload("payload-ui", takeover="ui")
    if c("redneck" in calls, f"the game was not started: {calls}"):
        a, b = calls[:calls.index("redneck")], calls[calls.index("redneck"):]
        c("UI_TAKEOVER" in a and "UI_RELEASE" in b, f"not lent and given back: {calls}")
        c("pineapplepager stop" not in calls, "the Pager's program was stopped as well")
        c(not any(x.startswith("START_SPINNER") for x in calls), "a spinner that nothing takes away")
        c("PINEAPPLE_PINEAPD_STOP" in a and "PINEAPPLE_PINEAPD_RESPAWN on" in b, f"PineAP: {calls}")
    p, calls = payload("payload-ui", takeover="ui", refuses=True)
    if c("redneck" in calls, f"refused, the game was not started: {calls}"):
        gave_back(c, calls)
        c("UI_RELEASE" not in calls, "it gave back what it did not get")
    return c


@case("payload-fpslog")
def _(lab, golden, notes):
    """With a file called fpslog the game is told to log its speed, and the log is kept beside it"""
    c = Check()
    p, calls = payload("payload-fpslog", also=("fpslog",), game='[ "$1" = --fpslog ] && echo fast > "$2"')
    log = WORK / "run/payload-fpslog/home/fps.log"
    c(log.exists() and log.read_text() == "fast\n", f"no log: {calls}")
    c(p.returncode == 0 and not any("red" in x.split() for x in calls), f"exit {p.returncode}: {calls}")
    return c


@case("payload-classic")
def _(lab, golden, notes):
    """With a file called classic the game is told to keep to its 256 colours"""
    c = Check()
    for also, want in ((("classic",), "--draw direct"), ((), "")):
        p, calls = payload("payload-classic", also=also, game='echo "$*" > told')
        told = (WORK / "run/payload-classic/home/told").read_text().strip()
        c(told == want, f"with {also}: told {told!r}")
    return c


@case("payload-crash")
def _(lab, golden, notes):
    """... also when the game crashes, and says how it ended"""
    c = Check()
    p, calls = payload("payload-crash", game="kill -SEGV $$")
    if c("redneck" in calls, f"the game was not started: {calls}"):
        gave_back(c, calls)
    c(any(x.startswith("LOG red Redneck stopped (exit 139): the last line") for x in calls), f"it says nothing: {calls}")
    return c


@case("payload-no-data")
def _(lab, golden, notes):
    """Without REDNECK.GRP: an error that says what to copy where, and nothing is stopped"""
    c = Check()
    p, calls = payload("payload-no-data", grp=None)
    c(p.returncode == 1, f"exit {p.returncode}")
    c(any("copy REDNECK.GRP to" in x for x in calls), f"no error: {calls}")
    c(not any("stop" in x.split() for x in calls), f"it stopped something: {calls}")
    return c


# ---- and all of it under the sanitizers --------------------------------------------------------------

for name, args, cost in PLAYS:
    def asan(lab, golden, notes, name=name, args=args):
        c = Check()
        r = lab.run(name, args, "asan")
        c.ran(r)
        c.extend(clean(r)[:5])
        return c
    asan.__doc__ = f"{name}, watched by the address and undefined behaviour sanitizers"
    case(f"asan-{name}", cost)(asan)
