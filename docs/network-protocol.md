# Local PCM protocol v1 — Phase 3 development

Host wire-format/authentication tests pass. Firmware transport and radio coexistence
are not verified yet. This protocol authenticates audio; it does not encrypt PCM.
All traffic is intended for the existing private LAN, with no router forwarding.

## Datagram format

Network-order header (24 bytes), payload, then first16 bytes of HMAC-SHA256 over
header+payload. No implicit C struct layout is used. Payload PCM is signed 16-bit
little-endian, interleaved left/right, 44,100 frames/s. Audio has exactly240 frames
(960 bytes) per packet. Total audio packet length1000 bytes avoids normal IPv4 MTU
fragmentation. Unused flags/reserved fields must be zero.

| Offset | Bytes | Field |
| --- | --- | --- |
| 0 | 4 | ASCII AZAB |
| 4 | 1 | Version1 |
| 5 | 1 | Type: HELLO1, CHALLENGE2, AUDIO3, END4, BUSY5, ACK6 |
| 6 | 2 | Flags0 |
| 8 | 8 | Random session identifier |
| 16 | 4 | Monotonic packet sequence |
| 20 | 2 | PCM frames:240 for AUDIO, otherwise0 |
| 22 | 2 | Reserved0 |

HELLO: session/sequence0, payload16-byte random client nonce, root-key HMAC.
CHALLENGE: nonzero session, payload client nonce+random16-byte server nonce,
root-key HMAC. Derive session key with HMAC-SHA256(root key,
`AZRV AirBridge session v1` + client nonce + server nonce).
AUDIO/END/ACK use the derived key and session identifier. The root key is32 random
bytes generated locally and never committed. Fresh server nonce/session on a
handshake prevents replay of prior-session audio, including across device reboot.

Only a successfully authenticated first audio packet claims the active stream.
A challenge alone does not reserve playback. One active client endpoint/session
holds a bounded lease; another authenticated sender receives BUSY (payload echoes
its client nonce, authenticated with root key). END releases after buffered audio
drains. Loss/disconnection expires the lease and flushes audio. ACK payload is four
network-order uint32 values: packet gaps, underrun frames, buffered frames and free
heap. ACK sequence identifies the latest accepted packet.

Within a session, duplicate or older sequence numbers are rejected. The initial
implementation discards reordered packets, fills bounded short gaps with silence,
and uses a bounded PCM jitter buffer. It does not implement a reorder window or
retransmission. Sequence exhaustion requires a new session. Authentication must
succeed before sequence, ownership, buffer or lease state is changed.

## Validation boundaries

Python tests check all packet shapes, header/payload/tag tampering, key/session
separation, malformed sizes and a fixed wire-format vector. C++ uses the same vector,
checks sequence replay/exhaustion and fuzzes length/header parsing under ASan/UBSan.
C++ shape decoding alone is not authentication; firmware must verify HMAC before
acting on a decoded packet. Physical interoperability/replay/loss tests follow
once Station Mode is provisioned. Proposed UDP port31990 and hostname
`azrv-airbridge.local` provide manual-IP fallback without cloud discovery.
