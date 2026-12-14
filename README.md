# radio settings

An [open-field](https://github.com/LaP0573/open-field) pack for the OP-1 Field. Adds two settings for the FM radio under `Shift+COM → T1 → PACKS → radio settings`.

Pack installed and untouched = Field stock, bit-identical.

## Options

### `AUTO-SEEK`

| Choice | FM_SEEK_TUNE_RSSI_THRESHOLD |
|---|---|
| `TE` *(default)* | 18 dBµV (stock) |
| `MORE` | 8 dBµV — seek catches weak stations the stock passes over |

### `FORCE SIGNAL`

Overrides the two Silabs blend thresholds. Both are RSSI in dBµV (0..127).

| Choice | FM_BLEND_STEREO_THRESHOLD | FM_BLEND_MONO_THRESHOLD |
|---|---|---|
| `OFF` *(default)* | stock (49) | stock (30) |
| `AUTO` | 20 | 10 |
| `STEREO` | 0 | 0 |
| `MONO` | 127 | 127 |

Changes take effect at the next FM power-up — in practice, Input → another mode → Input → Radio. No reboot needed.

## Install

Copy `out/radio settings.pack` into the Field's `user/pk/` folder via MTP.

## Compatibility

- Firmware: TE 1.7.3 only (one 8-byte hook at VMA `0x8c0e2a40`, sum `0x207a8364`).
- Chip: Silabs Si4720 / Si4721 FM transceiver. Blend property IDs come from the Si4720/21-B20 datasheet (`FM_BLEND_STEREO_THRESHOLD = 0x1105`, `FM_BLEND_MONO_THRESHOLD = 0x1106`).

## License

MIT — see [LICENSE](LICENSE).
