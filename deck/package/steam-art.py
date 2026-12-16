#!/usr/bin/env python3
"""Give DCSS for Steam Deck its library art in Steam.

Steam keeps a non-Steam game's art in userdata/<user>/config/grid/, named by
the shortcut's app id. The id only exists once the game has been added to
Steam, so dcss-deck.sh runs this at every start. It finds the shortcut that
runs dcss-deck.sh from this folder in shortcuts.vdf and copies in any image
that's missing, with the icon as <appid>_icon.png. If the shortcut has no
icon, it also sets the shortcut's icon field in shortcuts.vdf to the game's
icon (Steam reads it at its next start). Steam shows the art after it
restarts.

Quiet and harmless: it never replaces art or an icon that's already there,
so ones you set yourself stay. It changes shortcuts.vdf only to fill an
empty icon, writing a new file and swapping it in, with a backup beside it
(shortcuts.vdf.dcss-backup).
"""
import glob
import os
import shutil
import struct
import sys

here = os.path.dirname(os.path.abspath(__file__))
launcher = os.path.join(here, "dcss-deck.sh")
art = os.path.join(here, "art")
# file in art/ -> name in grid/, after the app id
IMAGES = {"cover.png": "p.png", "wide.png": ".png",
          "hero.png": "_hero.png", "logo.png": "_logo.png"}
icon = os.path.join(here, "dat/tiles/stone_soup_icon-512x512.png")


def parse_vdf(data, pos=0):
    """Binary VDF: 0x00 nested map, 0x01 string, 0x02 int32, 0x08 end."""
    out = {}
    while pos < len(data):
        kind = data[pos]
        pos += 1
        if kind == 0x08:
            return out, pos
        end = data.index(b"\0", pos)
        key = data[pos:end].decode("utf-8", "replace").lower()
        pos = end + 1
        if kind == 0x00:
            out[key], pos = parse_vdf(data, pos)
        elif kind == 0x01:
            end = data.index(b"\0", pos)
            out[key] = data[pos:end].decode("utf-8", "replace")
            pos = end + 1
        elif kind == 0x02:
            out[key] = struct.unpack("<I", data[pos:pos + 4])[0]
            pos += 4
        else:
            raise ValueError("unknown VDF field type %d" % kind)
    return out, pos


def icon_fields(data, pos=0, out=None):
    """Where each shortcut's icon string sits: (start, end) of its value."""
    if out is None:
        out = []
    while pos < len(data):
        kind = data[pos]
        pos += 1
        if kind == 0x08:
            return out, pos
        end = data.index(b"\0", pos)
        key = data[pos:end].decode("utf-8", "replace").lower()
        pos = end + 1
        if kind == 0x00:
            _, pos = icon_fields(data, pos, out)
        elif kind == 0x01:
            end = data.index(b"\0", pos)
            if key == "icon":
                out.append((pos, end))
            pos = end + 1
        elif kind == 0x02:
            pos += 4
        else:
            raise ValueError("unknown VDF field type %d" % kind)
    return out, pos


def set_icon(vdf, exe_path):
    """Fill the empty icon of the shortcut whose exe is exe_path."""
    with open(vdf, "rb") as f:
        data = f.read()
    shortcuts = parse_vdf(data)[0].get("shortcuts", {})
    fields = icon_fields(data)[0]
    # Shortcuts and their icon fields come in the same order.
    entries = [e for e in shortcuts.values() if isinstance(e, dict)]
    if len(entries) != len(fields):
        return
    for entry, (start, end) in zip(entries, fields):
        exe = entry.get("exe", "").strip('"')
        if os.path.realpath(exe) != os.path.realpath(exe_path):
            continue
        if start != end or not os.path.exists(icon):
            return
        new = data[:start] + icon.encode() + data[end:]
        parse_vdf(new)  # still reads back
        backup = vdf + ".dcss-backup"
        if not os.path.exists(backup):
            shutil.copyfile(vdf, backup)
        tmp = vdf + ".dcss-new"
        with open(tmp, "wb") as f:
            f.write(new)
        os.replace(tmp, vdf)
        return


def main():
    home = os.path.expanduser("~")
    roots = [os.path.join(home, ".local/share/Steam"),
             os.path.join(home, ".steam/steam")]
    seen = set()
    for root in roots:
        for vdf in glob.glob(os.path.join(root, "userdata/*/config/shortcuts.vdf")):
            real = os.path.realpath(vdf)
            if real in seen:
                continue
            seen.add(real)
            try:
                with open(vdf, "rb") as f:
                    shortcuts = parse_vdf(f.read())[0].get("shortcuts", {})
            except (OSError, ValueError, IndexError, struct.error):
                continue
            for entry in shortcuts.values():
                if not isinstance(entry, dict) or "appid" not in entry:
                    continue
                exe = entry.get("exe", "").strip('"')
                if os.path.realpath(exe) != os.path.realpath(launcher):
                    continue
                grid = os.path.join(os.path.dirname(vdf), "grid")
                os.makedirs(grid, exist_ok=True)
                images = [(os.path.join(art, src), suffix)
                          for src, suffix in IMAGES.items()]
                images.append((icon, "_icon.png"))
                for src, suffix in images:
                    dst = os.path.join(grid, "%d%s" % (entry["appid"], suffix))
                    if not os.path.exists(dst) and os.path.exists(src):
                        shutil.copyfile(src, dst)
                if not entry.get("icon"):
                    try:
                        set_icon(vdf, launcher)
                    except (OSError, ValueError, IndexError, struct.error):
                        pass


if __name__ == "__main__":
    try:
        main()
    except Exception as e:  # never stop the game from starting
        print("steam-art: %s" % e, file=sys.stderr)
