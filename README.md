# radio settings

An open-field pack for the OP-1 Field that makes the FM radio seek on weaker signals and blend into stereo at a much lower signal than the Silabs defaults the stock leaves in place.

A single hook on the Silabs FM init replays the stock `FM_AGC_OVERRIDE` write, then sets seven more properties that the stock never touches:

| Property | Stock | Pack |
|---|---|---|
| `FM_SEEK_TUNE_RSSI_THRESHOLD` (0x1404) | 18 | **8** |
| `FM_BLEND_RSSI_STEREO_THRESHOLD` (0x1700) | 49 (Silabs default) | **16** |
| `FM_BLEND_RSSI_MONO_THRESHOLD` (0x1701) | 30 | **8** |
| `FM_BLEND_SNR_STEREO_THRESHOLD` (0x1800) | 27 | **10** |
| `FM_BLEND_SNR_MONO_THRESHOLD` (0x1801) | 14 | **5** |
| `FM_BLEND_MULTIPATH_STEREO_THR` (0x1804) | 20 | **64** |
| `FM_BLEND_MULTIPATH_MONO_THR` (0x1805) | 60 | **127** |

Needs no other pack and no pack needs it.

## Install

Drop `out/radio settings.pack` into `user/pk/` on your Field (via MTP: Shift+COM → T4), reboot. Remove the file and reboot to go back to stock.

## Build

Requires an [open-field](https://github.com/LaP0573/open-field) checkout alongside this repo, and the `open-xy` toolchain. From inside your open-field clone:

```sh
python -I tools/pack_build.py build3 \
    --recipe <path-to-this-repo>/examples/radio-settings/recipe.json \
    --profile <path-to-this-repo>/examples/radio-settings/profile.json \
    --out "out/radio settings.pack"
python -I tools/pack_build.py check --pack "out/radio settings.pack"
```

## Firmware

OS 1.7.3+0 only (SHA-256 `d134eb1a…`). The CRC-32 in `profile.json` is validated at boot — the pack is silently left out on any other firmware.

## License

MIT — see [LICENSE](LICENSE).
