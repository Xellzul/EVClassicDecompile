# Building Escape Velocity

Files needed to build this game. Check a copy with sha256sum -c --ignore-missing SHA256SUMS.

## Files or the whole CD

Four of the files below come from two cover discs. Put here either the files or the disc's image: the image build takes the files
out of it and checks them against `SHA256SUMS`. `md5sum *.iso` shows whether you have the right disc:

| you need | or in its place | bytes | MD5 (as archive.org lists it) | source |
|---|---|---:|---|---|
| the three files of `SAT 2.3b4/` | `macformat-027.iso` | 669536256 | `363e3194adfb40232d2176364e80666d` | https://archive.org/details/macformat-027 |
| `Escape Velocity Installer 1.0.0` | `macformat-039.iso` | 656001024 | `d382d742b6f7f4332b199f08cbe318ed` | https://archive.org/details/macformat-039 |

Docker copies the images too, so delete them once your image is made.

## Compilers and libraries

| file | versions | source | bytes | what the build takes from it |
|---|---|---|---:|---|
| `CW7_Gold_Tools.iso_.zip` | all | https://macintoshgarden.org/apps/codewarrior-7-gold-academic ("CW7 Tools, Retail edition") | 295269502 | CodeWarrior 7: the compilers, linkers, headers and libraries of 1.0.0 to 1.0.4; in 1.0.5 those of MonitorTool |
| `CW11_Gold_Tools.iso_.zip` | all | https://macintoshgarden.org/apps/codewarrior-11-academic-gold | 313188522 | CodeWarrior 11: those of 1.0.5; library parts of the older versions |
| `sprite-anim-toolkit-238.hqx` | 1.0.3 to 1.0.5 | Info-Mac `dev/lib/` (https://sunsite.icm.edu.pl/packages/info-mac/dev/lib/); https://www.applefritter.com/node/12897 | 974079 | Sprite Animation Toolkit (SAT) 2.3.8 and its blitters |
| `SAT 2.3b4/SAT(PPC).lib` or `macformat-027.iso` | 1.0.0 to 1.0.2 | SAT 2.3b4, folder `Shareware City:Developers:SAT` on the cover disc https://archive.org/details/macformat-027: the data fork of `SAT(PPC).lib` in `SAT CW Lib ƒ` | 191896 | the PowerPC library |
| `SAT 2.3b4/SAT.lib.rsrc` or `macformat-027.iso` | 1.0.0 to 1.0.2 | there, the resource fork of `SAT.lib` | 77869 | the 68k library |
| `SAT 2.3b4/SAT blitters.rsrc` or `macformat-027.iso` | 1.0.0 to 1.0.2 | there, the resource fork of `SAT blitters.rsrc` | 16074 | the blitters |
| `Development.img_.zip` | all | https://archive.org/details/compiler-think-c-6.0.1-mac-68k | 2696907 | THINK C 6.0.1: the compiler of the list definition (`LDEF`) |
| `infinity-windoid-wdef-30-c.hqx` | 1.0.5 | https://sunsite.icm.edu.pl/packages/info-mac/dev/src/infinity-windoid-wdef-30-c.hqx | 158584 | Infinity Windoid 3.0, Troy Gaul's window definition, free to use in any program |

## Copies of the game

| file | version | source | bytes |
|---|---|---|---:|
| `EV_Installer_1.0.5.bin` | 1.0.5 | https://macintoshgarden.org/games/escape-velocity; https://www.macintoshrepository.org/6700-escape-velocity | 5401984 |
| `Escape_Velocity_1.0.4.sit` | 1.0.4 | https://macintoshgarden.org/games/escape-velocity | 4744594 |
| `Escape_Velocity_1.0.3_Ins.sit` | 1.0.3 | https://macintoshgarden.org/games/escape-velocity | 5529516 |
| `Escape_Velocity_1.0.2_Ins.sit` | 1.0.2 | https://macintoshgarden.org/games/escape-velocity | 5422576 |
| `EscapeVelocity1.0.1_Install.sit` | 1.0.1 | https://macintoshgarden.org/games/escape-velocity | 5459868 |
| `Escape Velocity Installer 1.0.0` or `macformat-039.iso` | 1.0.0 | the data fork of `Escape Velocity Installer` in `Shareware  City:Games:Escape Velocity` on the cover disc, https://archive.org/details/macformat-039 | 5237922 |
