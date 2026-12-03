#!/bin/sh
# Install EasyPSP (PSP emulator, PPSSPP + Vulkan) on BananaOS: put this file into the Apps folder
# (/data/store/tiles, or "store\tiles" on the banana share) and start it from Apps. Needs Wi-Fi.
# It downloads the latest release from https://github.com/artmanul7/easypsp, checks its SHA-256 and that the
# GPU module fits this kernel, installs to /data/banana/easypsp and adds the "EasyPSP" tile. Then it removes itself.
# Your games go to /data/roms/psp (.iso .cso .chd).
R=/data/banana/easypsp
W=$R/downloads
mkdir -p "$W"
exec > "$W/install.log" 2>&1
python3 - "$0" <<'PYEOF'
import ctypes as c, hashlib, json, os, select, shutil, struct, subprocess, sys, tarfile, threading, time, urllib.request
from pathlib import Path
import re
SELF = Path(sys.argv[1]); R = Path('/data/banana/easypsp'); W = R / 'downloads'
UA = {'User-Agent': 'EasyPSP-installer'}
class Color(c.Structure):
    _fields_ = [(name, c.c_uint8) for name in ('r', 'g', 'b', 'a')]


class Rect(c.Structure):
    _fields_ = [(name, c.c_int) for name in ('x', 'y', 'w', 'h')]


class DisplayMode(c.Structure):
    _fields_ = [('format', c.c_uint32), ('w', c.c_int), ('h', c.c_int),
                ('refresh_rate', c.c_int), ('driverdata', c.c_void_p)]


def bind(lib, name, result, *args):
    method = getattr(lib, name)
    method.restype = result
    method.argtypes = args
    return method


