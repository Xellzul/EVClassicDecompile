# Build kit: input files

Files needed to build this game.
Check a copy with `sha256sum -c --ignore-missing SHA256SUMS`, or `7z h FILE` for the CRC32.

## Escape Velocity 1.0.5 (both forks)

| file | source | bytes | CRC32 | what the build takes from it |
|---|---|---|---|---|
| `CW7_Gold_Tools.iso_.zip` | https://macintoshgarden.org/apps/codewarrior-7-gold-academic ("CW7 Tools, Retail edition") | 295269502 | 3C7C35F6 | MPW MWC68K 1.3 and MWCPPC 1.3 and their CIncludes (MonitorTool, QCAPI), and its OSUtils.h for the other library parts |
| `CW11_Gold_Tools.iso_.zip` | https://macintoshgarden.org/apps/codewarrior-11-academic-gold | 313188522 | 5273D9F5 | MPW MWCPPC 1.7 and MWC68K 1.7 (the game code and the library parts but MonitorTool), MWLinkPPC 1.7 and the IDE's MacOS 68K Linker (the period linkers), the MW ANSI and Universal Headers, the runtime, ANSI and stub libraries |
| `sprite-anim-toolkit-238.hqx` | Info-Mac `dev/lib/` (https://sunsite.icm.edu.pl/packages/info-mac/dev/lib/ lists it, 1996-07-20; also https://www.applefritter.com/node/12897, "951.25 KB") | 974079 | C7EB0C9E | Sprite Animation Toolkit 2.3.8, `SAT(PPC).lib` and `SAT(68k).lib` |
| `EV_Installer_1.0.5.bin` | https://macintoshgarden.org/games/escape-velocity ("1st download: Latest (version 1.0.5) installer", MD5 2a357d43a41f4cfc2a0d6288110d73e9 as the page lists it; mirrors https://old.mac.gdn/games/EV_Installer_1.0.5.bin and https://gardenmirror.oldapplestuff.com/games/EV_Installer_1.0.5.bin); also https://www.macintoshrepository.org/6700-escape-velocity | 5401984 | F6232C08 | your copy of the game (the Installer VISE archive's "Escape Velocity": both forks and its Finder info, to compare with; the resource fork the 68k build substitutes CODE and DATA into, and the Finder info, copied) |
