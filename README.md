# radio settings

An open-field pack for the OP-1 Field that adds a `RADIO SETTINGS` submenu under `Shift+COM → T1 → PACKS` with two options you can change on the device.

A single hook on the Silabs FM init replays the stock `FM_AGC_OVERRIDE` write, reads the two options, then writes further Silabs properties depending on your choice. Changes take effect at the next FM power-up (re-enter `Input → Radio`).

## Options

### `AUTO-SEEK`

| Choice | What it does |
|---|---|
| `TE` *(default)* | Stock seek, RSSI threshold 18 dBuV |
| `MORE` | RSSI threshold forced to 8 — seek catches weak stations the stock passes over |

### `FORCE SIGNAL`

| Choice | What it does |
|---|---|
| `OFF` *(default)* | Pack writes nothing audible; stock behaviour preserved |
| `AUTO` | Blend thresholds tuned so the radio blends to stereo on a weaker signal |
| `STEREO` | Every blend threshold pushed so the chip tries to stay stereo |
| `MONO` | Every blend threshold pushed the other way: the chip stays mono |

**Note on `FORCE SIGNAL`:** on the units tested, the FM output stays mono regardless of the choice. The hook does run (a log line `radio-settings init hook: seek=X sig=Y` is written at every FM power-up) and all the Silabs blend properties `0x1700..0x1707` + `0x1800/01/04/05` are written as advertised, but something further down the audio path keeps the output mono. `AUTO-SEEK` works reliably; `FORCE SIGNAL` is left in place for anyone who wants to continue the reverse.

Pack installed and untouched = Field stock.

## Install

Drop `out/radio settings.pack` into `user/pk/` on your Field (via MTP: `Shift+COM → T4`), reboot. Remove the file and reboot to go back to stock.

## Build

Requires an [open-field](https://github.com/LaP0573/open-field) checkout alongside this repo, and the `open-xy` toolchain. From inside your open-field clone:

```sh
python -I tools/table_build.py --profile --all
python -I tools/pack_build.py card \
    --recipe <path-to-this-repo>/examples/radio-settings/recipe.json \
    --out <path-to-this-repo>/examples/radio-settings/radio-settings_card.s
python -I tools/pack_build.py build3 \
    --recipe <path-to-this-repo>/examples/radio-settings/recipe.json \
    --profile <path-to-this-repo>/examples/radio-settings/profile.json \
    --out "out/radio settings.pack"
python -I tools/pack_build.py check --pack "out/radio settings.pack"
```

`radio-settings_card.s` is regenerated from the recipe at each build; it is not kept in the repo.

## Firmware

OS 1.7.3+0 only (SHA-256 `d134eb1a…`). The CRC-32 in `profile.json` is validated at boot — the pack is silently left out on any other firmware.

## License

MIT — see [LICENSE](LICENSE).
