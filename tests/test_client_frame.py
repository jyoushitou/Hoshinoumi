from bot.server.client_frame import HEADER, decode_header, encode
import struct


def test_roundtrip():
    raw = encode(1000, b"hello")
    assert len(raw) == HEADER.size + 5
    assert decode_header(raw[:HEADER.size]) == (1000, 5)
    assert raw[HEADER.size:] == b"hello"


def test_reject_bad_length():
    try:
        decode_header(struct.pack(">QI", 1, 0))
    except ValueError:
        pass
    else:
        raise AssertionError("zero length accepted")
