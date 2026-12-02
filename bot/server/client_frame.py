# v35.12.2.0 客户端 proto 帧：8 字节 msg_id + 4 字节长度 + body
from __future__ import annotations

import struct

MAX_BODY = 1024 * 1024
HEADER = struct.Struct(">QI")


def encode(msg_id: int, body: bytes) -> bytes:
    if not body or len(body) > MAX_BODY:
        raise ValueError("body length out of range")
    return HEADER.pack(int(msg_id), len(body)) + body


def decode_header(raw: bytes):
    if len(raw) != HEADER.size:
        raise ValueError("bad frame header")
    msg_id, length = HEADER.unpack(raw)
    if length <= 0 or length > MAX_BODY:
        raise ValueError("bad frame length")
    return msg_id, length
