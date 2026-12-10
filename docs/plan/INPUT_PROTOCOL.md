# Input protocol: input_server to app_server

Status: agreed by lane SRV, 2026-12-06. app_server (lane APPSRV / G9) implements
the receiving side. input_server implements the sending side. This file is the
contract. The packed layout is also in
`src/kanso/libs/include/kanso/input/InputProtocol.h` (`static_assert`s on the
offsets). x86-64 only. Little-endian. Do not infer padding: every struct is
packed.

This replaces Kanso's path. Kanso cloned a shared-memory cursor area, posted
mouse coordinates through a semaphore, and wrote one flattened `BMessage` per
event to a port (`InputServer::_DispatchEvent`, `InputServerStream`). Kanso
does not do that. There is no cursor area and no input event port.

## Socket

`SOCK_SEQPACKET` Unix socket in the abstract namespace:

```
\0kanso/<uid>/service/app_server_input
```

`<uid>` is `getuid()` in decimal, no leading zeros. The same shape as
`IPC_TRANSPORT.md` section 4, with the service name `app_server_input`.

It is **not** `\0kanso/<uid>/service/app_server`. That name is ServerLink
(client windows, bitmaps, memfds). Input batches are a different protocol, so
they have their own service name. app_server binds and listens. input_server
connects. One connection. If it drops, input_server connects again and sends
the next batch on the new connection. A failed send is an error: the batch is
not treated as delivered.

`kanso_input_socket_address()` in the header fills the `sockaddr_un`.

## Packets

One `SOCK_SEQPACKET` datagram is one packet. The first four bytes are ASCII,
in this order, so a reader can tell the two packet kinds apart:

| magic bytes | uint32 (little-endian) | direction | meaning |
|---|---|---|---|
| `rkib` | `0x62696b72` | input_server → app_server | event batch |
| `rkis` | `0x73696b72` | app_server → input_server | screen bounds |

Version is `1`. A packet with any other version is ignored.

### Event batch (`rkib`)

```
kanso_input_batch_header  (12 bytes)
kanso_input_event         count times (88 bytes each)
```

`count` is 1..32 (`KANSO_INPUT_MAX_BATCH`). `reserved` is 0. A larger queue is
sent as several packets, in order. Events inside one packet are in order.

`kanso_input_event` (offsets in the header):

| offset | field | Kanso `BMessage` field the receiver builds |
|---|---|---|
| 0 | `what` | `BMessage::what` (the `AppDefs.h` values) |
| 4 | `when_us` | `"when"` int64, microseconds, same clock as `system_time` |
| 12 | `modifiers` | `"modifiers"` int32, Kanso modifier mask |
| 16 | `old_modifiers` | `"be:old_modifiers"` int32, only for `B_MODIFIERS_CHANGED` |
| 20 | `key` | `"key"` int32, Kanso raw key code. Key events only |
| 24 | `raw_char` | `"raw_char"` int32. **-1 means the field is absent** |
| 28 | `key_repeat` | `"be:key_repeat"` int32. **0 means the field is absent**. A repeat is >= 2, matching Kanso (the first repeat is 2) |
| 32 | `buttons` | `"buttons"` int32. Mouse events |
| 36 | `clicks` | `"clicks"` int32. Mouse-down. 0 if absent |
| 40 | `delta_x` | `"be:delta_x"` int32 |
| 44 | `delta_y` | `"be:delta_y"` int32 |
| 48 | `where_x` | `"where"` BPoint x, screen pixels |
| 52 | `where_y` | `"where"` BPoint y, screen pixels |
| 56 | `wheel_x` | `"be:wheel_delta_x"` float |
| 60 | `wheel_y` | `"be:wheel_delta_y"` float |
| 64 | `bytes_len` | number of UTF-8 bytes in `bytes` (0..6) |
| 65 | `bytes[6]` | `"bytes"` as a `B_STRING_TYPE` of `bytes_len+1` with a trailing NUL, and one `"byte"` int8 per byte |
| 71 | `states[16]` | `"states"` `B_UINT8_TYPE`, 16 bytes. Bit `keyCode` is set while that key is down |
| 87 | `pad[1]` | 0 |

`what` values the sender produces:

- `B_KEY_DOWN`, `B_KEY_UP` when the keymap produced at least one byte
- `B_UNMAPPED_KEY_DOWN`, `B_UNMAPPED_KEY_UP` when it did not
- `B_MODIFIERS_CHANGED` when the modifier mask changes (sent before the key event in the same batch)
- `B_MOUSE_MOVED`, `B_MOUSE_DOWN`, `B_MOUSE_UP`, `B_MOUSE_WHEEL_CHANGED`

Key codes and modifier masks are Kanso's. `kanso_hw`'s `KeyMap` already maps
evdev `KEY_*` to those codes. Characters (`bytes`, `raw_char`) come from
libshared `BKeymap` (the US-International map shipped with input_server), not
from a second translation table.

### Coordinates

`where_*` is the cursor in screen pixels, origin top-left, **Y grows downward**.
`delta_y` is positive when the pointer moves down. That is the Linux evdev
sign. Kanso's old device add-on reported a delta that input_server then
subtracted from Y. Kanso does **not** do that subtraction. app_server must
place the cursor at `where` and must not flip Y again.

Button bits match `B_MOUSE_BUTTON`: bit 0 left (`B_PRIMARY_MOUSE_BUTTON`),
bit 1 right, bit 2 middle.

`wheel_y` is one Kanso notch, not the raw evdev count. Linux `REL_WHEEL` is
positive for a turn away from the user; Kanso's mouse driver negates that
(`wheel_ydelta = -wheel`) and widgets add `be:wheel_delta_y` to the scroll
value, so wheel-up is negative and wheel-down is positive. `wheel_x` is
`REL_HWHEEL` with the Linux sign kept: positive is right. Kernels 5.0+ also
send `REL_WHEEL_HI_RES` / `REL_HWHEEL_HI_RES` at 120 units per notch, often in
the same report as the low-resolution event and often alone for a step
smaller than a notch. A frame that has the high-resolution axis uses that
value divided by 120 and ignores the low-resolution value in that frame, so
the two are not added. A device that only sends `REL_WHEEL` still yields a
whole notch. The fields are floats so a step of 60/120 stays 0.5.

### Screen bounds (`rkis`)

app_server may send this at any time on the same connection, including before
the first batch and again when the mode changes. input_server reads it
without blocking and clamps the cursor to it.

```
kanso_input_screen (16 bytes)
  magic, version, type = 1 (KANSO_INPUT_SCREEN_BOUNDS), width, height
```

`width` and `height` are the screen size in pixels. Until the first packet,
input_server assumes 800×600 only for clamping; absolute positions still come
from `kanso_hw`.

## What app_server does with a batch

For each event, build one `BMessage(what)` and add the fields in the table
(skip the ones marked absent). Hand the message to the same place
`EventStream::GetNextEvent` already delivers. Mouse-moved events carry the
cursor position; there is no separate cursor thread and no cursor semaphore.

## What input_server sends

Device add-on (`EvdevInputDevice` on `kanso::InputManager`) turns one
`kanso::InputEvent` into one or two `kanso_input_event`s, enqueues them as
`BMessage`s so Kanso's filter/method path still runs, then
`InputServer::_DispatchEvents` writes one batch per pass through that path.
