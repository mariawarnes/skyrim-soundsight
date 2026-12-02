#!/usr/bin/env python3
"""SoundSight optional native-icon extraction for Linux / Steam Deck (Proton).

Reads hudmenu.swf from your own stock "Skyrim - Interface.bsa", renders the dragon-lair,
stable, giant-camp and grove map markers to PNG with FFDec, and installs them where the
plugin looks for them. The game archive and executable are never modified, and the
extracted Bethesda artwork must not be redistributed.

Java and FFDec are required. Pass --java and --ffdec-jar to use copies you already have
(no network access at all). Otherwise the script offers to download pinned, checksum-verified
portable copies into ~/.cache/SoundSight/tools; nothing is installed system-wide.

Only the Python 3 standard library is used, so it runs on stock SteamOS.
"""
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

SKYRIM_APPID = '489830'
HUD_SHA256 = '769bff704bed92f008f949219f5afa8f016d2f1b85a3c923869644f3fad10188'
# Sprite IDs verified against the stock HUD above.
SYMBOLS = {'dragon.png': 314, 'hoof.png': 332, 'giant.png': 348, 'nature.png': 310}
TOOLS = {
    'ffdec': ('https://github.com/jindrapetrik/jpexs-decompiler/releases/download/version26.3.0/ffdec_26.3.0.zip',
              '35f4930eb7c380afe66f2117f90b006deac0631473ad7500bb39c78f68645ecd', 'ffdec_26.3.0.zip'),
    'jre': ('https://github.com/adoptium/temurin21-binaries/releases/download/jdk-21.0.12.1%2B1/'
            'OpenJDK21U-jre_x64_linux_hotspot_21.0.12.1_1.tar.gz',
            '2413149700df0f7d440500a84a8f764c535f21e5a5e87d38328b64eec2c5b500',
            'OpenJDK21U-jre_x64_linux_hotspot_21.0.12.1_1.tar.gz'),
}
JRE_DIR = 'jdk-21.0.12.1+1-jre'
ICON_SUBDIR = Path('SKSE/Plugins/DirectionalSoundIndicator/icons')
PREFIX_LOCAL = Path('pfx/drive_c/users/steamuser/AppData/Local')


class SetupError(Exception):
    pass


# ---------------------------------------------------------------- Steam discovery
def steam_roots():
    home = Path.home()
    candidates = [home / '.local/share/Steam', home / '.steam/steam', home / '.steam/root',
                  home / '.var/app/com.valvesoftware.Steam/.local/share/Steam']
    seen, roots = set(), []
    for root in candidates:
        try:
            resolved = root.resolve()
        except OSError:
            continue
        if resolved.is_dir() and resolved not in seen:
            seen.add(resolved)
            roots.append(resolved)
    return roots


def steam_libraries():
    """Every Steam library folder, including SD cards listed in libraryfolders.vdf."""
    seen, libraries = set(), []
    for root in steam_roots():
        found = [root]
        vdf = root / 'steamapps/libraryfolders.vdf'
        if vdf.is_file():
            text = vdf.read_text(encoding='utf-8', errors='replace')
            found += [Path(m.replace('\\\\', '\\')) for m in re.findall(r'"path"\s+"([^"]+)"', text)]
        for library in found:
            if library.is_dir() and library.resolve() not in seen:
                seen.add(library.resolve())
                libraries.append(library)
    return libraries


def find_game():
    for library in steam_libraries():
        game = library / 'steamapps/common/Skyrim Special Edition'
        if (game / 'Data/Skyrim - Interface.bsa').is_file():
            return game
    return None


def find_prefix_local(game):
    """The Proton prefix's %LOCALAPPDATA%. Steam keeps compatdata in the game's own library."""
    libraries = [game.parent.parent.parent] + steam_libraries()
    for library in libraries:
        local = library / 'steamapps/compatdata' / SKYRIM_APPID / PREFIX_LOCAL
        if local.is_dir():
            return local
    return None


