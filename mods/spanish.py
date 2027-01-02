"""Compile display-only changes for Spanish Steam dialogue, choices and item text.

The input for --update is a private UTF-8 TSV with two columns, installed
text and revised text. Only the deltas are kept in the project. Provide the
installed text again as the revision to remove an existing correction.
"""
import argparse
import difflib
import json
from pathlib import Path
import re

CATALOG = Path(__file__).parent / "recursos/plus/spanish.tsv"
LIMIT = 512


def normalize(text):
    return re.sub(r"[\x00- ]+", " ", text).strip(" ")


def key(text):
    # FNV-1a on the same Unicode code units as the display buffer.
    value = 14695981039346656037
    for ch in text:
        value = ((value ^ ord(ch)) * 1099511628211) & 0xffffffffffffffff
    return value


def difference(source, target):
    """Keep punctuation changes small and whole replacement words legible."""
    left, right = (re.findall(r"\w+|[^\w]", s) for s in (source, target))
    edits = []
    for op, i, j, a, b in difflib.SequenceMatcher(None, left, right, autojunk=False).get_opcodes():
        if op != "equal":
            start = len("".join(left[:i]))
            end = start + len("".join(left[i:j]))
            insert = "".join(right[a:b])
            if edits and source[edits[-1][1]:start] == " ":
                edits[-1][1] = end
                edits[-1][2] += " " + insert
            else:
                edits.append([start, end, insert])
    return edits


def validate(length, edits):
    result = length
    previous = 0
    if not edits or not 0 < length < LIMIT:
        raise ValueError("Invalid source length or empty change")
    for start, end, insert in edits:
        if not (previous <= start <= end <= length) or any(
                not ch.isprintable() or ord(ch) > 65535 for ch in insert):
            raise ValueError("Invalid range or unsupported character")
        result += len(insert) - (end - start)
        previous = end
    if not 0 < result < LIMIT:
        raise ValueError("Revision does not fit the speech buffer")


def read(path=CATALOG):
    changes = {}
    for number, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
        try:
            code, length, delta = line.split("\t")
            length, delta = int(length), json.loads(delta)
            validate(length, delta)
            if not re.fullmatch("[0-9a-f]{16}", code) or int(code, 16) in changes:
                raise ValueError("Invalid or duplicate key")
            changes[int(code, 16)] = (length, delta)
        except (ValueError, TypeError) as error:
            raise ValueError(f"{path}:{number}: {error}") from error
    return changes


def update(pairs, path=CATALOG):
    changes = read(path) if path.exists() else {}
    seen = set()
    for line in pairs.read_text(encoding="utf-8").splitlines():
        original, revised = map(normalize, line.split("\t"))
        code = key(original)
        if code in seen:
            raise ValueError(f"Duplicate line in {pairs}: {code:016x}")
        seen.add(code)
        if original == revised:
            changes.pop(code, None)
        else:
            delta = difference(original, revised)
            validate(len(original), delta)
            changes[code] = (len(original), delta)
    with path.open("w", encoding="utf-8", newline="\n") as out:
        for code, (length, edits) in sorted(changes.items()):
            data = json.dumps(edits, ensure_ascii=False, separators=(",", ":"))
            print(f"{code:016x}\t{length}\t{data}", file=out)


def emit(changes):
    # All text is BMP. Use integer code units to avoid compiler code-page
    # differences and to keep the runtime data contiguous.
    print("static const SpanishLine spanishLines[]={")
    stream = []
    for code, (length, edits) in sorted(changes.items()):
        print(f"    {{0x{code:016x}ULL,{len(stream)},{length},{len(edits)}}},")
        for start, end, insert in edits:
            stream.extend((start, end, len(insert)))
            stream.extend(map(ord, insert))
    print("};\nstatic const unsigned short spanishEdits[]={")
    for offset in range(0, len(stream), 24):
        print("    " + ",".join(map(str, stream[offset:offset+24])) + ",")
    print("};")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--update", type=Path, help="Local UTF-8 TSV of original and revised lines")
    args = parser.parse_args()
    if args.update:
        update(args.update)
    else:
        emit(read())
