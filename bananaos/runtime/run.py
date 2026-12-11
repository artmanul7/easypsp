"""EasyPSP launcher for BananaOS (RG DS Plus), as EasyCast: Mali kbase + Vulkan only while the emulator runs,
picture on the chosen panel through our own DRM presentation (EASYPSP_DRM=1), the other panel dark.
Layout: /data/banana/easypsp/runtime/<v>/{run.py,PPSSPPSDL,assets,VERSION}, userdata in /data/banana/easypsp/userdata.
Mali/Vulkan/SDL libraries and the kbase module come from runtime/<v>/lib if present, else from the installed EasyCast."""
from pathlib import Path
import datetime
import json
import os
import re
import subprocess
import sys
import threading
import time

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent.parent
USER = ROOT / 'userdata'
INI = USER / 'config/ppsspp/PSP/SYSTEM/ppsspp.ini'
CONTROLS = USER / 'config/ppsspp/PSP/SYSTEM/controls.ini'
RESTART = 75
BL = Path('/sys/class/backlight')

# RG DS Plus (SDL mapping retrogame_joypad): b0 bottom=Cross, b1 right=Circle, b2 top=Triangle, b3 left=Square,
# Select=196, Start=197, L=193, R=192, F (guide)=4. Combos: Select+F exit, Select+Up/Down brightness, F = menu.
def board_ids(compatible=Path('/proc/device-tree/compatible')):
    try:
        return compatible.read_bytes().split(b'\0')
    except OSError:
        return []


BOARD_IDS = board_ids()


def factory_controls():
    # Both BananaOS boards use SDL West (button 4) and North (button 1).
    if b'anbernic,rg-ds' in BOARD_IDS or b'anbernic,rg-ds-plus' in BOARD_IDS:
        return HERE / 'factory-controls-rg-ds.ini'
    return HERE / 'factory-controls.ini'


FACTORY_CONTROLS = factory_controls()

DEFAULT_INI = """[General]
CurrentDirectory = /data/roms/psp
[Graphics]
GraphicsBackend = 3 (VULKAN)
EasypspScreen = 0
EasypspBrightness = 0
"""


def _easycast():
    r = Path('/data/banana/easycast')
    try: return r / 'runtime' / (r / 'current').read_text().strip()
    except OSError: return r / 'runtime/none'


LIB = Path(os.environ.get('EASYPSP_LIB') or (HERE / 'lib' if (HERE / 'lib').exists() else _easycast() / 'lib'))
KO = Path(os.environ.get('EASYPSP_KO') or (HERE / 'mali_kbase.ko' if (HERE / 'mali_kbase.ko').exists() else _easycast() / 'mali_kbase.ko'))


def command(*args):
    return subprocess.run(args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, timeout=15)


def ini_int(name, default=0):
    try: m = re.search(r'(?m)^' + name + r' = (\d+)', INI.read_text(errors='replace'))
    except OSError: m = None
    return int(m[1]) if m else default


def seed(log):
    INI.parent.mkdir(parents=True, exist_ok=True)
    if not INI.exists():
        INI.write_text(DEFAULT_INI); log('seeded ppsspp.ini')
    # Only migrate a pristine Plus factory profile, once per user profile.
    stamp = CONTROLS.with_name('.easypsp-plus-face-buttons-v1')
    if b'anbernic,rg-ds-plus' in BOARD_IDS and not stamp.exists():
        if CONTROLS.is_file() and CONTROLS.read_bytes() == (HERE / 'factory-controls.ini').read_bytes():
            import tempfile
            with tempfile.NamedTemporaryFile(dir=CONTROLS.parent, delete=False) as pending:
                pending.write(FACTORY_CONTROLS.read_bytes())
            Path(pending.name).replace(CONTROLS)
            log('updated stock RG DS Plus Square and Triangle bindings')
        stamp.touch()
    if not CONTROLS.exists():
        CONTROLS.write_bytes(FACTORY_CONTROLS.read_bytes())
        log('wrote EasyPSP controls.ini')


def compact_ui():
    try:
        model = Path('/proc/device-tree/model').read_bytes().decode(errors='replace').strip('\0\r\n ').casefold()
    except OSError:
        model = ''
    if model.endswith('rg ds plus'):
        return False
    if model.endswith('rg ds'):
        return True
    for path in Path('/sys/class/drm').glob('card*-DSI-*/modes'):
        try:
            modes = path.read_text().splitlines()
            if '640x480' in modes and '1024x768' not in modes:
                return True
        except OSError:
            continue
    return False