# ---------------------------------------------------------------- BSA reading
def read_hudmenu(archive):
    """Return the raw bytes of interface/hudmenu.swf from a Skyrim SE (v105) BSA."""
    with open(archive, 'rb') as f:
        header = f.read(36)
        if len(header) != 36:
            raise SetupError('Not a BSA archive.')
        magic, version, folder_offset, flags, folder_count, file_count, _, name_length, _ = \
            struct.unpack('<4sIIIIIIII', header)
        if magic != b'BSA\0':
            raise SetupError('Not a BSA archive.')
        if version != 105:
            raise SetupError('This helper requires a Skyrim SE BSA v105 archive.')
        if folder_count > 100000 or file_count > 1000000 or name_length > 100000000:
            raise SetupError('Invalid BSA table size.')
        f.seek(folder_offset)
        counts = []
        for _ in range(folder_count):
            _, count, _, _ = struct.unpack('<QIIQ', f.read(24))
            counts.append(count)
        entries = []
        for count in counts:
            folder = f.read(f.read(1)[0]).rstrip(b'\0').decode('utf-8', 'replace')
            for _ in range(count):
                _, size, offset = struct.unpack('<QII', f.read(16))
                entries.append((folder, size, offset))
        names = f.read(name_length).split(b'\0')
        for index, (folder, size, offset) in enumerate(entries):
            if folder != 'interface' or index >= len(names) or names[index] != b'hudmenu.swf':
                continue
            compressed = bool(flags & 4) != bool(size & 0x40000000)
            if compressed or flags & 0x100:
                raise SetupError('Compressed/embedded-name BSA payload is not supported by this helper.')
            length = size & 0x3fffffff
            if length > 20000000:
                raise SetupError('Unexpected HUD size.')
            f.seek(offset)
            data = f.read(length)
            if len(data) != length:
                raise SetupError('BSA archive is truncated.')
            return data
    raise SetupError('Stock hudmenu.swf was not found.')


