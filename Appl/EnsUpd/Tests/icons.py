"""Run python3 Tests/icons.py [--write] from Appl/EnsUpd to check or rebuild."""
from pathlib import Path
import re
import subprocess
import sys
import tempfile

art = Path(__file__).resolve().parents[1] / 'Art'
source = art / 'leaf.pcx'
header = source.read_bytes()[:128]
assert header[3] == 1 and header[65] == 4
palette = [header[i:i+3] for i in range(16, 64, 3)]
key = palette.index(bytes.fromhex('ff00ff'))
assert palette[0] == bytes(3)  # cvtpcx -b uses index zero for black.

sheet = subprocess.check_output(["magick", str(source), "-depth", "8", "rgb:-"])
geos = {0: bytes(3), 2: b"\x00\xaa\x00", 10: b"\x55\xff\x55",
        14: b"\xff\xff\x55", 15: b"\xff\xff\xff"}

# The file icons use leaf1. The tool icons use leaf2. Read from top to bottom.
formats = [
    ('VGA', 48, 30, 'normal', True),
    ('Mono', 48, 30, 'normal', False),
    ('EGA', 48, 30, 'squished', True),
    ('HGC', 48, 30, 'squished', False),
    ('CGA', 48, 14, 'verySquished', False),
    ('Tool', 15, 15, 'normal', True),
    ('ToolMono', 15, 15, 'normal', False),
    ('ToolCGA', 15, 10, 'verySquished', False),
]


def check(chunk, w, h, color, y):
    op = 'Draw' if color else 'Fill'
    fmt = '(BMF_4BIT|BMT_MASK)' if color else 'BMF_MONO'
    assert f'cachedSize = {w}, {h};' in chunk
    assert f'Bitmap ({w},{h},' in chunk and f',{fmt}),' in chunk
    length = re.search(rf'GS{op}BitmapAtCP\((\d+)\)', chunk)
    data = bytes.fromhex(''.join(re.findall(r'0x(..)', chunk)))
    assert int(length[1]) == len(data) + 6
    stream = iter(data)
    for row in range(y, y + h):
        stride = (w + 7) // 8
        size = stride + ((w + 1) // 2 if color else 0)
        pixels = bytearray()
        while len(pixels) < size:
            n = next(stream) if 'BMC_PACKBITS' in chunk else 0
            if n < 128:
                pixels.extend(next(stream) for _ in range(n + 1))
            else:
                pixels.extend([next(stream)] * (257 - n))
        assert len(pixels) == size
        for x in range(w):
            offset = 3 * (48 * row + x)
            rgb = sheet[offset:offset+3]
            visible = pixels[x // 8] & (128 >> (x % 8))
            assert bool(visible) == (rgb != palette[key]), (row, x)
            if visible:
                index = 0
                if color:
                    pair = pixels[stride + x // 2]
                    index = pair & 15 if x % 2 else pair >> 4
                assert geos[index] == rgb, (row, x, index, rgb)
    assert next(stream, None) is None


def generate(output):
    y = 0
    chunks = []
    for name, w, h, aspect, color in formats:
        style = 'tool' if w == 15 else 'icon'
        size = 'standard' if h == 30 else 'tiny'
        flags = [f'-m{key}'] if color else ['-b', '-f']
        subprocess.run(['cvtpcx', '-G', '-2', '-t', *flags, f'-y{y}',
                        f'-w{w}', f'-h{h}', f'-S{style}', f'-s{size}',
                        f'-a{aspect}', f'-nLeaf{name}', f'-o{output}',
                        source.name], cwd=art, check=True)
        chunk = output.read_text()
        assert f"size = {size};" in chunk and f"style = {style};" in chunk
        assert f"aspectRatio = {aspect};" in chunk
        assert "color = " + ("color4;" if color else "gray1;") in chunk
        check(chunk, w, h, color, y)
        chunks.append(chunk)
        y += h
    return '\n'.join(chunks).encode()

with tempfile.TemporaryDirectory() as folder:
    data = generate(Path(folder) / 'icon.goh')
token = art / 'token.goh'
if sys.argv[1:] == ['--write']:
    token.write_bytes(data)
assert token.read_bytes() == data, 'Run with --write to update token.goh'
