"""Art for the intro credits, drawn at build time from nothing but this code.

The joke: the credits are a golf scorecard, and the original team are its holes (names and jobs from
the game's own credits room, MENU_Credits* in translations/UCG_T.csv; source/main.c writes them on the
card with the 3DS's system font). The bottom screen is a putting green whose flag carries the porter's
logo (port-art/nickbin-logo.jpg, made by NickBin for the port).

None of it uses the game's files, so it is built into the 3dsx/cia (romfs/port/).
"""
import os

from PIL import Image, ImageDraw

LOGO = os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))),
                    "port-art", "nickbin-logo.jpg")

PAPER = (244, 236, 210, 255)
RULE = (150, 186, 222, 255)
MARGIN = (214, 92, 92, 255)
GREEN_A = (86, 170, 72)
GREEN_B = (74, 154, 62)


def scorecard():
    """The blank card, 384x226: ruled paper, a red margin, a column for par, and a pencil circle
    around hole 1's par (SH2K's hole in one). main.c's intro text lines up with these rows."""
    W, H = 384, 226
    im = Image.new("RGBA", (W, H), (0, 0, 0, 0))
    d = ImageDraw.Draw(im)
    d.rectangle((0, 0, W - 1, H - 1), fill=PAPER, outline=(190, 178, 150, 255))
    for y in range(52, H - 6, 22):
        d.line((2, y, W - 3, y), fill=RULE, width=1)
    d.line((34, 2, 34, H - 3), fill=MARGIN, width=2)
    d.line((W - 46, 30, W - 46, 162), fill=RULE, width=1)
    cy = 52 + 11
    d.ellipse((W - 39, cy - 10, W - 15, cy + 11), outline=MARGIN, width=2)
    return im


def green():
    """The bottom screen: a mowed putting green with its cup, 320x240."""
    im = Image.new("RGBA", (320, 240), GREEN_A + (255,))
    d = ImageDraw.Draw(im)
    for i in range(-12, 20):  # diagonal mowing stripes
        x = i * 32
        d.polygon([(x, 0), (x + 16, 0), (x + 16 + 120, 240), (x + 120, 240)], fill=GREEN_B + (255,))
    # the cup, seen from a little above
    d.ellipse((222, 168, 262, 182), fill=(34, 40, 30, 255))
    d.ellipse((222, 166, 262, 178), outline=(232, 232, 220, 255), width=2)
    return im


def logo():
    """The porter's logo for the flag, 128x128."""
    if not os.path.exists(LOGO):
        return None
    return Image.open(LOGO).convert("RGBA").resize((128, 128), Image.LANCZOS)


def entries():
    """(name, image, anchor) for the credits sheet."""
    out = [("cr_card", scorecard(), (192, 113)), ("cr_green", green(), (0, 0))]
    lg = logo()
    if lg is not None:
        out.append(("cr_logo", lg, (0, 0)))
    return out
