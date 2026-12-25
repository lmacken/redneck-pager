# The tests

`tests/run` answers one question without a Pager: does Redneck Rampage still work? It
builds the game four ways, runs it in an emulator of the Pager's processor and
compares what comes out with what came out before. It takes a minute or two,
most of it for building.

    tools/get-demo          # once: the free demo, into data/
    tests/setup             # once: the compiler and a container (podman or docker)
    tests/run               # everything
    tests/run -k perf       # some of it; -l lists the cases
    tests/run --bless       # what comes out now is right from now on

It ends with status 0 when every case passed, 1 when some did not, and 2 when
the tests could not run at all, for want of the game's data, the compiler or the
container. That is not a pass.

`tests/run` goes into the container by itself. With `--here` it uses this
machine's own `gcc`, `make`, `shellcheck` and `qemu-mipsel` with plugins, and
the SDK in `PAGER_SDK` or `build/openwrt-sdk`.

## On GitHub

`.github/workflows/tests.yml` runs all of it for pushes to `main` and for pull
requests. The game's data, the builds and the pictures never leave the runner; of
a failed run it keeps what the game printed.

## How a run works

The game is built with a second backend, `engine/pager/pager_headless.c`, in
place of the Pager's hardware. It has no panel, buttons or buzzer, and a clock
of its own on which every frame takes 40 ms. So a run is the same run every
time and everywhere, however slow the emulator is. Buttons are pressed by frame
number, and go through the same code as the Pager's do. What the panel would
have been sent can be written out as a picture; what the buzzer would have been
sent, as a WAV.

The pictures and sounds of the last run are in `build/tests/run/CASE/`. The
golden files hold hashes only: of the state of the game (every sprite, sector,
wall and the player) and of the panel's image. There is a line for some of the
frames, to see where a change begins, and one, `all`, for every frame together.
No artwork of the game is in this repository.

## What is tested

| Cases | |
|---|---|
| `boot-*` | it starts, shows the title, the menu and E1L1; two runs are the same; the Pager's processor draws and plays exactly what a PC does |
| `menu-*` | new game, back out, quit, also out of a demo, with the Pager's buttons; there is a way out of the help and the credits; what would make the buttons useless is closed |
| `play-*` | walking, sidestepping, jumping, crouching, firing, changing weapons, all of that at once, items and the map, a door, the silo, saving and loading, getting killed, a USB keyboard, the king |
| `hurt-*` | Billy Ray, the old man and the mosquitos get at Leonard, and the motor runs |
| `shoot-*` | the crowbar, the pistol and the shotgun get somebody down |
| `level` | the demo's level on the hardest skill: a look into every sector, four ways |
| `draw-*` | a level is drawn straight into the panel's image: the same pictures as through the game's own screen, but for what is see-through, menus and fades; light in the panel's colours is as bright as in the game's, and near them |
| `aim` | looking up, a shot goes where the crosshair is |
| `slope-maths` | sloped floors are drawn without floating point: 200 million numbers come out the same |
| `monkey-*` | two minutes of random buttons, in six places |
| `sound-shots` | shots are heard, in the band the buzzer can play, and do not clip |
| `perf-*` | what a frame costs over all sectors, and the frame rate that makes |
| `device*` | the program that goes on the Pager, in real time, with files for its panel and motor and a pipe for its buttons: it draws, turns, plays 30 tics a second, starts a new game without sound, is quit with the buttons, and cleans up when it is killed |
| `get-demo` | it leaves another `REDNECK.GRP` alone |
| `package` | `tools/package`: the program and every licence are in it, the game's data is not |
| `scripts`, `docs` | shellcheck on the shell scripts; what the two READMEs link to is there |
| `payload*` | the payload script, against stand-ins for the Pager's commands: what it stops it starts again, and nothing else; the screen is brighter for the game only |
| `asan-*` | nearly every run of the cases above, once more on this machine under the address and undefined behaviour sanitizers |

## The frame rate is an estimate

`perf` counts the instructions of every frame and models the processor's
caches (`emu/insncount.c`). Those counts are exact and repeat to the last digit,
and a change of 1% in them fails the case. The time made from them is not: it is
that model's, times 1.73, which is how much longer a frame of the Doom port took
on a real Pager than the same model said. It is about right here: on a Pager
E1L1 took 7 to 27 ms a frame, and the model says 16 over all of its sectors.
What the panel can take was measured there too: 25.4 pictures a second.

## What it does not test

The panel, the buttons, the buzzer and the motor themselves: `pager_device.c`
runs here, but against files. How it sounds. How long loading from the Pager's
flash takes. The full game, which has more levels, weapons and people: the tests
only know the demo. Playing back a recorded demo: recording one works, but what is
shown afterwards has not been compared with what was played. Multiplayer, which
the build leaves out, and music, which the port does not have.

## When the state changes and only a picture should have

The engine reads the clock and the buttons while it draws and while it loads
pictures (`faketimerhandler()` in `engine.c`). Drawing something else can so
move one reading by a part of a tic, and with random buttons that is another
game from there on. Before blessing such a change, take those calls out of
`engine.c` in both versions: they should then play the same game.
