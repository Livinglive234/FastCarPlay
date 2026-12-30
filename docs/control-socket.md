# Phone management control socket

A local Unix socket that lets another program on the same machine manage phones on the
dongle: list the paired phones, see which are in range, connect a specific phone, forget one,
and start pairing. It's meant for a separate UI (for example a "Phones" page) that keeps its
own autoconnect order and tells FastCarPlay what to do.

Enable it in `settings.txt`:

```
control-socket-path = /run/user/1000/fastcarplay.sock
```

Use a directory only your user can write to: `$XDG_RUNTIME_DIR` (`/run/user/<your uid>`, see
`echo $XDG_RUNTIME_DIR`), or one a systemd service makes with `RuntimeDirectory=`. Write the path
out, since variables aren't expanded here. Avoid `/tmp`: any local user could take the name first.
The socket itself is mode 0660 (your user and group).

For your own autoconnect order, also set `autoconnect = false`, so the dongle doesn't just
take the last phone at start.

## Protocol

One command per line. Commands can be plain text or JSON. Every answer and event is one JSON
object per line. Up to 8 clients can be connected; events go to all of them.

| Command | JSON form | Answer |
|---|---|---|
| `status` | `{"cmd":"status"}` | a `status` event |
| `list` | `{"cmd":"list"}` | a `paired` event (the last list the dongle sent) |
| `inrange` | `{"cmd":"inrange"}` | `ok`, then an `inrange` event from the dongle |
| `connect <address>` | `{"cmd":"connect","address":"AA:BB:CC:DD:EE:FF"}` | `ok`, then `control` events and a `status` event once connected |
| `disconnect` | `{"cmd":"disconnect"}` | `ok` |
| `forget <address>` | `{"cmd":"forget","address":"..."}` | `ok` and a new `paired` event |
| `pair` | `{"cmd":"pair"}` | `ok` |
| `scan` | `{"cmd":"scan"}` | `ok` (start connecting, as `autoconnect = true` does at start) |
| `gain <stream> <value>` | `{"cmd":"gain","stream":"aux","value":0.5}` | `ok`; extra gain 0..1 on the `main` or `aux` (nav prompts) stream, applied before playback |

Answers to commands look like `{"ok":true,"cmd":"connect"}`, or
`{"ok":false,"cmd":"connect","error":"dongle not connected"}`.

When a client connects, it gets a `status` and a `paired` event right away.

### Events

```
{"event":"status","dongle":true,"phone":true,"name":"iPhone","method":"CarPlay","phoneType":3,"wifi":1}
{"event":"paired","phones":[{"address":"AA:BB:CC:DD:EE:FF","name":"iPhone"}]}
{"event":"inrange","addresses":["AA:BB:CC:DD:EE:FF"]}
{"event":"control","code":1004,"name":"device-found"}
{"event":"phone","connected":false}
{"event":"dongle","online":true}
{"event":"boxinfo","json":"{...the dongle's own JSON, as a string...}"}
{"event":"audio","kind":"call","start":true,"code":4}
{"event":"media","json":"{\"MediaSongName\":\"...\",\"MediaArtistName\":\"...\"}"}
```

- `status`: `name` and `method` come from the dongle's info message and may arrive a moment
  after the phone connects (a second `status` event follows). `phoneType` and `wifi` are the
  raw values from the dongle's "plugged" message.
- `control`: connection progress from the dongle (`scanning`, `device-found`,
  `device-not-found`, `connect-failed`, `bt-connected`, `wifi-connected`, and so on), or
  `unknown` with the raw code.
- `audio`: what the phone's audio is for, from the dongle's audio commands: `kind` is `call`,
  `nav`, `siri`, `media` or `alert`, with `start` true or false (`other` with just the raw
  `code` for anything else). Codes 4/5 call, 6/7 nav, 8/9 Siri, 10/11 media, 12/13 alert; still
  to confirm on this dongle.
- `media`: the phone's now-playing info (the dongle's media message, kind 1), passed on as
  text: `MediaSongName`, `MediaArtistName`, `MediaAlbumName`, `MediaSongDuration`,
  `MediaSongPlayTime` (ms), as the phone sends them; fields can come in separate messages.
- `boxinfo`: the dongle's JSON info message, passed on as text. Its `DevList` array also lists
  the paired phones.

### Try it

```
socat - UNIX-CONNECT:$XDG_RUNTIME_DIR/fastcarplay.sock
```

Then type `list`, `inrange`, `connect AA:BB:CC:DD:EE:FF` and so on.

## Dongle messages used

These come from Carlinkit's AutoKit host app. They **still need confirming** on each dongle and
firmware version.

| Command | Message sent |
|---|---|
| `connect` | Type 17, payload the 17-character address as ASCII |
| `forget` | Type 18 (paired list) without that phone: `<address><name>\n` per phone, then one `0x00` byte. The other entries are sent back exactly as the dongle sent them |
| `inrange` | Control (type 8) value 1013; the dongle answers with type 19, comma-separated addresses |
| `disconnect` | Type 15, no payload |
| `pair` | Control value 1011 (Bluetooth pairing) |
| `scan` | Control value 1002 |

Open questions:
- Whether type 17 switches phones directly while another phone is connected, or needs a
  `disconnect` first.
- Whether a phone removed with `forget` stays gone after the dongle is power-cycled.
- Whether `pair` (1011) is enough to make the dongle visible to a new phone.
