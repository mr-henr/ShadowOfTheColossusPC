"""Persist the selected texture pack and optional PNG export."""
from os import linesep
from pathlib import Path
import hashlib
import json
import os
import re
import shutil
import stat
import struct
import tempfile
import zipfile
import zlib

from graphics import Graphics
from language import translate as tr
from texture_pack_import import (MAP_HEADER, MAX_MAP_BYTES, encode_map, linked, pcsx2_folders, pcsx2_id,
                                 prepare_manifest, prepare_pcsx2, report_text, safe_relative, usa_folder)

TEXTURE_NAME = re.compile(r"[0-9a-f]{16}\.(?:png|dds)")
CACHE_NAME = re.compile(r"[0-9a-f]{32}\.sotctex(?:\.tmp)?")
PNG_HEADER = b"\x89PNG\r\n\x1a\n\x00\x00\x00\x0dIHDR"
MAX_DIMENSION = 8192
MAX_IMAGE_BYTES = 128 * 1024 * 1024


def pack_content(folder):
    """Find the first usable name without opening images or walking into dumps."""
    pending = [folder]
    replacements = None
    while pending:
        root = pending.pop()
        if linked(root) or root.name.casefold() == "dumps":
            continue
        manifest = root / "texture-map.json"
        if manifest.is_file():
            return root, "manifest"
        with os.scandir(root) as entries:
            for entry in entries:
                if entry.is_dir(follow_symlinks=False):
                    pending.append(root / entry.name)
                elif entry.is_file():
                    if TEXTURE_NAME.fullmatch(entry.name):
                        return root, "native"
                    identity = pcsx2_id(entry.name)
                    if identity and not identity[4]:  # a separate mip needs its base image
                        if root == folder and usa_folder(root):
                            return folder, "pcsx2"
                        if replacements is None:
                            replacements = pcsx2_folders(folder)
                        if not root.is_relative_to(replacements):
                            pending = [replacements]
                            break
                        if not usa_folder(root):
                            raise ValueError(tr("Este pacote identifica outra edição do jogo. O importador aceita a edição USA (SCUS-97472)."))
                        return replacements, "pcsx2"
    return None


