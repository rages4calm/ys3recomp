"""Render the launcher's hand-drawn SVG icons to multi-size .ico files (Edge headless renders, Pillow packs).

    python -B scripts/make_icons.py

Reads launcher/launcher-icon.svg and launcher/game-icon.svg; writes launcher/icons/launcher.ico and
launcher/icons/game.ico (16..256 px). The .ico files are build outputs (not tracked); the launcher project embeds
launcher.ico and ships both when they exist. Requires Microsoft Edge and Pillow.
"""
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
LAUNCHER = ROOT / 'launcher'
EDGE = r'C:\Program Files (x86)\Microsoft\Edge\Application\msedge.exe'
SIZES = (16, 24, 32, 48, 64, 128, 256)


def render(svg: Path, out: Path, size: int = 256) -> None:
    with tempfile.TemporaryDirectory() as d:
        page = Path(d) / 'page.html'
        page.write_text(f'<html><body style="margin:0;background:transparent">'
                        f'<img src="{svg.as_uri()}" width="{size}" height="{size}"></body></html>', encoding='utf-8')
        subprocess.run([EDGE, '--headless=new', '--disable-gpu', '--hide-scrollbars', '--default-background-color=00000000',
                        f'--user-data-dir={Path(d) / "profile"}', f'--window-size={size + 64},{size + 64}',
                        f'--screenshot={out}', page.as_uri()], check=True, capture_output=True, timeout=60)


def main() -> int:
    target = LAUNCHER / 'icons'
    target.mkdir(exist_ok=True)
    for name in ('launcher', 'game'):
        with tempfile.TemporaryDirectory() as d:
            shot = Path(d) / 'shot.png'
            render(LAUNCHER / f'{name}-icon.svg', shot)
            image = Image.open(shot).convert('RGBA').crop((0, 0, 256, 256))
            image.save(target / f'{name}.ico', sizes=[(s, s) for s in SIZES])
        print(name, '->', target / f'{name}.ico')
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
