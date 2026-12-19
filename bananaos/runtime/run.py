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
SYSTEM_LIGHT = Path('/data/banana/backlight')
DIMMED = Path('/run/banana/dim')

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
    # Migrate only byte-identical old defaults, once. Never re-add deleted hotkeys.
    stamp = CONTROLS.with_name('.easypsp-trigger-defaults-v1')
    if CONTROLS.exists() and stamp.exists():
        return
    factory = FACTORY_CONTROLS.read_bytes()
    old = {factory.partition(b'Fast-forward =')[0]}
    if b'anbernic,rg-ds-plus' in BOARD_IDS:
        # Older Plus profiles had Square and Triangle reversed.
        legacy = (HERE / 'factory-controls.ini').read_bytes()
        old.add(legacy.partition(b'Fast-forward =')[0])
    if not CONTROLS.exists() or CONTROLS.read_bytes() in old:
        import tempfile
        with tempfile.NamedTemporaryFile(dir=CONTROLS.parent, delete=False) as pending:
            pending.write(factory)
        Path(pending.name).replace(CONTROLS)
        log('wrote EasyPSP factory controls with R2 and L2')
    stamp.touch()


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
    """Keep the original levels across display swaps and emulator restarts."""
    def __init__(self, log):
        self.log = log; self.saved = {}; self.stop = threading.Event(); self.thread = None
        for name in ('backlight0', 'backlight1'):
            try: self.saved[name] = ((BL / name / 'brightness').read_text().strip(), (BL / name / 'bl_power').read_text().strip())
            except OSError: pass
        screen = ini_int('EasypspScreen')
        self.game = 'backlight0' if screen == 1 else 'backlight1'
        self.other = 'backlight1' if screen == 1 else 'backlight0'
        # Let the renderer capture both unmodified system levels before applying
        # overrides. This also makes slider cancellation and Reset reversible.
        self.overrides = self.levels()
        pct = self.overrides[self.game]
        # The DRM companion owns the auxiliary backlight once a frame has been bound.
        for panel, power in ((self.other, '4'), (self.game, '0')):
            try: (BL / panel / 'bl_power').write_text(power)
            except OSError as exc: log('panel ' + panel + ': ' + str(exc))
        log('EASYPSP_SCREEN game=' + ('bottom' if screen == 1 else 'top') + ' brightness=' + str(pct) + ' aux=' + self.other)

    @staticmethod
    def levels():
        game = ini_int('EasypspBrightness')
        other = ini_int('EasypspSecondBrightness')
        bottom = ini_int('EasypspScreen') == 1
        return {'backlight1': ini_int('EasypspTopBrightness', other if bottom else game),
                'backlight0': ini_int('EasypspBottomBrightness', game if bottom else other)}

    @staticmethod
    def menu_level(name, fallback):
        # BananaOS stores top and bottom independently in thousandths.
        # Leave active idle dimming to the system daemon.
        if DIMMED.exists():
            return fallback
        try:
            values = [int(x) for x in SYSTEM_LIGHT.read_text().split()]
            index = 1 if name == 'backlight0' and len(values) == 2 else 0
            maximum = int((BL / name / 'max_brightness').read_text())
            if len(values) in (1, 2) and 50 <= values[index] <= 1000 and maximum > 0:
                return str(max(1, maximum * values[index] // 1000))
        except (OSError, ValueError):
            pass
        return fallback

    def restore(self, interrupted=False):
        self.stop.set()
        if self.thread: self.thread.join(timeout=2)
        # bananad may have dimmed the menu at launch, then woken it during
        # play. Never write the dimmed snapshot over a system-controlled level.
        current = self.levels()
        for name, (bright, power) in self.saved.items():
            try:
                if interrupted or self.overrides[name] or current[name]:
                    (BL / name / 'brightness').write_text(self.menu_level(name, bright))
            except OSError as exc:
                self.log('restore brightness ' + name + ': ' + str(exc))
            try:
                (BL / name / 'bl_power').write_text(power)
            except OSError as exc:
                self.log('restore power ' + name + ': ' + str(exc))
        self.log('EASYPSP_SCREEN restored power, brightness overrides only. Entry levels ' + str(self.saved))


def memory_options(env, log):
    # Apply only to PPSSPPSDL, never to BananaOS or the launcher itself.
    # Limit VMA growth only for the 1 GiB Plus. VMA also checks the actual heap.
    env['EASYPSP_VMA_GROWTH'] = '1' if b'anbernic,rg-ds-plus' in BOARD_IDS else '0'
    log('EASYPSP_VMA growth=' + env['EASYPSP_VMA_GROWTH'])
    flags = {}
    for key in ('ISO', 'VK', 'TRIM'):
        name = 'EASYPSP_RAM_' + key
        flags[key] = env[name] = '0' if env.get(name) == '0' else '1'
    if flags['TRIM'] == '1':
        env.setdefault('MALLOC_ARENA_MAX', '2')
        env.setdefault('MALLOC_TRIM_THRESHOLD_', '131072')
        env.setdefault('MALLOC_MMAP_THRESHOLD_', '131072')
    names = ('MALLOC_ARENA_MAX', 'MALLOC_TRIM_THRESHOLD_', 'MALLOC_MMAP_THRESHOLD_')
    log('EASYPSP_RAM iso_guard=%s vk_guard=%s trim=%s arena/trim/mmap=%s' %
        (flags['ISO'], flags['VK'], flags['TRIM'], '/'.join(env.get(k, '-') for k in names)))


def memory_fields(path, wanted):
    fields = {}
    try:
        with path.open() as stream:
            for line in stream:
                name, _, value = line.partition(':')
                if name in wanted:
                    parts = value.split()
                    if len(parts) == 2 and parts[1] == 'kB' and parts[0].isdigit():
                        fields[name] = int(parts[0])
                    if len(fields) == len(wanted):
                        break
    except (OSError, ValueError):
        pass
    return fields


class MemoryStats:
    def __init__(self, pid, proc=Path('/proc')):
        self.system = proc / 'meminfo'
        self.process = proc / str(pid) / 'status'
        self.values = {}
        self.samples = 0

    def sample(self):
        system = memory_fields(self.system, ('MemTotal', 'MemAvailable', 'SwapTotal', 'SwapFree'))
        process = memory_fields(self.process, ('VmRSS', 'VmHWM'))
        for key in ('MemTotal', 'SwapTotal'):
            if key in system:
                self.values[key] = system[key]
        for key in ('MemAvailable', 'SwapFree'):
            if key in system:
                self.values[key] = min(self.values.get(key, system[key]), system[key])
        for kib in process.values():
            self.peak(kib)
        self.samples += 1

    def peak(self, kib):
        if kib > 0:
            self.values['peak'] = max(kib, self.values.get('peak', 0))

    def summary(self):
        keys = ('MemTotal', 'MemAvailable', 'peak', 'SwapTotal', 'SwapFree')
        return ('EASYPSP_MEMORY total_kib=%s min_available_kib=%s peak_rss_kib=%s '
                'swap_kib=%s min_swap_free_kib=%s samples=%d') % (
                    *(self.values.get(k, '?') for k in keys), self.samples)


def wait_memory(p, log, watcher=None):
    # No per-sample disk writes. Keep the low-water mark outside the child even on SIGKILL.
    stats = MemoryStats(p.pid)
    exit_peak = 0
    stop = threading.Event()
    def monitor():
        while not stop.wait(0.25):
            stats.sample()
    stats.sample()
    thread = threading.Thread(target=monitor, daemon=True)
    try:
        thread.start()
    except RuntimeError:
        thread = None
    try:
        if watcher is not None:
            return watcher(p)
        if hasattr(os, 'wait4'):
            try:
                # Sole waiter for this Popen. Linux also records peaks between samples.
                _, status, usage = os.wait4(p.pid, 0)
                p.returncode = os.waitstatus_to_exitcode(status)
                exit_peak = usage.ru_maxrss
                return p.returncode
            except OSError:
                pass
        return p.wait()
    finally:
        stop.set()
        if thread:
            thread.join()
        stats.peak(exit_peak)
        # A killed child can leave a partial line in this shared output stream.
        log('\n' + stats.summary())


# BEGIN PHOTO REPORT
def oom_count():
    try:
        with open('/proc/vmstat') as stream:
            for line in stream:
                if line.startswith('oom_kill '):
                    return int(line.split()[1])
    except (OSError, ValueError, IndexError):
        pass
    return None


def kernel_kills():
    # Read only. Never copy unrelated kernel messages into logs or onto the screen.
    try:
        result = subprocess.run(['dmesg'], stdout=subprocess.PIPE, stderr=subprocess.DEVNULL,
                                timeout=2, env=dict(os.environ, LC_ALL='C'))
        if result.returncode:
            return []
        hits = []
        for line in result.stdout.decode(errors='replace').splitlines():
            match = re.search(r'\[\s*([0-9]+\.[0-9]+)\].*?(?:out of memory|oom-kill).*?'
                              r'killed process (\d+) \(([^)]*)\)', line, re.I)
            if match:
                hits.append((float(match[1]), int(match[2]), match[3]))
        return hits
    except (OSError, subprocess.SubprocessError, ValueError):
        return []


def kill_evidence(pid, since, before):
    # A global counter alone cannot tell us which process was killed.
    after = oom_count()
    if any(t >= since and victim == pid for t, victim, _ in kernel_kills()):
        return 'kernel-oom'
    if before is not None and after is not None and after > before:
        return 'system-oom'
    return 'unknown'


def clean_field(value, limit=44):
    value = ' '.join(str(value).split())
    return value if len(value) <= limit else value[:limit-3] + '...'


def report_data(path):
    # Bound memory use even for very large traces. Show only the last launch.
    with path.open('rb') as f:
        size = f.seek(0, 2)
        f.seek(0)
        data = f.read(8192)
        if size > len(data):
            f.seek(max(len(data), size-65536))
            if f.tell() > len(data):
                f.readline(4096)
                data += b'\n'
            data += f.read(65536)
    info = {}
    events = {}
    def event(tag, rows, priority):
        # Keep the latest occurrence, retaining log order for the final view.
        events.pop(tag, None)
        events[tag] = (priority, rows)
    for raw in data.decode('utf-8', 'replace').splitlines():
        line = raw.strip()
        if line.startswith('EasyPSP ') and ' runtime ' in line:
            info = {'version': clean_field(line.split()[1], 15)}
            events.clear()
        elif line.startswith('EASYPSP_COMPAT '):
            try:
                meta = json.loads(line.split(' ', 1)[1])
                if isinstance(meta, dict):
                    info['os'] = clean_field(meta.get('os_version', '?'), 14)
                    info['model'] = clean_field(meta.get('model', '?'), 25)
            except ValueError:
                pass
        elif line.startswith('exec '):
            info = {k: v for k, v in info.items() if k in ('version','os','model')}
            events.clear()
        elif line.startswith('EASYPSP_MEMORY '):
            match = re.match(r'EASYPSP_MEMORY total_kib=(\d+|\?) min_available_kib=(\d+|\?) peak_rss_kib=(\d+|\?)(?: |$)', line)
            if match:
                info['memory'] = [str(int(k) // 1024) if k != '?' else '?' for k in match.groups()]
        elif line.startswith('PPSSPP exit status='):
            try:
                info['status'] = int(line.partition('=')[2])
                event('exit', [clean_field(line)], 100)
            except ValueError:
                pass
        elif line.startswith('EASYPSP_KILL evidence='):
            info['evidence'] = line.partition('=')[2].partition(' ')[0]
        elif line.startswith('EASYPSP_RAM iso=stream '):
            event('iso', ['ISO cache skipped  |  Reading from storage'], 70)
        elif line.startswith('EASYPSP_RAM shaders=defer '):
            event('preload', ['Vulkan shaders deferred until needed'], 70)
        elif line.startswith('EASYPSP_RAM pipelines='):
            counts = re.match(r'EASYPSP_RAM pipelines=(\d+) total=(\d+) limit=(\d+)', line)
            if counts and int(counts[3]) < int(counts[2]):
                event('preload', ['Vulkan preload limit %s of %s pipelines' % (counts[3], counts[2])], 70)
        elif line.startswith('Panfrost restore status='):
            event('restore', [clean_field(line)], 85)
        elif 'N[Boot]:' in line and ' PPSSPP v' in line:
            for tag in ('game','shader','pipeline'):
                events.pop(tag,None)
            event('core', [clean_field(line,55)], 80)
        elif 'N[Boot]:' in line and ' Booted ' in line:
            head, name = line.split(' Booted ',1)
            name = name.replace('\\','/').rsplit('/',1)[-1]
            stamp = re.match(r'\d+:\d+:\d+',head)
            prefix = stamp[0]+' ' if stamp else ''
            event('game', [prefix+'N[Boot]: Booted',clean_field(name,55)], 98)
        elif 'ShaderCache: Loaded ' in line:
            event('shader', [clean_field(line[line.index('ShaderCache:'):],64)], 40)
        elif 'Creating ' in line and ' pipelines from cache' in line:
            event('pipeline', [clean_field(line[line.index('Creating '):],64)], 45)
        elif line.startswith('EASYPSP_DRM game display '):
            event('display', [clean_field(line,56)], 50)
        elif line.startswith('EASYPSP_DUO panel '):
            event('panel', [clean_field(line,56)], 55)
        elif 'Found working Vulkan API!' in line:
            event('vulkan', [line[line.index('Found working Vulkan API!'):]], 15)
        elif line.startswith('EASYPSP_DUO profile '):
            event('profile', [clean_field(line,56)], 75)
        elif line.startswith('ERROR: ') or re.search(r'VK_ERROR_|SIGSEGV|SIGABRT|\b[EF]\[|[Ff]atal error|[Oo]ut of memory|EASYPSP_(?:DRM|DUO).*?(?:failed|timeout)',line):
            if line.startswith('ERROR: '):
                info['launcher'] = True
            if re.search(r'password|token|authorization|cookie|https?://|username|apikey',line,re.I):
                continue
            msg = re.sub(r'(?:[^\s]+/)*[\w.-]+\.cpp:\d+\s*','',line)
            msg = re.sub(r'/(?:data|home|mnt|media|storage)/.*','[path hidden]',msg)
            msg = clean_field(msg,90)
            if msg:
                event('error-'+msg, [msg[:48]]+([msg[48:]] if len(msg)>48 else []), 95)
                if len(events)>24:
                    del events[next(k for k in events if k.startswith('error-'))]
    info['events'] = events
    return info


def photo_lines(info, filename, fallback=''):
    model = info.get('model','?').replace('Anbernic ','')
    lines = ['EasyPSP %s  |  %s  |  BananaOS %s' %
             (info.get('version','?'),model,info.get('os','?'))]
    if info.get('status') == -9:
        reason = {'kernel-oom':'Kernel confirmed an out-of-memory kill.',
                  'system-oom':'System memory kill. Victim unknown.',
                  'near-oom':'Possible memory kill near this exit.'}.get(info.get('evidence'),'Cause unknown.')
        lines.append('SIGKILL (-9)  |  ' + reason)
    elif info.get('status'):
        lines.append('PPSSPP stopped (code %s)' % info['status'])
    else:
        lines.append(clean_field(fallback or 'Launcher error',54))
    if 'memory' in info:
        lines.append('RAM %s MiB  |  Min available %s  |  Peak RSS %s' % tuple(info['memory']))
    lines.append(clean_field(filename,40))
    events = list(info['events'].values())
    remaining = 12 - len(lines)
    selected = set()
    for i in sorted(range(len(events)),key=lambda i:(events[i][0],i),reverse=True):
        cost = len(events[i][1])
        if cost <= remaining:
            selected.add(i)
            remaining -= cost
    for i in sorted(selected):
        lines.extend(events[i][1])
    return lines
# END PHOTO REPORT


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
            'EASYPSP_COMPACT_REWIND': '1' if b'anbernic,rg-ds-plus' in BOARD_IDS else '0',
            'EASYPSP_RESTART_CODE': str(RESTART),
        })
        env.pop('SDL_BANANA_PANELS', None)
        env.pop('EASYPSP_COMPACT_UI', None)
        if compact_ui():
            env['EASYPSP_COMPACT_UI'] = '1'
        env['EASYPSP_FACTORY_CONTROLS'] = str(FACTORY_CONTROLS)
        memory_options(env, log)
        log('EasyPSP menu default: ' + ('-5 (RG DS)' if 'EASYPSP_COMPACT_UI' in env else 'standard'))
        args = [str(HERE / 'PPSSPPSDL'), '--fullscreen'] + sys.argv[1:]
        for _ in range(5):   # PPSSPP asks for a restart (GPU backend, screen) -> fresh process
            panels = Panels(log)
            log('exec ' + ' '.join(args))
            before_oom = oom_count()
            started = time.monotonic()
            p = subprocess.Popen(args, cwd=str(HERE), env=env, stdout=out, stderr=subprocess.STDOUT)
            status = wait_memory(p, log)
            log('PPSSPP exit status=' + str(status))
            if status == -9:
                evidence = kill_evidence(p.pid, started, before_oom)
                log('EASYPSP_KILL evidence=' + evidence + ' pid=' + str(p.pid))
            panels.restore(status not in (0, RESTART)); panels = None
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
        if panels: panels.restore(True)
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
            lines = [error[i:i+62] for i in range(0, min(len(error),248),62)] + ['Details: ' + str(USER / 'logs')]
            if status and error.startswith('PPSSPP could not complete'):
                try:
                    info = report_data(path)
                    info['status'] = status
                    lines = photo_lines(info, path.name)
                except (OSError, ValueError):
                    pass
            message('EasyPSP: could not continue', lines)
        except Exception:
            pass
        return 1
    return status


if __name__ == '__main__':
    sys.exit(main())
