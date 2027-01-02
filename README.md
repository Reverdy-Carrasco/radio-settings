# radio settings

**Stereo FM radio for the OP-1 Field.** Without this pack, the Field always receives the radio **in mono**, even when the station broadcasts in stereo: OS 1.7.3 tells the radio chip to stay in mono every time the radio starts. This [open-field](https://github.com/LaP0573/open-field) pack lets you choose.

> After installing, set **FM MODE** to `STEREO` or `AUTO`. Until you change a setting, everything stays as stock, so in mono.

It also finds weaker stations, shows the station's name and the text it sends, and can send your tape's name when the Field transmits on FM.

| Without | With `radio settings` |
|---|---|
| ![Stock input screen, with the radio picked](docs/images/input-stock.png) | ![Input screen with the pack: the station's name over the frequency, and its text in a speech bubble](docs/images/input-pack.png) |
| Mono, and nothing about the station | Stereo, the station's name, and its text |

## Settings

`Shift` + `COM`, `T1`, **PACKS**, **radio settings**

![The pack's four settings](docs/images/menu.png)

| Setting | Choices (the first one is stock) | |
|---|---|---|
| **AUTO-SEEK** | `STOCK` / `MORE` | `MORE` also stops on weaker stations |
| **FM MODE** | `MONO` / `STEREO` / `AUTO` | see below |
| **SHOW RDS** | `OFF` / `ON` | The station's name over the frequency, and its text in a bubble |
| **RDS OUTPUT** | `OP-1` / `TAPE` | The name the Field sends when it transmits on FM |

### FM MODE

- `MONO`: stock.
- `STEREO`: always stereo. A weak station has more hiss.
- `AUTO`: full stereo from 49 dBµV, full mono below 30 dBµV, and a gradual blend between the two. These are the radio chip's own factory values.

`FM MODE` and `AUTO-SEEK` apply when the radio starts again: leave the input screen, then come back to the radio.

### SHOW RDS

- **The station's name** stands in ochre over the frequency.
- **Its text** (often the song or the program) comes in a speech bubble. The letters arrive two by two and push the `...` along. A text longer than the bubble then goes round.

The bubble opens only when a station sends a text: many send just their name, and some send nothing. Both take a few seconds to come and need good reception; a weak signal can give wrong letters. Dots inside the text stand for a piece that has not come yet.

In a sampler, the bubble stays away while the unit shows its own box there.

### RDS OUTPUT

![The output screen, transmitting](docs/images/output.png)

Press `COM`, pick the antenna with the blue encoder and start with `T1`. With `TAPE`, a radio that shows RDS reads the name of the loaded tape instead of "OP-1". RDS shows 8 characters at a time, so a longer name is sent in parts. The name follows when you load or rename a tape while transmitting.

*Captured in the op1emu emulator. The station and its text are made up.*

## Install

From the [open-field install page](https://lap0573.github.io/open-field), or by hand: copy [`out/radio settings.pack`](out/radio%20settings.pack) into `user/pk/` and restart.

To remove it, delete the file and restart. If the unit does not start, hold **Help** at start-up: it starts without any pack.

## Requirements

- OP-1 Field with OS 1.7.3.
- open-field base 32 or later. `SHOW RDS` needs base 73, and `RDS OUTPUT` on `TAPE` needs base 79: on an older base, they do nothing.

Tried in the emulator together with **loopback** and **out-in**.

## How it works

At each start of the FM receiver, the OS sets the chip's `FM_BLEND_MONO_THRESHOLD` (`0x1106`) to 127, the value that forces mono. The pack writes that threshold and `FM_BLEND_STEREO_THRESHOLD` (`0x1105`) again, right behind the OS.

| Place in OS 1.7.3 | What the pack does there |
|---|---|
| `0x8c0e2a40` | End of the receiver's start: seek and stereo thresholds |
| `0x8c0e275a`, `0x8c0e2762` | Address of the name the transmitter sends |
| `0x8c0e2048` | The radio's service: sends the name again when it changes |
| `0x8c0e16ee` | The RDS decoder: each piece of the station's text is handed to the pack too |
| `0x8c0e1016` | The RDS reset, at each change of frequency: the text starts again |

The OS decodes the station's text but shows it nowhere, and empties it at each repeat. The pack keeps its own copy, so a piece missed once is filled in by the next repeat. The bubble is a drawing of the pack's own; the OS's pictures are left as they are.

## Build

In a clone of open-field with its [toolchain](https://github.com/LaP0573/open-field/blob/main/docs/build.md), copy `examples/radio-settings` into `examples/`, then:

```
python3 -I tools/pack_build.py build3 --recipe examples/radio-settings/recipe.json --profile examples/radio-settings/profile.json --out "out/radio settings.pack"
```

Keep `radio-rds.svg.make` with LF line endings.

## Versions

- **17**: `SHOW RDS` shows the station's name over the frequency, and its text in the bubble.
- **16**: `FM MODE` with a real `AUTO`, `SHOW RDS`, `RDS OUTPUT`.
- **12**: first listed version, with stereo reception and `AUTO-SEEK`.

## License

MIT, see [LICENSE](LICENSE). By Reverdy-Carrasco, on top of [open-field](https://github.com/LaP0573/open-field) by LaP0573.
