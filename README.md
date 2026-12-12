# radio settings

An open-field pack for the OP-1 Field that lets you pick, from a small page under PACKS, how the FM radio behaves on a weak signal.

Two user-editable options under **Shift + COM → T1 → PACKS → `radio settings`**:

- **AUTO-SEEK**: `TE` (stock seek, RSSI threshold 18 dBuV) / `MORE` (threshold lowered to 8, so the seek finds weaker stations).
- **FORCE SIGNAL**: `OFF` (the Silabs defaults, nothing changed) / `AUTO` (six FM blend thresholds tuned so the radio blends stereo on a much weaker signal) / `STEREO` (every blend threshold pushed so the chip always blends stereo) / `MONO` (every blend threshold pushed the other way: the chip always stays mono).

Both default to the first choice (`TE` / `OFF`): the pack installed and un-touched keeps the Field 100 % stock.

A change takes effect at the next FM power-up, i.e. the next time you enter **Input → Radio**. Just cycle out of Input and back in to apply, no reboot needed.

## Install

Drop `out/radio settings.pack` into `user/pk/` on your Field (via MTP: Shift+COM → T4). Remove the file and reboot to go back to stock.

## How

One firmware place (`0x8c0e2a40`, 8 bytes, form `call`). The loader rewrites the last two instructions of the stock FM init (a load of `FM_AGC_OVERRIDE = 0x1502` into `R0` and a call to `set_property` that writes it) into a long call to our hook. Our hook replays the stock write, then reads the two options and writes whatever further Silabs properties they imply, at the same spot in the init so they take effect at every chip power-up. The firmware's next instruction (a 2-byte 0x6008 at 0x8c0e2a48) is not touched; the init runs on normally from there when we return.

The seven Silabs properties the pack can write (depending on the options):

| Property | Pack value |
|---|---|
| `FM_SEEK_TUNE_RSSI_THRESHOLD` (0x1404) | `MORE`: 8 (stock 18) |
| `FM_BLEND_RSSI_STEREO_THRESHOLD` (0x1700) | `AUTO`: 16 / `STEREO`: 0 / `MONO`: 127 |
| `FM_BLEND_RSSI_MONO_THRESHOLD` (0x1701) | `AUTO`: 8 / `STEREO`: 0 / `MONO`: 127 |
| `FM_BLEND_SNR_STEREO_THRESHOLD` (0x1800) | `AUTO`: 10 / `STEREO`: 0 / `MONO`: 127 |
| `FM_BLEND_SNR_MONO_THRESHOLD` (0x1801) | `AUTO`: 5 / `STEREO`: 0 / `MONO`: 127 |
| `FM_BLEND_MULTIPATH_STEREO_THR` (0x1804) | `AUTO`: 64 / `STEREO`: 127 / `MONO`: 0 |
| `FM_BLEND_MULTIPATH_MONO_THR` (0x1805) | `AUTO`: 127 / `STEREO`: 127 / `MONO`: 0 |

## Build

Requires an [open-field](https://github.com/LaP0573/open-field) checkout and the `open-xy` toolchain alongside it. From inside your open-field clone:

```sh
python -I tools/pack_build.py card \
    --recipe <path-to-this-repo>/examples/radio-settings/recipe.json \
    --out <path-to-this-repo>/examples/radio-settings/radio-settings_card.s
python -I tools/pack_build.py build3 \
    --recipe <path-to-this-repo>/examples/radio-settings/recipe.json \
    --profile <path-to-this-repo>/examples/radio-settings/profile.json \
    --out "out/radio settings.pack"
python -I tools/pack_build.py check --pack "out/radio settings.pack"
```

## Firmware

OS 1.7.3+0 only (SHA-256 `d134eb1a…`). The CRC-32 in `profile.json` is validated at boot — the pack is silently left out on any other firmware. Needs open-field base 32+ for the options ask (the pack also declares `op1f_level_6` and `op1f_option` as needed names).

## License

MIT — see [LICENSE](LICENSE).
