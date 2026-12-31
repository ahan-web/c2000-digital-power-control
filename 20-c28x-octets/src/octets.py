"""Two encoders, one explicit big-endian wire format and a separate layout probe."""
import csv
import struct
import sys


def through_words(value, tag):
    bits = int.from_bytes(struct.pack(">f", value), "big")
    words = (bits >> 16, bits & 0xffff, tag)
    wire = bytes(octet for word in words for octet in (word >> 8, word & 255))
    return words, wire


def read_words(wire):
    hi, lo, tag = struct.unpack(">HHH", wire)
    bits = (hi << 16) | lo
    return struct.unpack(">f", bits.to_bytes(4, "big"))[0], tag


def check(row):
    expected = float(row["amps"]), int(row["tag"], 16)
    golden = bytes.fromhex(row["hex"])
    words, wire = through_words(*expected)
    pc = struct.pack(">fH", *expected)
    if wire != golden or pc != golden:
        return "reference mismatch"
    if read_words(pc) != expected or struct.unpack(">fH", wire) != expected:
        return "round trip mismatch"
    sent = int(row["sent_octets"])
    if sent != len(wire):
        return f"sent={sent} expected={len(wire)} octets"
    # Independent packed record with a plain double followed by the same tag.
    fmt = {"COFF": ">f", "EABI": ">d"}[row["abi"]]
    scalar = struct.pack(fmt, expected[0])
    record = scalar + struct.pack(">H", expected[1])
    offset = int(row["tag_offset"])
    if offset != len(scalar):
        return f"double_tag_offset={offset} expected={len(scalar)} octets"
    if record[offset:] != golden[-2:]:
        return "tag mismatch"
    return f"PASS {wire.hex()} words={len(words)} octets={sent} double_tag_offset={offset}"


if __name__ == "__main__":
    with open(sys.argv[1], newline="", encoding="utf-8") as stream:
        results = [check(row) for row in csv.DictReader(stream)]
    print("\n".join(results) or "no vectors")
    sys.exit(int(not results or any(not r.startswith("PASS ") for r in results)))