class Screen:
    def __init__(self):
        os.environ.update(SDL_VIDEODRIVER='dummy', SDL_BANANA_PANELS='side')
        sdl = c.CDLL('libSDL2-2.0.so.0')
        ttf = c.CDLL('libSDL2_ttf-2.0.so.0')
        ptr, integer = c.c_void_p, c.c_int
        self.quit = bind(sdl, 'SDL_Quit', None)
        self.quit_ttf = bind(ttf, 'TTF_Quit', None)
        if bind(sdl, 'SDL_Init', integer, c.c_uint32)(0x20):
            raise RuntimeError('SDL video initialization failed')
        if bind(ttf, 'TTF_Init', integer)():
            self.quit()
            raise RuntimeError('SDL font initialization failed')
        try:
            mode = DisplayMode()
            desktop_mode = bind(sdl, 'SDL_GetDesktopDisplayMode', integer, integer, c.POINTER(DisplayMode))
            if desktop_mode(0, c.byref(mode)) or mode.w <= 0 or mode.h <= 0:
                raise RuntimeError('Could not read the display size')
            print(f'Installer display: {mode.w}x{mode.h}', flush=True)
            self.panel_width = mode.w // 2 if mode.w >= mode.h * 2 else mode.w
            self.offsets = (0, self.panel_width) if self.panel_width < mode.w else (0,)
            self.scale = min(self.panel_width / 1024, mode.h / 768)
            create_window = bind(sdl, 'SDL_CreateWindow', ptr, c.c_char_p, integer, integer, integer, integer, c.c_uint32)
            window = create_window(b'EasyPSP Test Installer', 0, 0, mode.w, mode.h, 1)
            create_renderer = bind(sdl, 'SDL_CreateRenderer', ptr, ptr, integer, c.c_uint32)
            self.renderer = (create_renderer(window, -1, 1) or create_renderer(window, -1, 0)) if window else None
            open_font = bind(ttf, 'TTF_OpenFont', ptr, c.c_char_p, integer)
            font_path = b'/usr/share/banana/banana/fonts/Inter-Regular.ttf'
            self.title_font = open_font(font_path, self.px(40))
            self.font = open_font(font_path, self.px(27))
            if not (self.renderer and self.title_font and self.font):
                raise RuntimeError('Could not open the installer screen or fonts')
        except Exception:
            self.close()
            raise

        self.color = bind(sdl, 'SDL_SetRenderDrawColor', integer, ptr, c.c_uint8, c.c_uint8, c.c_uint8, c.c_uint8)
        self.clear = bind(sdl, 'SDL_RenderClear', integer, ptr)
        self.present = bind(sdl, 'SDL_RenderPresent', None, ptr)
        self.fill = bind(sdl, 'SDL_RenderFillRect', integer, ptr, c.POINTER(Rect))
        self.poll = bind(sdl, 'SDL_PollEvent', integer, ptr)
        self.render_text = bind(ttf, 'TTF_RenderUTF8_Blended', ptr, ptr, c.c_char_p, Color)
        self.make_texture = bind(sdl, 'SDL_CreateTextureFromSurface', ptr, ptr, ptr)
        self.free_surface = bind(sdl, 'SDL_FreeSurface', None, ptr)
        self.free_texture = bind(sdl, 'SDL_DestroyTexture', None, ptr)
        self.query = bind(sdl, 'SDL_QueryTexture', integer, ptr, ptr, ptr, c.POINTER(integer), c.POINTER(integer))
        self.copy = bind(sdl, 'SDL_RenderCopy', integer, ptr, ptr, ptr, c.POINTER(Rect))

    def px(self, units):
        return round(units * self.scale)

    def text(self, font, line, x, y, color):
        surface = self.render_text(font, line.encode(), Color(*color, 255))
        if not surface:
            return
        texture = self.make_texture(self.renderer, surface)
        self.free_surface(surface)
        if not texture:
            return
        width, height = c.c_int(), c.c_int()
        if not self.query(texture, None, None, c.byref(width), c.byref(height)) and width.value:
            fit = min(1.0, self.px(920) / width.value)
            dest = Rect(x, self.px(y), round(width.value * fit), round(height.value * fit))
            self.copy(self.renderer, texture, None, c.byref(dest))
        self.free_texture(texture)

    def draw(self, title, lines, progress=None, footer=''):
        self.color(self.renderer, 14, 22, 35, 255)
        self.clear(self.renderer)
        for offset in self.offsets:
            x = offset + self.px(48)
            self.text(self.title_font, title, x, 60, (90, 200, 90))
            for index, line in enumerate(lines):
                self.text(self.font, line, x, 160 + index * 44, (230, 235, 243))
            if progress is not None:
                self.color(self.renderer, 40, 55, 75, 255)
                self.fill(self.renderer, c.byref(Rect(x, self.px(420), self.px(900), self.px(26))))
                self.color(self.renderer, 90, 200, 90, 255)
                if progress >= 0:
                    left, width = 0, 900 * min(progress, 1)
                else:
                    left, width = int(time.monotonic() * 240) % 760, 140
                self.fill(self.renderer, c.byref(Rect(x + self.px(left), self.px(420), self.px(width), self.px(26))))
            if footer:
                self.text(self.font, footer, x, 700, (150, 170, 190))
        self.present(self.renderer)
        event = c.create_string_buffer(64)
        while self.poll(event):
            pass

    def close(self):
        self.quit_ttf()
        self.quit()


def wait_button():
    try:
        fd = os.open('/dev/input/js0', os.O_RDONLY | os.O_NONBLOCK)
    except OSError:
        time.sleep(8)
        return
    try:
        while select.select([fd], [], [], 0)[0] and os.read(fd, 4096):
            pass
        while select.select([fd], [], [], 120)[0]:
            data = os.read(fd, 4096)
            if not data or any(kind == 1 and value == 1 for _, value, kind, _ in struct.iter_unpack('<IhBB', data)):
                break
    finally:
        os.close(fd)


try: scr = Screen()
except Exception as exc: print('screen:', exc); scr = None
state = {'title': 'Installing EasyPSP', 'lines': ['Connecting to GitHub...'], 'progress': -1.0, 'done': False, 'error': None}