# ---------------------------------------------------------------- tools
def sha256(path):
    digest = hashlib.sha256()
    with open(path, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            digest.update(block)
    return digest.hexdigest()


def fetch(name, tool_dir):
    url, expected, filename = TOOLS[name]
    target = tool_dir / filename
    if not target.is_file() or sha256(target) != expected:
        print(f'Downloading {filename} ...')
        partial = target.with_suffix(target.suffix + '.part')
        with urllib.request.urlopen(url, timeout=60) as response, open(partial, 'wb') as out:
            shutil.copyfileobj(response, out)
        partial.replace(target)
    if sha256(target) != expected:
        target.unlink(missing_ok=True)
        raise SetupError(f'{filename} failed checksum verification; it was deleted.')
    return target


def safe_extract_tar(archive, destination):
    with tarfile.open(archive) as tar:
        if hasattr(tarfile, 'data_filter'):
            tar.extractall(destination, filter='data')
            return
        root = destination.resolve()
        for member in tar.getmembers():
            target = (destination / member.name).resolve()
            if root not in target.parents and target != root:
                raise SetupError(f'Unsafe path in {archive.name}: {member.name}')
            if member.issym() or member.islnk():
                link = (target.parent / member.linkname).resolve()
                if root not in link.parents:
                    raise SetupError(f'Unsafe link in {archive.name}: {member.name}')
        tar.extractall(destination)


def prepare_tools(tool_dir, assume_yes):
    java = tool_dir / JRE_DIR / 'bin/java'
    ffdec = tool_dir / 'ffdec/ffdec.jar'
    if java.is_file() and ffdec.is_file():
        return java, ffdec
    if not assume_yes:
        print('Java and FFDec are needed to render the icons and were not found.')
        print(f'They can be downloaded from their official GitHub releases (about 70 MB) into\n  {tool_dir}')
        print('Both downloads are checked against pinned SHA-256 hashes. Nothing is installed system-wide.')
        if not sys.stdin.isatty() or input('Download them now? [y/N] ').strip().lower() not in ('y', 'yes'):
            raise SetupError('Cancelled. Re-run with --yes, or pass --java and --ffdec-jar to use your own copies.')
    tool_dir.mkdir(parents=True, exist_ok=True)
    jre_archive, ffdec_archive = fetch('jre', tool_dir), fetch('ffdec', tool_dir)
    if not java.is_file():
        shutil.rmtree(tool_dir / JRE_DIR, ignore_errors=True)
        safe_extract_tar(jre_archive, tool_dir)
    if not ffdec.is_file():
        shutil.rmtree(tool_dir / 'ffdec', ignore_errors=True)
        with zipfile.ZipFile(ffdec_archive) as z:
            z.extractall(tool_dir / 'ffdec')
    if not java.is_file() or not ffdec.is_file():
        raise SetupError('The downloaded tools did not contain the expected files.')
    java.chmod(java.stat().st_mode | 0o111)
    return java, ffdec


def export_icons(java, ffdec, swf, work):
    export = work / 'export'
    ids = ','.join(str(i) for i in SYMBOLS.values())
    command = [str(java), '-Djava.awt.headless=true', '-jar', str(ffdec),
               '-zoom', '6', '-format', 'sprite:png', '-selectid', ids, '-export', 'sprite', str(export), str(swf)]
    if subprocess.run(command).returncode != 0:
        raise SetupError('Native icon export failed.')
    results = {}
    folders = [p for p in export.iterdir() if p.is_dir()] if export.is_dir() else []
    for name, sprite in SYMBOLS.items():
        prefix = f'DefineSprite_{sprite}'
        folder = next((p for p in folders if p.name == prefix or p.name.startswith(prefix + '_')), None)
        png = folder / '1.png' if folder else None
        if not png or not png.is_file():
            raise SetupError(f'Missing exported PNG for {name}.')
        results[name] = png
    return results


# ---------------------------------------------------------------- main
def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n')[0])
    parser.add_argument('--game-path', type=Path, help='Skyrim Special Edition folder (found automatically if omitted)')
    parser.add_argument('--output-data-path', type=Path,
                        help='Data folder to write SKSE/Plugins/... into, e.g. a dedicated MO2 mod folder '
                             '(default: the game\'s Data folder)')
    parser.add_argument('--prefix-local', type=Path,
                        help='The Proton prefix\'s AppData/Local folder (found automatically if omitted)')
    parser.add_argument('--java', type=Path, help='Your own java executable (skips downloads)')
    parser.add_argument('--ffdec-jar', type=Path, help='Your own ffdec.jar (skips downloads)')
    parser.add_argument('--tool-dir', type=Path,
                        default=Path(os.environ.get('XDG_CACHE_HOME') or Path.home() / '.cache') / 'SoundSight/tools',
                        help='Where downloaded tools are kept (default: %(default)s)')
    parser.add_argument('--yes', action='store_true', help='Download the tools without asking')
    args = parser.parse_args(argv)

    game = args.game_path or find_game()
    if not game:
        raise SetupError('Skyrim Special Edition was not found in any Steam library. Pass --game-path.')
    archive = game / 'Data/Skyrim - Interface.bsa'
    if not archive.is_file():
        raise SetupError(f'{archive} does not exist. Check --game-path.')
    print(f'Game: {game}')

    swf_bytes = read_hudmenu(archive)
    if hashlib.sha256(swf_bytes).hexdigest() != HUD_SHA256:
        raise SetupError('This HUD revision has not been verified (a HUD mod may be packed into the archive). '
                         'Native icons were not changed; the mod will use its fallback glyphs.')

    if bool(args.java) != bool(args.ffdec_jar):
        raise SetupError('Pass both --java and --ffdec-jar, or neither.')
    if args.java:
        java, ffdec = args.java.resolve(), args.ffdec_jar.resolve()
        if not java.is_file() or not ffdec.is_file():
            raise SetupError('--java or --ffdec-jar does not point to a file.')
    else:
        java, ffdec = prepare_tools(args.tool_dir, args.yes)

    destinations = [(args.output_data_path or game / 'Data') / ICON_SUBDIR]
    prefix_local = args.prefix_local or find_prefix_local(game)
    if prefix_local:
        destinations.append(prefix_local / 'DirectionalSoundIndicator/icons')
    else:
        print('Note: the Proton prefix was not found (has the game been launched once?). '
              'Installing to the Data folder only, which is enough.')

    with tempfile.TemporaryDirectory(prefix='soundsight-icons-') as temp:
        work = Path(temp)
        swf = work / 'hudmenu.swf'
        swf.write_bytes(swf_bytes)
        icons = export_icons(java, ffdec, swf, work)
        for destination in destinations:
            destination.mkdir(parents=True, exist_ok=True)
            for name, png in icons.items():
                shutil.copyfile(png, destination / name)

    print('\nNative dragon, horseshoe, giant-camp and grove icons installed in:')
    for destination in destinations:
        print(f'  {destination}')
    print('Restart Skyrim. The SoundSight log should report "native dragon=true, native hoof=true".')
    print('Local extraction only; do not redistribute these PNGs.')
    if not args.java:
        print(f'The downloaded tools can be deleted afterwards: {args.tool_dir}')
    return 0


if __name__ == '__main__':
    try:
        sys.exit(main())
    except SetupError as error:
        print(f'Error: {error}', file=sys.stderr)
        sys.exit(1)
    except KeyboardInterrupt:
        sys.exit(130)
