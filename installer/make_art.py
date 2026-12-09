"""Drop100K installer art: the wizard banner, the small wizard image and the setup icon.

Standard library only. Text is drawn with Windows' own Segoe UI Bold through GDI (ctypes), so the art needs no
Pillow and matches the in-game "Vice paper" palette of src\\menu.h. Run from the installer\\ folder:
    python make_art.py
"""
import ctypes
import os
import struct
import zlib
from ctypes import wintypes

gdi32 = ctypes.windll.gdi32

# Palette (same values as menu.h, without alpha).
INK, PAPER, MIST = 0x0B1020, 0xF4F1EA, 0xA9B4C2
SUNRISE_A, SUNRISE_B = 0x2E88A6, 0xB25E00


def text_size(s, px_height, bold=True):
    """Width and height, in pixels, of `s` in the font text() uses (measured with GDI)."""
    class SIZE(ctypes.Structure):
        _fields_ = [("cx", wintypes.LONG), ("cy", wintypes.LONG)]
    hdc = gdi32.CreateCompatibleDC(None)
    font = gdi32.CreateFontW(-px_height, 0, 0, 0, 700 if bold else 400, 0, 0, 0, 0, 0, 0, 5, 0, "Segoe UI")
    gdi32.SelectObject(hdc, font)
    size = SIZE()
    gdi32.GetTextExtentPoint32W(hdc, s, len(s), ctypes.byref(size))
    gdi32.DeleteObject(font)
    gdi32.DeleteDC(hdc)
    return size.cx, size.cy


def fit_height(s, max_w, start_px, min_px=10, bold=True):
    """Largest font height from start_px down at which `s` is at most max_w pixels wide."""
    px = start_px
    while px > min_px and text_size(s, px, bold)[0] > max_w:
        px -= 1
    return px


class BITMAPINFOHEADER(ctypes.Structure):
    _fields_ = [("biSize", wintypes.DWORD), ("biWidth", wintypes.LONG), ("biHeight", wintypes.LONG),
                ("biPlanes", wintypes.WORD), ("biBitCount", wintypes.WORD), ("biCompression", wintypes.DWORD),
                ("biSizeImage", wintypes.DWORD), ("biXPelsPerMeter", wintypes.LONG),
                ("biYPelsPerMeter", wintypes.LONG), ("biClrUsed", wintypes.DWORD),
                ("biClrImportant", wintypes.DWORD)]


class BITMAPINFO(ctypes.Structure):
    _fields_ = [("bmiHeader", BITMAPINFOHEADER), ("bmiColors", wintypes.DWORD * 3)]


class Canvas:
    """An RGB image: `px` holds w*h*3 bytes in BGR order, rows top to bottom."""

    def __init__(self, w, h, fill_rgb):
        self.w, self.h = w, h
        self.px = bytearray(bytes((fill_rgb & 255, (fill_rgb >> 8) & 255, (fill_rgb >> 16) & 255)) * (w * h))

    def rect(self, x, y, w, h, rgb):
        bgr = bytes((rgb & 255, (rgb >> 8) & 255, (rgb >> 16) & 255))
        x0, x1 = max(0, x), min(self.w, x + w)
        if x1 <= x0:
            return
        for yy in range(max(0, y), min(self.h, y + h)):
            o = yy * self.w * 3 + x0 * 3
            self.px[o:o + (x1 - x0) * 3] = bgr * (x1 - x0)

    def text(self, x, y, s, px_height, rgb, bold=True):
        """Draws `s` with Segoe UI onto a 32-bit DIB through GDI, then blends it over the canvas."""
        w, h = self.w, self.h
        hdc = gdi32.CreateCompatibleDC(None)
        bi = BITMAPINFO()
        bi.bmiHeader.biSize = ctypes.sizeof(BITMAPINFOHEADER)
        bi.bmiHeader.biWidth, bi.bmiHeader.biHeight = w, -h          # negative = top-down rows
        bi.bmiHeader.biPlanes, bi.bmiHeader.biBitCount = 1, 32
        bits = ctypes.c_void_p()
        bmp = gdi32.CreateDIBSection(hdc, ctypes.byref(bi), 0, ctypes.byref(bits), None, 0)
        gdi32.SelectObject(hdc, bmp)
        gdi32.SetBkMode(hdc, 1)                                       # TRANSPARENT
        r, g, b = (rgb >> 16) & 255, (rgb >> 8) & 255, rgb & 255
        gdi32.SetTextColor(hdc, r | (g << 8) | (b << 16))             # COLORREF = 0x00BBGGRR
        # CreateFontW(Height, Width, Escapement, Orientation, Weight, Italic, Underline, StrikeOut, CharSet,
        #             OutPrecision, ClipPrecision, Quality, PitchAndFamily, Face)
        font = gdi32.CreateFontW(-px_height, 0, 0, 0, 700 if bold else 400, 0, 0, 0, 0, 0, 0, 5, 0, "Segoe UI")
        gdi32.SelectObject(hdc, font)
        gdi32.TextOutW(hdc, x, y, s, len(s))                          # TextOutW lives in gdi32
        gdi32.GdiFlush()
        buf = ctypes.string_at(bits, w * h * 4)                       # BGRA, zero where nothing was drawn
        px, bw = self.px, w * 4
        for yy in range(h):
            row, dst = yy * bw, yy * w * 3
            for xx in range(w):
                o = row + xx * 4
                cov = max(buf[o], buf[o + 1], buf[o + 2])
                if cov:
                    a = cov / 255.0
                    po = dst + xx * 3
                    for k in range(3):                                # BGR in both buffers
                        px[po + k] = int(buf[o + k] + px[po + k] * (1.0 - a))
        gdi32.DeleteObject(font)
        gdi32.DeleteObject(bmp)
        gdi32.DeleteDC(hdc)

    def scaled(self, w, h):
        """Box-filter downscale to w x h."""
        out = Canvas(w, h, 0)
        xr, yr = self.w / w, self.h / h
        for yy in range(h):
            y0, y1 = int(yy * yr), max(int(yy * yr) + 1, int((yy + 1) * yr))
            for xx in range(w):
                x0, x1 = int(xx * xr), max(int(xx * xr) + 1, int((xx + 1) * xr))
                acc = [0, 0, 0]
                n = 0
                for sy in range(y0, y1):
                    ro = sy * self.w * 3
                    for sx in range(x0, x1):
                        o = ro + sx * 3
                        acc[0] += self.px[o]
                        acc[1] += self.px[o + 1]
                        acc[2] += self.px[o + 2]
                        n += 1
                o = (yy * w + xx) * 3
                out.px[o], out.px[o + 1], out.px[o + 2] = acc[0] // n, acc[1] // n, acc[2] // n
        return out

    def save_bmp(self, path):
        """24-bit uncompressed BMP; rows top-down (negative height), each padded to a multiple of 4 bytes."""
        stride = (self.w * 3 + 3) & ~3
        data = bytearray()
        for yy in range(self.h):
            row = self.px[yy * self.w * 3:(yy + 1) * self.w * 3]
            data += row + b"\x00" * (stride - len(row))
        header = struct.pack("<2sIHHI", b"BM", 54 + len(data), 0, 0, 54)
        info = struct.pack("<IiiHHIIiiII", 40, self.w, -self.h, 1, 24, 0, len(data), 2835, 2835, 0, 0)
        with open(path, "wb") as f:
            f.write(header + info + data)

    def save_png(self, path=None):
        """8-bit RGB PNG; returns the bytes and also writes them when `path` is given."""
        raw = b""
        for yy in range(self.h):
            row = self.px[yy * self.w * 3:(yy + 1) * self.w * 3]
            rgb_row = bytearray(len(row))
            rgb_row[0::3], rgb_row[1::3], rgb_row[2::3] = row[2::3], row[1::3], row[0::3]   # BGR -> RGB
            raw += b"\x00" + bytes(rgb_row)

        def chunk(tag, body):
            return (struct.pack(">I", len(body)) + tag + body
                    + struct.pack(">I", zlib.crc32(tag + body) & 0xFFFFFFFF))

        png = (b"\x89PNG\r\n\x1a\n"
               + chunk(b"IHDR", struct.pack(">IIBBBBB", self.w, self.h, 8, 2, 0, 0, 0))
               + chunk(b"IDAT", zlib.compress(raw, 9))
               + chunk(b"IEND", b""))
        if path is not None:
            with open(path, "wb") as f:
                f.write(png)
        return png