def show():
    if scr: scr.draw(state['title'], state['lines'], state['progress'])


def work():
    try:
        rel = json.loads(urllib.request.urlopen(urllib.request.Request(
            'https://api.github.com/repos/artmanul7/easypsp/releases/latest', headers=UA), timeout=20).read())
        tag = rel['tag_name'].removeprefix('v')
        if not re.fullmatch(r'\d+\.\d+\.\d+', tag):
            raise RuntimeError('Unexpected stable EasyPSP version: ' + tag)
        assets = {a['name']: (a['browser_download_url'], a.get('size', 0)) for a in rel['assets']}
        name = f'easypsp-{tag}-bananaos-aarch64.tar.gz'
        if name not in assets or name + '.sha256' not in assets:
            raise RuntimeError('Release ' + tag + ' is missing the EasyPSP package or checksum.')
        state['title'] = 'Installing EasyPSP ' + tag
        url, size = assets[name]
        with urllib.request.urlopen(urllib.request.Request(url, headers=UA), timeout=60) as r, open(W / name, 'wb') as f:
            size = int(r.headers.get('Content-Length') or size or 0); done = 0
            while True:
                chunk = r.read(256 * 1024)
                if not chunk: break
                f.write(chunk); done += len(chunk)
                state['progress'] = done / size if size else -1.0
                state['lines'] = ['Downloading...', '%.1f of %.1f MB' % (done / 1048576, size / 1048576),
                                  'Please wait, do not turn the handheld off.']
        state['progress'] = -1.0; state['lines'] = ['Checking the download (SHA-256)...']
        want = urllib.request.urlopen(urllib.request.Request(assets[name + '.sha256'][0], headers=UA), timeout=20).read().decode().split()[0]
        h = hashlib.sha256()
        with open(W / name, 'rb') as f:
            for b in iter(lambda: f.read(1 << 20), b''): h.update(b)
        if h.hexdigest() != want: raise RuntimeError('Download is damaged (SHA-256 mismatch). Start the installer again.')
        state['lines'] = ['Unpacking...']
        shutil.rmtree(W / 'pkg', ignore_errors=True)
        with tarfile.open(W / name) as t: t.extractall(W / 'pkg', filter='data')
        state['lines'] = ['Checking this system and installing...']
        tool = W / 'pkg' / 'runtime' / tag / 'easypsp_update.py'
        out = subprocess.run([sys.executable, str(tool), '--setup', str(W / 'pkg')], capture_output=True, text=True,
                             env={**os.environ, 'EASYPSP_ROOT': str(R)})
        print(out.stdout, out.stderr, flush=True)
        last = [l for l in out.stdout.splitlines() if l.startswith('RESULT ')]
        if out.returncode or not last or not last[-1].startswith('RESULT installed'):
            raise RuntimeError(last[-1][7:].split(' ', 2)[-1] if last else 'installation failed')
        state['title'] = 'EasyPSP ' + tag + ' installed'
        state['lines'] = ['Start it from Apps: "EasyPSP".', 'Games: /data/roms/psp',
                          'Updates: Settings > System > EasyPSP']
    except Exception as exc:
        print('ERROR', exc, flush=True)
        state['error'] = str(exc); state['title'] = 'EasyPSP: could not install'
        state['lines'] = [str(exc)[i:i + 60] for i in range(0, min(len(str(exc)), 240), 60)] + \
                         ['Details: /data/banana/easypsp/downloads/install.log']
    state['progress'] = None; state['done'] = True


th = threading.Thread(target=work, daemon=True); th.start()
while not state['done']:
    show(); time.sleep(.1)
if scr:
    scr.draw(state['title'], state['lines'], None, 'Press any button to return to Apps')
    try:
        wait_button()
    finally:
        scr.close()
if state['error'] is None:
    shutil.rmtree(W, ignore_errors=True)
    SELF.unlink(missing_ok=True)        # the installer is not needed any more
else:
    sys.exit(1)
PYEOF