def dds_dimensions(header, size):
    """Check the same 2D BC formats and mip lengths as the native loader."""
    if len(header) < 128 or not header.startswith(b"DDS "):
        return None
    length, _, height, width, _, depth, levels = struct.unpack_from("<7I", header, 4)
    pixel_format, pixel_flags, four_cc = struct.unpack_from("<II4s", header, 76)
    caps2, = struct.unpack_from("<I", header, 112)
    levels = max(1, levels)
    if (length != 124 or pixel_format != 32 or not pixel_flags & 4 or caps2 or depth > 1
            or not (0 < width <= MAX_DIMENSION and 0 < height <= MAX_DIMENSION)
            or levels > max(width, height).bit_length()):
        return None
    dimensions = width, height
    payload = size - 128
    if four_cc == b"DX10" and len(header) >= 148:
        dxgi, dimension, misc, array_size, alpha = struct.unpack_from("<5I", header, 128)
        if dimension != 3 or misc & 4 or array_size != 1 or alpha not in (0, 1, 3):
            return None
        block_bytes = {71: 8, 72: 8, 74: 16, 75: 16, 77: 16, 78: 16, 98: 16, 99: 16}.get(dxgi)
        payload -= 20
    else:
        block_bytes = {b"DXT1": 8, b"DXT3": 16, b"DXT5": 16}.get(four_cc)
    if block_bytes is None:
        return None
    for _ in range(levels):
        payload -= ((width + 3) // 4) * ((height + 3) // 4) * block_bytes
        width, height = max(1, width // 2), max(1, height // 2)
    return dimensions if payload >= 0 else None


class TextureMods:
    def __init__(self, library):
        self.config = library.directory / "texture-mods.json"
        self.exports = library.directory / "textures" / "exported"
        self.maps = self.exports.parent / "maps"
        self.packs = self.exports.parent / "packs"
        self.cache = self.exports.parent / "cache"
        self.graphics = Graphics(library)

    def state(self):
        try:
            state = json.loads(self.config.read_text(encoding="utf-8"))
        except (OSError, ValueError):
            state = {}
        return state if isinstance(state, dict) else {}

    @staticmethod
    def absolute_path(value):
        return Path(value) if isinstance(value, str) and value and "\0" not in value and Path(value).is_absolute() else None

    def pack_key(self, folder):
        """An installed pack keeps its choice and map when the data directory moves."""
        return folder.name if folder.parent in (self.packs, self.packs.resolve()) else str(folder.resolve())

    def pack_id(self, folder):
        key = self.pack_key(folder)
        if os.name == "nt":
            key = key.casefold()
        return int(hashlib.sha256(key.encode("utf-8")).hexdigest()[:6], 16) or 1

    def available_packs(self):
        try:
            names = [] if linked(self.packs) else os.listdir(self.packs)
            folders = [self.packs / name for name in sorted(names, key=str.casefold)]
        except OSError:
            folders = []
        manual = self.absolute_path(self.state().get("pack"))
        if manual and manual not in folders:
            folders.append(manual)
        result = {}
        for folder in folders:
            try:
                if re.search(r"[\t\r\n]", str(folder)) or linked(folder) or not folder.is_dir():
                    continue
                content = pack_content(folder)
                if content:
                    str(content[0]).encode("utf-8")
                    result[folder] = content
            except (OSError, ValueError, RuntimeError):
                continue
        return result

    def preferences(self, packs=None):
        state = self.state()
        export = state.get("export") is True
        settings = self.graphics.settings()
        try:
            if not int(float(settings.get("custom_textures", 1))):
                return None, export
            if "texture_pack" not in settings:
                folder = self.absolute_path(state.get("pack"))
                if folder:
                    self.graphics.save_texture_pack(self.pack_id(folder))
                return folder, export
            selected = int(float(settings["texture_pack"]))
        except (ValueError, OverflowError):
            return None, export
        if not selected:
            return None, export
        if packs is None:
            packs = self.available_packs()
        return next((folder for folder in packs if self.pack_id(folder) == selected), None), export

    @staticmethod
    def dimensions(path):
        try:
            size = path.stat().st_size
            if not 33 <= size <= MAX_IMAGE_BYTES or not path.is_file():
                return None
            dds = path.suffix.lower() == ".dds"
            with path.open("rb") as stream:
                header = stream.read(148 if dds else 24)
        except OSError:
            return None
        if dds:
            return dds_dimensions(header, size)
        if len(header) != 24 or not header.startswith(PNG_HEADER):
            return None
        width, height = struct.unpack(">II", header[16:])
        return (width, height) if 0 < width <= MAX_DIMENSION and 0 < height <= MAX_DIMENSION else None

    def map_path(self, cache):
        digest = cache.get("map") if isinstance(cache, dict) else None
        return self.maps / f"{digest}.tsv" if isinstance(digest, str) and re.fullmatch(r"[0-9a-f]{64}", digest) else None

    def prepare_pack(self, folder, pcsx2_dumps=None):
        content = pack_content(folder)
        # Manual native packs still require the folder that holds the images.
        if not content or (content[1] == "native" and content[0] != folder and folder.parent != self.packs):
            raise ValueError(tr("Nenhum PNG ou DDS com nome de textura do port ou do PCSX2 foi encontrado."))
        root, kind = content
        if kind == "manifest":
            matches, report, alpha = prepare_manifest(root, self.dimensions)
            return self.write_map(folder, matches, report, "manifest", alpha=alpha)
        if pcsx2_dumps is not None:
            cached = self.active_cache(self.state(), folder)
            path = self.map_path(cached)
            if not path or not path.is_file():
                cached = None
            matches, report, key, dumps = prepare_pcsx2(folder, self.exports, Path(pcsx2_dumps).resolve(),
                                                       self.dimensions, cached)
            if matches is None:
                return cached
            return self.write_map(folder, matches, report, "pcsx2", key=key, dumps=str(dumps))
        if kind == "native":
            for path in root.iterdir():
                if TEXTURE_NAME.fullmatch(path.name) and self.dimensions(path):
                    break
            else:
                raise ValueError(tr("A pasta contém nomes de textura no formato esperado, mas nenhum PNG ou DDS válido nos formatos BC1, BC2, BC3 ou BC7."))

    def set_pack(self, folder, *, pcsx2_dumps=None):
        if folder is None:
            return self.graphics.save_texture_pack(None)
        folder = Path(folder).resolve(strict=True)
        if not folder.is_dir() or re.search(r"[\t\r\n]", str(folder)):
            raise ValueError(tr("Selecione a pasta que contém os arquivos de textura."))
        self.select_pack(folder, self.prepare_pack(folder, pcsx2_dumps))

    def select_pack(self, folder, cache):
        state = self.state()
        if folder.parent != self.packs.resolve():
            state["pack"] = str(folder)
        if cache:
            cache["folder"] = str(folder)
            if not isinstance(state.get("prepared"), dict):
                state["prepared"] = {}
            state["prepared"][self.pack_key(folder)] = cache
        self.save(state)
        self.graphics.save_texture_pack(self.pack_id(folder))

    def write_map(self, folder, matches, report, kind, **metadata):
        if not report["matched"]:
            raise ValueError(tr("Nenhuma textura foi adaptada. {report}").format(report=report_text(report)))
        payload = encode_map(matches).encode("utf-8")
        digest = self.store_map(payload).stem
        return {"folder": str(folder), "map": digest, "format": kind, "report": report, **metadata}

    def store_map(self, payload):
        path = self.maps / f"{hashlib.sha256(payload).hexdigest()}.tsv"
        self.maps.mkdir(parents=True, exist_ok=True)
        pending = None
        try:
            with tempfile.NamedTemporaryFile(dir=self.maps, delete=False) as stream:
                pending = Path(stream.name)
                stream.write(payload)
            pending.replace(path)
        finally:
            if pending is not None:
                pending.unlink(missing_ok=True)
        return path

    def active_cache(self, state, folder):
        if folder is None:
            return None
        prepared = state.get("prepared")
        cache = prepared.get(self.pack_key(folder)) if isinstance(prepared, dict) else None
        if isinstance(cache, dict):
            return cache
        # Older launchers kept only the last imported map.
        cache = state.get("cache")
        if state.get("mapped") and isinstance(cache, dict) and cache.get("folder") == str(folder):
            return cache
        return None

    def exportable_map(self, state, folder):
        cache = self.active_cache(state, folder)
        if cache and cache.get("format") == "pcsx2":
            path = self.map_path(cache)
            if path is not None and path.is_file():
                return path
        return None

    def export_map(self, destination):
        state = self.state()
        path = self.exportable_map(state, self.preferences()[0])
        invalid = tr("O mapa do PCSX2 está indisponível. Importe o pacote novamente.")
        if path is None:
            raise ValueError(invalid)
        with path.open("rb") as stream:
            payload = stream.read(MAX_MAP_BYTES + 1)
        header = MAP_HEADER.encode("utf-8")
        if (len(payload) > MAX_MAP_BYTES or not payload.startswith(header)
                or hashlib.sha256(payload).hexdigest() != path.stem):
            raise ValueError(invalid)
        textures = {}
        for line in payload[len(header):].decode("utf-8").split("\n")[:-1]:
            native_id, relative = line.split("\t", 1)
            textures.setdefault(native_id, []).append(relative)
        document = dict(version=2, serial="SCUS-97472", alpha="gs", textures=textures)
        encoded = json.dumps(document, ensure_ascii=False, indent=2) + "\n"
        if len(encoded.replace("\n", linesep).encode("utf-8")) > MAX_MAP_BYTES:
            raise ValueError(tr("O manifesto de texturas é grande demais."))
        from model import atomic_text
        atomic_text(Path(destination), encoded)

    def set_export(self, enabled):
        state = self.state()
        if enabled:
            self.exports.mkdir(parents=True, exist_ok=True)
        state["export"] = bool(enabled)
        self.save(state)

    def save(self, state):
        from model import atomic_json
        atomic_json(self.config, state)

    def environment(self, selection=None, *, supported=True, packs=None):
        from model import atomic_text
        environment = dict(SOTC_TEXTURE_MOD_DIR="", SOTC_TEXTURE_MOD_MAP="", SOTC_TEXTURE_MOD_ALPHA="",
                           SOTC_TEXTURE_EXPORT_DIR="", SOTC_TEXTURE_PACKS="", SOTC_TEXTURE_CACHE_DIR="")
        if not supported:
            return environment
        if packs is None:
            packs = self.available_packs()
        _, export = self.preferences(packs) if selection is None else selection
        if export:
            self.exports.mkdir(parents=True, exist_ok=True)
            environment["SOTC_TEXTURE_EXPORT_DIR"] = str(self.exports)
        state = self.state()
        rows = ["id\tname\tfolder\tmap\talpha\n"]
        for folder, (root, kind) in packs.items():
            cache = self.active_cache(state, folder)
            if kind == "manifest":
                path = self.map_path(cache)
                if not path or cache.get("format") != "manifest" or not path.is_file():
                    continue
                alpha = "gs" if cache.get("alpha") == "gs" else ""
            else:
                # Textures paired by an earlier launcher stay; the game finds the others by their names.
                path = self.paired_map(cache, folder, root) if kind == "pcsx2" else None
                alpha = "gs+names" if path else ""
            if re.search(r"[\t\r\n]", str(root)) or (path and re.search(r"[\t\r\n]", str(path))):
                continue
            name = re.sub(r"[\t\r\n]", " ", folder.name)
            rows.append(f"{self.pack_id(folder)}\t{name}\t{root}\t{path or ''}\t{alpha}\n")
        listing = self.packs.parent / "packs.tsv"
        atomic_text(listing, "".join(rows))
        environment.update(SOTC_TEXTURE_PACKS=str(listing), SOTC_TEXTURE_CACHE_DIR=str(self.cache))
        return environment

    def paired_map(self, cache, folder, root):
        """The pairing map of an earlier launcher, relative to the folder the game reads names from."""
        path = self.map_path(cache) if cache and cache.get("format") == "pcsx2" else None
        if not path or not path.is_file():
            return None
        if root == folder:
            return path
        prefix = root.relative_to(folder).as_posix() + "/"
        header, *lines = path.read_text(encoding="utf-8").split("\n")[:-1]
        matches = {}
        for line in lines:
            native_id, relative = line.split("\t", 1)
            if relative.startswith(prefix):
                matches.setdefault(native_id, []).append(relative.removeprefix(prefix))
        return self.store_map(encode_map(matches).encode("utf-8"))

    def cache_files(self):
        if not linked(self.cache) and self.cache.is_dir():
            with os.scandir(self.cache) as entries:
                for entry in entries:
                    if CACHE_NAME.fullmatch(entry.name) and entry.is_file(follow_symlinks=False):
                        yield entry

    def clear_cache(self):
        for entry in self.cache_files():
            Path(entry.path).unlink(missing_ok=True)

    def install_zip(self, source):
        from model import publish_profile
        name = Path(source).stem
        invalid = tr("O ZIP contém uma entrada inválida, criptografada ou um link.")
        if not safe_relative(name) or linked(self.packs) or name.casefold() == "dumps":
            raise ValueError(invalid)
        self.packs.mkdir(parents=True, exist_ok=True)
        target = self.packs / name
        if not usa_folder(target):
            raise ValueError(tr("Este pacote identifica outra edição do jogo. O importador aceita a edição USA (SCUS-97472)."))
        if target.exists():
            raise ValueError(tr("Já existe uma pasta com o nome deste pacote."))
        try:
            with zipfile.ZipFile(source) as archive:
                entries = []
                for entry in archive.infolist():
                    relative = entry.orig_filename.replace("\\", "/").removesuffix("/")
                    mode = stat.S_IFMT(entry.external_attr >> 16)
                    if (not safe_relative(relative) or entry.flag_bits & 1 or entry.external_attr & 0x400
                            or mode not in (0, stat.S_IFREG, stat.S_IFDIR)
                            or (os.name == "nt" and any(os.path.isreserved(part) for part in Path(relative).parts))):
                        raise ValueError(invalid)
                    path = Path(relative)
                    if not entry.is_dir() and (path.suffix.lower() in (".png", ".dds", ".txt") or path.name == "texture-map.json"):
                        entries.append((entry, path))
                if sum(entry.file_size for entry, _ in entries) > shutil.disk_usage(self.packs).free:
                    raise ValueError(tr("Espaço insuficiente para instalar o pacote."))
                with tempfile.TemporaryDirectory(dir=self.packs.parent) as temporary:
                    folder = Path(temporary)
                    for entry, relative in entries:
                        path = folder / relative
                        path.parent.mkdir(parents=True, exist_ok=True)
                        with archive.open(entry) as stream, path.open("xb") as output:
                            shutil.copyfileobj(stream, output)
                    cache = self.prepare_pack(folder)
                    publish_profile(folder, target)
        except (zipfile.BadZipFile, EOFError, zlib.error) as error:
            raise ValueError(tr("O arquivo ZIP é inválido.")) from error
        self.select_pack(target.resolve(), cache)
