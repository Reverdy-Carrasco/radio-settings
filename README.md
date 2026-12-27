# radio settings

**Stereo FM radio for the OP-1 Field.** Without this pack, the Field always receives the radio **in mono**, even when the station broadcasts in stereo: OS 1.7.3 tells the radio chip to stay in mono every time the radio starts. This [open-field](https://github.com/LaP0573/open-field) pack lets you choose.

> After installing, set **FM MODE** to `STEREO` or `AUTO`. Until you change a setting, everything stays as stock, so in mono.

It also finds weaker stations, shows the station's name, and can send your tape's name when the Field transmits on FM.

| Without | With `radio settings` |
|---|---|
| ![Stock input screen, with the radio picked](docs/images/input-stock.png) | ![Input screen with the pack: the station's name in a speech bubble over the radio](docs/images/input-pack.png) |
| Mono, and no station name | Stereo, and the station's name |

## Settings

`Shift` + `COM`, `T1`, **PACKS**, **radio settings**

![The pack's four settings](docs/images/menu.png)

| Setting | Choices (the first one is stock) | |
|---|---|---|
| **AUTO-SEEK** | `STOCK` / `MORE` | `MORE` also stops on weaker stations |
| **FM MODE** | `MONO` / `STEREO` / `AUTO` | see below |
| **SHOW RDS** | `OFF` / `ON` | The station's name in a bubble over the radio |
| **RDS OUTPUT** | `OP-1` / `TAPE` | The name the Field sends when it transmits on FM |

### FM MODE

- `MONO`: stock.
- `STEREO`: always stereo. A weak station has more hiss.
- `AUTO`: full stereo from 49 dBµV, full mono below 30 dBµV, and a gradual blend between the two. These are the radio chip's own factory values.

`FM MODE` and `AUTO-SEEK` apply when the radio starts again: leave the input screen, then come back to the radio.

### SHOW RDS

The name takes a few seconds to come, and needs good reception. Some stations send none, and a weak signal can give wrong letters. In a sampler, the bubble stays away while the unit shows its own box there.

### RDS OUTPUT

![The output screen, transmitting](docs/images/output.png)

Press `COM`, pick the antenna with the blue encoder and start with `T1`. With `TAPE`, a radio that shows RDS reads the name of the loaded tape instead of "OP-1". RDS shows 8 characters at a time, so a longer name is sent in parts. The name follows when you load or rename a tape while transmitting.

*Version 16, captured in the op1emu emulator. The station name is made up.*

## Install

From the [open-field install page](https://lap0573.github.io/open-field), or by hand: copy [`out/radio settings.pack`](out/radio%20settings.pack) into `user/pk/` and restart.

To remove it, delete the file and restart. If the unit does not start, hold **Help** at start-up: it starts without any pack.

## Requirements

- OP-1 Field with OS 1.7.3.
- open-field base 32 or later. `SHOW RDS` needs base 73, and `RDS OUTPUT` on `TAPE` needs base 79: on an older base, they do nothing.

Tried in the emulator together with **loopback**, **master mod** and **tape operations**.

## How it works

At each start of the FM receiver, the OS sets the chip's `FM_BLEND_MONO_THRESHOLD` (`0x1106`) to 127, the value that forces mono. The pack writes that threshold and `FM_BLEND_STEREO_THRESHOLD` (`0x1105`) again, right behind the OS.

| Place in OS 1.7.3 | What the pack does there |
|---|---|
| `0x8c0e2a40` | End of the receiver's start: seek and stereo thresholds |
| `0x8c0e275a`, `0x8c0e2762` | Address of the name the transmitter sends |
| `0x8c0e2048` | The radio's service: sends the name again when it changes |

The bubble is put together on the unit from its own artwork: the pack holds none of it.

## Build

In a clone of open-field with its [toolchain](https://github.com/LaP0573/open-field/blob/main/docs/build.md), copy `examples/radio-settings` into `examples/`, then:

```
python3 -I tools/pack_build.py build3 --recipe examples/radio-settings/recipe.json --profile examples/radio-settings/profile.json --out "out/radio settings.pack"
```

Keep `radio-rds.svg.make` with LF line endings.

## Versions

- **16**: `FM MODE` with a real `AUTO`, `SHOW RDS`, `RDS OUTPUT`.
- **12**: first listed version, with stereo reception and `AUTO-SEEK`.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field) by LaP0573.
