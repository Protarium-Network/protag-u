# ProTag U

Wii U plugin for [Protag](https://tag.protarium.online): it adds the games you start on your console to your tag.

It needs a Wii U with [Aroma](https://aroma.foryour.cafe/).

## Install

1. Put `ProTagU.wps` in `wiiu/environments/aroma/plugins/` on your SD card.
2. Sign in on [Protag](https://tag.protarium.online) and copy your key from the [account page](https://tag.protarium.online/account).
3. Paste the key into a text file named `protag.txt` in the `wiiu` folder of the SD card.
4. Restart the console and play. Your tag changes when you close the game.

Keep your key to yourself: anyone who has it can add games to your tag.

Wii and GameCube games on the Wii U Menu are counted too, also injects made with UWUVCI or TeconMoon's injector. For a disc or USB loader in Wii mode, use the Wii files from your account page.

System apps and demos are not counted. A few games have no cover in GameTDB, so they do not show on the tag.

## Build

```
docker build . -t protag-u
docker run --rm -v ${PWD}:/project protag-u make
```

`make DEBUG=1` turns on logs, `make DEBUG=VERBOSE` turns on more of them.

To use another server, change `SERVER` in `src/main.cpp`. The plugin talks to it over plain HTTP.

## Credits

ProTag U is a modified version of [UTag by t0g3pii](https://github.com/t0g3pii/UTag), itself based on the original UTag made for RiiTag by RiiConnect24, WiiLink and WiiDatabase.de. Protarium changed the name, the server, the key file and the build.

GPL-3.0, see `LICENSE`.
