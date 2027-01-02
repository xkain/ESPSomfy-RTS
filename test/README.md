# test/

Unit tests that run on the computer, without a board:

```bash
pio test -e native                        # everything
pio test -e native -f test_radio_codec    # one suite
```

They need a C++ compiler (`g++` or `clang++`). CI runs them before it builds any firmware.

| Folder | Checks |
|---|---|
| `test_suncalc` | sunrise and sunset against US Naval Observatory times, polar days, epoch conversion |
| `test_radio_codec` | RTS frames: exact bytes, encode/decode round trips, repeats, refused frames |
| `native_stubs` | not a suite: minimal stand-ins for Arduino, `ConfigSettings.h` and the CC1101 driver |

The 56-bit reference frames were computed apart from the firmware, from the public description of
the protocol. The 80-bit ones pin what the firmware sends today. None is a capture of a real remote,
and radio timing is not tested: a change to the frames still has to be tried on a motor.

To add a suite, create `test_<name>/` and add the source files it needs to `build_src_filter` of
`[env:native]` in `platformio.ini`.
