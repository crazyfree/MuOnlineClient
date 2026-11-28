"""Reads and writes the texts of the original client's language files (Data/Local/<Language>).

Each format is described by where its texts are; everything else in a file is copied unchanged.
See README.md.
"""
from __future__ import annotations

import struct
from dataclasses import dataclass

BUX_CODE = bytes([0xFC, 0xCF, 0xAB])


def bux(data: bytes) -> bytes:
    """BuxConvert of the client (_crypt.h): XOR with a three-byte key, from the buffer's start."""
    return bytes(b ^ BUX_CODE[i % 3] for i, b in enumerate(data))


def read_text(raw: bytes) -> str:
    raw = raw.split(b"\0", 1)[0]
    try:
        return raw.decode("utf-8")
    except UnicodeDecodeError:
        # A few English texts kept the Korean code page's symbols (an ellipsis, quotes, arrows),
        # which the client cannot show. Only translated texts are written back.
        return raw.decode("cp949", "replace")


def write_text(text: str, size: int, where: str) -> bytes:
    data = text.encode("utf-8")
    if len(data) >= size:
        raise ValueError(f"{where}: {len(data)} bytes, the field holds {size - 1}: {text!r}")
    return data + b"\0" * (size - len(data))


@dataclass(frozen=True)
class FixedFormat:
    """Records of one size. `fields` are (offset, size) of the texts inside a record.

    per_record: BuxConvert runs on each record (True) or once over all records (False).
    header/trailer: bytes before and after the records, copied as they are.
    """

    records: int
    record_size: int
    fields: tuple[tuple[int, int], ...]
    per_record: bool
    header: int = 0
    trailer: int = 0

    def _records(self, data: bytes) -> list[bytearray]:
        expected = self.header + self.records * self.record_size + self.trailer
        if len(data) != expected:
            raise ValueError(f"size {len(data)}, expected {expected}")
        body = data[self.header : self.header + self.records * self.record_size]
        if not self.per_record:
            body = bux(body)
        out = []
        for i in range(self.records):
            rec = body[i * self.record_size : (i + 1) * self.record_size]
            out.append(bytearray(bux(rec) if self.per_record else rec))
        return out

    def _layout(self, rec: bytes) -> list[tuple[int, int, int]]:
        """(field, offset, capacity) of each text that starts a field.

        The client reads a field up to its first NUL, so a full field runs on into the next one
        (MasterSkillTooltip's Info6 into Info7). Such a text may fill the fields it ran over
        again; a field it covers is not a text of its own.
        """
        layout = []
        covered_until = 0
        for f, (off, size) in enumerate(self.fields):
            if off < covered_until:
                continue
            end = rec.find(b"\0", off)
            end = len(rec) if end < 0 else end
            capacity = size
            for later_off, later_size in self.fields[f + 1 :]:
                if later_off <= end:
                    capacity = later_off + later_size - off
            layout.append((f, off, capacity))
            covered_until = end
        return layout

    def texts(self, data: bytes) -> dict[str, str]:
        result = {}
        for i, rec in enumerate(self._records(data)):
            for f, off, capacity in self._layout(rec):
                text = read_text(rec[off : off + capacity])
                if text.strip():
                    result[f"{i}.{f}"] = text
        return result

    def replace(self, data: bytes, texts: dict[str, str]) -> bytes:
        recs = self._records(data)
        layouts = [{f: (off, cap) for f, off, cap in self._layout(r)} for r in recs]
        for key, text in texts.items():
            i, f = (int(p) for p in key.split("."))
            off, capacity = layouts[i][f]
            recs[i][off : off + capacity] = write_text(text, capacity, key)
        body = b"".join(bux(bytes(r)) if self.per_record else bytes(r) for r in recs)
        if not self.per_record:
            body = bux(body)
        end = self.header + self.records * self.record_size
        return data[: self.header] + body + data[end:]


class QuestWordsFormat:
    """QuestWords_<lang>.bmd: entries of {int index; short length} and `length` text bytes.

    The header and the text are each BuxConverted from their own start (QuestMng.cpp).
    """

    max_bytes = 1024

    def _entries(self, data: bytes):
        p = 0
        while p < len(data):
            index, length = struct.unpack("<ih", bux(data[p : p + 6]))
            p += 6
            yield index, data[p : p + length]
            p += length

    def texts(self, data: bytes) -> dict[str, str]:
        return {str(i): read_text(bux(raw)) for i, raw in self._entries(data)}

    def replace(self, data: bytes, texts: dict[str, str]) -> bytes:
        out = bytearray()
        for index, raw in self._entries(data):
            text = texts.get(str(index))
            if text is not None:
                encoded = text.encode("utf-8") + b"\0"
                if len(encoded) > self.max_bytes:
                    raise ValueError(f"{index}: {len(encoded)} bytes, at most {self.max_bytes}")
                raw = bux(encoded)
            out += bux(struct.pack("<ih", index, len(raw))) + raw
        return bytes(out)


def _slide_fields() -> tuple[tuple[int, int], ...]:
    # SLIDEHELP (SlideTicker.h): {int delay; float speed; 5 x {int level; int number; char text[32][256]}}.
    # Read as one record of 41008 bytes; a level's unused lines are empty and stay so.
    return tuple((8 + level * 8200 + 8 + line * 256, 256) for level in range(5) for line in range(32))


# File name (with {lang} for the folder's lower-case language) -> format.
FORMATS = {
    "QuestWords_{lang}.bmd": QuestWordsFormat(),
    # QuestAttributeFile (CSQuest.cpp): the quest's name at 6, char[32].
    "Quest_{lang}.bmd": FixedFormat(200, 744, ((6, 32),), per_record=True),
    "slide_{lang}.bmd": FixedFormat(1, 41008, _slide_fields(), per_record=False),
    # SOCKET_OPTION_INFO_FILE (SocketSystem.h): the option's name at 8, char[64].
    "socketitem_{lang}.bmd": FixedFormat(150, 104, ((8, 64),), per_record=True),
    # The Jewel of Harmony options (UIJewelHarmony.cpp): the name at 4, char[60]; one BuxConvert.
    "JewelOfHarmonyOption_{lang}.bmd": FixedFormat(30, 180, ((4, 60),), per_record=False),
    # _MASTER_SKILL_TOOLTIP_FILE (MasterLevel.h): {int skill; WORD class; char Info1..Info7}, two
    # bytes of padding, then a checksum after the records that the client ignores.
    "MasterSkillTooltip_{lang}.bmd": FixedFormat(
        512,
        616,
        ((6, 64), (70, 256), (326, 32), (358, 64), (422, 64), (486, 64), (550, 64)),
        per_record=True,
        trailer=4,
    ),
}
