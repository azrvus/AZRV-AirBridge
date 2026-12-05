"""AirBridge v1 authenticated local PCM wire format (standard library only)."""
from dataclasses import dataclass
import hmac
import struct

MAGIC = b'AZAB'
VERSION = 1
HELLO, CHALLENGE, AUDIO, END, BUSY, ACK = range(1, 7)
HEADER = struct.Struct('!4sBBHQIHH')
TAG_SIZE = 16
FRAMES = 240
RATE = 44100
PCM_BYTES = FRAMES * 4
PORT = 31990
SESSION_LABEL = b'AZRV AirBridge session v1'

@dataclass(frozen=True)
class Packet:
    kind: int
    session: int
    sequence: int
    frames: int
    payload: bytes

def session_key(secret: bytes, client_nonce: bytes, server_nonce: bytes) -> bytes:
    if len(secret) != 32 or len(client_nonce) != 16 or len(server_nonce) != 16:
        raise ValueError('Invalid key or nonce length')
    return hmac.digest(secret, SESSION_LABEL + client_nonce + server_nonce, 'sha256')

def pack(kind: int, key: bytes, *, session=0, sequence=0, frames=0, payload=b'') -> bytes:
    if len(key) != 32:
        raise ValueError('A 32-byte key is required')
    header = HEADER.pack(MAGIC, VERSION, kind, 0, session, sequence, frames, 0)
    body = header + payload
    # Validate shape before producing a signed packet.
    _shape(kind, session, sequence, frames, payload)
    return body + hmac.digest(key, body, 'sha256')[:TAG_SIZE]

def _shape(kind, session, sequence, frames, payload):
    if kind == HELLO:
        valid = session == sequence == frames == 0 and len(payload) == 16
    elif kind == CHALLENGE:
        valid = session != 0 and sequence == frames == 0 and len(payload) == 32
    elif kind == AUDIO:
        valid = session != 0 and frames == FRAMES and len(payload) == PCM_BYTES
    elif kind == END:
        valid = session != 0 and frames == 0 and not payload
    elif kind == BUSY:
        valid = session == sequence == frames == 0 and len(payload) == 16
    elif kind == ACK:
        valid = session != 0 and frames == 0 and len(payload) == 16
    else:
        valid = False
    if not valid:
        raise ValueError('Invalid packet shape')

def unpack(data: bytes, key: bytes) -> Packet:
    if len(key) != 32 or not HEADER.size + TAG_SIZE <= len(data) <= HEADER.size + PCM_BYTES + TAG_SIZE:
        raise ValueError('Invalid packet length')
    magic, version, kind, flags, session, sequence, frames, reserved = HEADER.unpack_from(data)
    if magic != MAGIC or version != VERSION or flags or reserved:
        raise ValueError('Invalid packet header')
    payload = data[HEADER.size:-TAG_SIZE]
    _shape(kind, session, sequence, frames, payload)
    expected = hmac.digest(key, data[:-TAG_SIZE], 'sha256')[:TAG_SIZE]
    if not hmac.compare_digest(data[-TAG_SIZE:], expected):
        raise ValueError('Authentication failed')
    return Packet(kind, session, sequence, frames, payload)