class Panels:
    """Game panel: screen 0 = top (backlight1), 1 = bottom (backlight0). The other one is dark while we run."""
    def __init__(self, log):
        self.log = log; self.saved = {}; self.stop = threading.Event(); self.thread = None
        for name in ('backlight0', 'backlight1'):
            try: self.saved[name] = ((BL / name / 'brightness').read_text().strip(), (BL / name / 'bl_power').read_text().strip())
            except OSError: pass
        screen = ini_int('EasypspScreen')
        self.game = 'backlight0' if screen == 1 else 'backlight1'
        self.other = 'backlight1' if screen == 1 else 'backlight0'
        pct = ini_int('EasypspBrightness')
        if 5 <= pct <= 100:
            try:
                top = int((BL / self.game / 'max_brightness').read_text())
                (BL / self.game / 'brightness').write_text(str(max(1, top * pct // 100)))
            except (OSError, ValueError) as exc: log('brightness: ' + str(exc))
        # The DRM companion owns the auxiliary backlight once a frame has been bound.
        for panel, power in ((self.other, '4'), (self.game, '0')):
            try: (BL / panel / 'bl_power').write_text(power)
            except OSError as exc: log('panel ' + panel + ': ' + str(exc))
        log('EASYPSP_SCREEN game=' + ('bottom' if screen == 1 else 'top') + ' brightness=' + str(pct) + ' aux=' + self.other)

    def restore(self):
        self.stop.set()
        if self.thread: self.thread.join(timeout=2)
        own = ini_int('EasypspBrightness') > 0   # else keep brightness changes made with F + volume in game
        for name, (bright, power) in self.saved.items():
            try:
                if own: (BL / name / 'brightness').write_text(bright)
                (BL / name / 'bl_power').write_text(power)
            except OSError as exc: self.log('restore ' + name + ': ' + str(exc))
        self.log('EASYPSP_SCREEN restored ' + str(self.saved))


def main():
    logs = USER / 'logs'; logs.mkdir(parents=True, exist_ok=True)
    for p in sorted(logs.glob('run-*.log'))[:-10]:
        try: p.unlink()
        except OSError: pass
    path = logs / ('run-' + datetime.datetime.now().strftime('%Y%m%d-%H%M%S') + '.log')
    out = path.open('a')
    def log(text):
        out.write(str(text) + '\n'); out.flush()
    active = False
    status = 1
    panels = None
    error = None
    new_run = None
    try:
        try: version = (HERE / 'VERSION').read_text().strip()
        except OSError: version = '?'
        log('EasyPSP ' + version + ' ' + datetime.datetime.now().isoformat() + ' runtime ' + str(HERE) + ' lib ' + str(LIB))
        if (HERE / 'compat.py').exists():
            sys.path.insert(0, str(HERE))
            import compat
            log('EASYPSP_COMPAT ' + json.dumps(compat.check(KO), sort_keys=True))   # raises if the GPU module does not fit the kernel
        seed(log)
        updater = HERE / 'easypsp_update.py'
        if updater.exists():   # GitHub release: helper for Settings > System, daily check in the background
            os.environ.update({'EASYPSP_UPDATER': str(updater), 'EASYPSP_ROOT': str(ROOT), 'EASYPSP_VERSION': version})
            try:
                with (USER / 'logs' / 'update-check.log').open('w') as upd:
                    subprocess.Popen([sys.executable, str(updater), '--auto'], stdout=upd, stderr=subprocess.STDOUT,
                                     stdin=subprocess.DEVNULL, start_new_session=True)
            except OSError as exc: log('update check: ' + str(exc))
        r = command('rmmod', 'panfrost'); log(r.stdout.decode(errors='replace'))
        if r.returncode: raise RuntimeError('Could not release Panfrost')
        active = True
        r = command('insmod', str(KO)); log(r.stdout.decode(errors='replace'))
        if r.returncode: raise RuntimeError('Mali module could not start')
        for name, value in [('/sys/class/devfreq/fde60000.gpu/governor', 'performance'),
                            ('/sys/devices/platform/fde60000.gpu/power_policy', 'coarse_demand')]:
            try: Path(name).write_text(value)
            except OSError as exc: log('GPU setting: ' + str(exc))
        (USER / 'home').mkdir(parents=True, exist_ok=True)
        env = dict(os.environ)
        env.update({
            'LD_LIBRARY_PATH': str(LIB),
            'VK_ICD_FILENAMES': str(LIB / 'mali.json'),
            'VK_DRIVER_FILES': str(LIB / 'mali.json'),
            'HOME': str(USER / 'home'),
            'XDG_CONFIG_HOME': str(USER / 'config'),
            'XDG_DATA_HOME': str(USER / 'data'),
            'SDL_VIDEO_DRIVER': 'offscreen',
            'SDL_AUDIO_DRIVER': 'alsa',
            'SDL_GAMECONTROLLERCONFIG': '190000004b4800000111000000010000,RG DS controls,a:b0,b:b1,x:b3,y:b2,back:b8,guide:b10,start:b9,leftshoulder:b4,rightshoulder:b5,lefttrigger:b6,righttrigger:b7,leftstick:b11,rightstick:b12,dpup:b13,dpdown:b14,dpleft:b15,dpright:b16,leftx:a0,lefty:a1,rightx:a2,righty:a3,platform:Linux,',
            'EASYPSP_DRM': '1',
            'EASYPSP_RESTART_CODE': str(RESTART),
        })
        env.pop('SDL_BANANA_PANELS', None)
        env.pop('EASYPSP_COMPACT_UI', None)
        if compact_ui():
            env['EASYPSP_COMPACT_UI'] = '1'
        env['EASYPSP_FACTORY_CONTROLS'] = str(FACTORY_CONTROLS)
        log('EasyPSP menu default: ' + ('-5 (RG DS)' if 'EASYPSP_COMPACT_UI' in env else 'standard'))
        args = [str(HERE / 'PPSSPPSDL'), '--fullscreen'] + sys.argv[1:]
        for _ in range(5):   # PPSSPP asks for a restart (GPU backend, screen) -> fresh process
            panels = Panels(log)
            log('exec ' + ' '.join(args))
            p = subprocess.Popen(args, cwd=str(HERE), env=env, stdout=out, stderr=subprocess.STDOUT)
            status = p.wait()
            log('PPSSPP exit status=' + str(status))
            panels.restore(); panels = None
            if status != RESTART: break
            try: switch_to = (ROOT / 'current').read_text().strip()
            except OSError: switch_to = HERE.name
            if switch_to != HERE.name and (ROOT / 'runtime' / switch_to / 'run.py').exists():
                log('EASYPSP_UPDATE restart into ' + switch_to); new_run = ROOT / 'runtime' / switch_to / 'run.py'; break
            switch_to = None
            args = [str(HERE / 'PPSSPPSDL'), '--fullscreen']
            time.sleep(0.3)
        if status:
            error = 'PPSSPP could not complete launch or restart (code %s).' % status
            log(error)
    except Exception as exc:
        error = str(exc); log('ERROR: ' + error)
    finally:
        if panels: panels.restore()
        try:
            dev = Path('/sys/class/devfreq/fde60000.gpu')
            top = max(int(x) for x in (dev / 'available_frequencies').read_text().split())
            (dev / 'max_freq').write_text(str(top))
        except Exception as exc: log('GPU max_freq restore: ' + str(exc))
        if active:
            for _ in range(10):
                r = command('rmmod', 'mali_kbase')
                if not r.returncode or not Path('/sys/module/mali_kbase').exists(): break
                time.sleep(.25)
            r = command('modprobe', 'panfrost')
            log('Panfrost restore status=' + str(r.returncode))
        out.close()
    if new_run:   # an update was installed from the settings: start the new version
        os.execv(sys.executable, [sys.executable, str(new_run)])
    if error and (HERE / 'ui.py').exists():
        try:
            sys.path.insert(0, str(HERE))
            from ui import message
            message('EasyPSP: could not continue', [error[i:i + 62] for i in range(0, min(len(error), 248), 62)] +
                    ['Details: ' + str(USER / 'logs')])
        except Exception:
            pass
        return 1
    return status


if __name__ == '__main__':
    sys.exit(main())