def sunrise_bar(c, h, split=0.6):
    """The signature bar: teal over the left 60 %, orange over the right 40 %."""
    left = int(round(c.w * split))
    c.rect(0, 0, left, h, SUNRISE_A)
    c.rect(left, 0, c.w - left, h, SUNRISE_B)


def make_banner(path):
    """WizardImageFile: 240x459 keeps the required 164:314 aspect and is the size of Inno's built-in image."""
    c = Canvas(240, 459, INK)
    sunrise_bar(c, 14)
    title_px = fit_height("DROP100K", 200, 40)                    # 200 = width minus 2 x 20 px padding
    c.text(20, 40, "DROP100K", title_px, PAPER)
    c.text(20, 40 + text_size("DROP100K", title_px)[1] + 10, "BIJOY", 20, MIST)
    c.rect(20, 140, 200, 2, SUNRISE_A)
    c.text(20, 366, "GTA VI", 19, PAPER)
    c.text(20, 398, "larp", 19, MIST)
    c.save_bmp(path)


def make_small(path):
    """WizardSmallImageFile: the area is square; 147x147 is the size of Inno's built-in small image."""
    c = Canvas(147, 147, INK)
    sunrise_bar(c, 14)
    title_px = fit_height("DROP100K", 119, 30)                    # 119 = width minus 2 x 14 px padding
    c.text(14, 34, "DROP100K", title_px, PAPER)
    c.text(14, 34 + text_size("DROP100K", title_px)[1] + 12, "BIJOY", 17, MIST)
    c.save_bmp(path)


def make_icon(path):
    """SetupIconFile: four PNG-compressed sizes (256, 48, 32, 16) in one .ico."""
    big = Canvas(256, 256, INK)
    sunrise_bar(big, 24)
    w_d, h_d = text_size("D", 150)
    big.text((256 - w_d) // 2, (256 - 24 - h_d) // 2 + 24, "D", 150, PAPER)   # centred under the bar
    sizes = (256, 48, 32, 16)
    pngs = [big.scaled(s, s).save_png() for s in sizes]
    with open(path, "wb") as f:
        f.write(struct.pack("<HHH", 0, 1, len(sizes)))
        offset = 6 + 16 * len(sizes)
        for s, blob in zip(sizes, pngs):
            dim = 0 if s == 256 else s                                  # 0 means 256 in an ICO entry
            f.write(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(blob), offset))
            offset += len(blob)
        for blob in pngs:
            f.write(blob)


if __name__ == "__main__":
    out = os.path.join(os.path.dirname(os.path.abspath(__file__)), "art")
    os.makedirs(out, exist_ok=True)
    make_banner(os.path.join(out, "wizard.bmp"))
    print("wrote art\\wizard.bmp 240x459")
    make_small(os.path.join(out, "wizard-small.bmp"))
    print("wrote art\\wizard-small.bmp 147x147")
    make_icon(os.path.join(out, "drop100k.ico"))
    print("wrote art\\drop100k.ico 4 sizes")
