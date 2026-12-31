"""Verify NetImmerse 2.3 surface records before changing texture coordinates."""
import hashlib
import re


def surfaces(source, expected, label):
    """Yield the payload start and mapping parameters of each selected NiTriShape.

    The key is the serialized object ID. Descriptors contain a payload length,
    the mapping parameters and a digest over the complete original payload.
    """
    remaining = set(expected)
    for record in re.finditer(rb"\x0a\0\0\0NiTriShape(.{4})", source, re.DOTALL):
        key = int.from_bytes(record[1], "little")
        if key not in expected:
            continue
        start = record.end()
        length, *params, digest = expected[key]
        if key not in remaining or hashlib.sha256(source[start:start+length]).hexdigest() != digest:
            raise ValueError(f"Unrecognized {label} surface {key:08x}")
        remaining.remove(key)
        yield start, params
    if remaining:
        raise ValueError(f"Missing {label} surfaces")
