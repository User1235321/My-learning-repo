import argparse
from datetime import datetime
from pathlib import Path
import subprocess
import sys
import tempfile
import time

TEST_KEYS = ('a', 's', 'd', 'f', 'g')
KEY_COUNT = 5


def timestamp():
    return datetime.now().strftime('%d.%m.%Y %H:%M:%S.%f')[:-3]


class EventLog:
    def __init__(self, keys=(), path=None):
        self.keys = set(keys)
        self.automatic = not keys
        directory = Path(sys.executable if getattr(sys, 'frozen', False) else __file__).resolve().parent
        self.path = directory / 'log.txt' if path is None else Path(path)
        self.pressed = set()
        self.file = self.path.open('a', encoding='utf-8-sig')
        self.write(f'Program start at {timestamp()}')

    def write(self, text):
        self.file.write(text + '\n')
        self.file.flush()

    def down(self, key):
        if self.automatic and key not in self.keys and len(self.keys) < KEY_COUNT:
            self.keys.add(key)
        if key in self.keys and key not in self.pressed:
            self.pressed.add(key)
            self.write(f"{timestamp()} down '{key}'")
            return True
        return False

    def release(self, key):
        if key in self.pressed:
            self.pressed.remove(key)
            self.write(f"{timestamp()} release '{key}'")
            return True
        return False

    def stop(self):
        self.pressed.clear()
        self.write(f'Program stop at {timestamp()}')
        self.file.close()


def test(keys):
    events = EventLog(keys, Path(tempfile.mkdtemp()) / 'log.txt')
    sample = keys or TEST_KEYS
    for key in sample:
        events.down(key)
        events.down(key)
        time.sleep(0.01)
        events.release(key)
        events.release(key)
    other = next(key for key in ('x', 'y', 'z', '1', '2', '3') if key not in sample)
    events.down(other)
    events.release(other)
    events.stop()
    lines = events.path.read_text(encoding='utf-8-sig').splitlines()
    expected = [f"{action} '{key}'" for key in sample for action in ('down', 'release')]
    actual = [line.split(' ', 2)[2] for line in lines[1:-1]]
    if actual != expected or not lines[0].startswith('Program start at ') or not lines[-1].startswith('Program stop at '):
        raise RuntimeError('Event log mismatch')
    print(events.path)


def run(keys):
    import tkinter as tk

    root = tk.Tk()
    root.title('ЛР3 — регистрация тестовых клавиш')
    events = EventLog(keys)
    tk.Label(root, text='Нажмите на поле для ввода тестовых клавиш.').pack(padx=20, pady=12)
    description = tk.StringVar(value='Выбранные клавиши: ' + ', '.join(keys) if keys else 'Ожидание пяти различных тестовых клавиш')
    tk.Label(root, textvariable=description).pack(padx=10, pady=5)
    status = tk.StringVar(value='Нажмите тестовую клавишу')
    tk.Label(root, textvariable=status).pack(pady=5)
    tk.Label(root, text=str(events.path)).pack(padx=10, pady=5)

    field = tk.Label(root, text='Поле тестового ввода', relief='sunken', takefocus=True,
                     highlightthickness=2, highlightcolor='blue', padx=40, pady=20)
    field.pack(padx=20, pady=10)
    active = {}
    received = set()
    process = None
    output = None
    variant = tk.StringVar(value='1')

    def down(event):
        symbol = event.keysym.lower()
        if symbol == 'space':
            key = 'space'
        elif event.char.isprintable():
            key = event.char.lower()
        else:
            key = {'return': 'enter', 'escape': 'esc', 'kp_enter': 'enter'}.get(symbol, symbol)
            if not key or key in ('?', '??', 'nosymbol'):
                key = f'keycode_{event.keycode}'
        if event.keycode not in active and events.down(key):
            active[event.keycode] = key
            description.set('Выбранные клавиши: ' + ', '.join(sorted(events.keys)))
            status.set(f'Нажата: {key}')
        return 'break'

    def release(event):
        key = active.pop(event.keycode, None)
        if key is not None and events.release(key):
            if process is not None:
                received.add(key)
            status.set(f'Отпущена: {key}')
        return 'break'

    def stop_kd():
        nonlocal process, output
        if process is None:
            return
        if process.poll() is None:
            try:
                subprocess.run(['taskkill', '/PID', str(process.pid), '/T', '/F'],
                               stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL,
                               creationflags=subprocess.CREATE_NO_WINDOW, timeout=5)
            except (OSError, subprocess.TimeoutExpired):
                pass
            if process.poll() is None:
                process.terminate()
        process = None
        if output is not None:
            output.close()
            output = None
        start_button.configure(state='normal')

    def leave(event):
        active.clear()
        events.pressed.clear()
        if process is not None:
            stop_kd()
            status.set('KD остановлена: поле тестового ввода потеряло фокус')
        else:
            status.set('Ввод приостановлен: выберите поле')

    def poll_kd():
        nonlocal process, output
        if process is None:
            return
        code = process.poll()
        if code is None:
            root.after(100, poll_kd)
            return
        process = None
        output.seek(0)
        details = output.read().decode('utf-8', errors='replace').strip()
        output.close()
        output = None
        start_button.configure(state='normal')
        if code != 0:
            status.set(f'KD: ошибка {code}. {details[-200:]}')
        else:
            status.set(f'KD завершена. Записано клавиш: {len(received)} из {KEY_COUNT}.')

    def launch_kd(number):
        nonlocal process, output
        if field.focus_get() is not field:
            start_button.configure(state='normal')
            status.set('Выберите поле тестового ввода и повторите запуск')
            return
        executable = events.path.parent / 'KD.exe'
        if not executable.is_file():
            start_button.configure(state='normal')
            status.set('Поместите KD.exe рядом с Lab3.exe')
            return
        active.clear()
        events.pressed.clear()
        received.clear()
        if events.automatic:
            events.keys.clear()
            description.set('Ожидание пяти различных тестовых клавиш')
        output = tempfile.TemporaryFile()
        try:
            with tempfile.TemporaryFile() as variant_input:
                variant_input.write(f'{number}\n'.encode('ascii'))
                variant_input.seek(0)
                process = subprocess.Popen([str(executable)], cwd=executable.parent,
                                           stdin=variant_input, stdout=output, stderr=subprocess.STDOUT,
                                           creationflags=subprocess.CREATE_NO_WINDOW)
        except OSError as error:
            output.close()
            output = None
            start_button.configure(state='normal')
            status.set(f'Не удалось запустить KD: {error}')
            return
        status.set(f'KD запущена, вариант {number}. Не переключайте окно.')
        root.after(100, poll_kd)

    def start_kd():
        try:
            number = int(variant.get())
        except ValueError:
            number = 0
        if not 1 <= number <= 20:
            status.set('Введите номер варианта от 1 до 20')
            return
        start_button.configure(state='disabled')
        field.focus_set()
        root.after_idle(lambda: launch_kd(number))

    def close():
        stop_kd()
        root.destroy()

    field.bind('<Button-1>', lambda event: field.focus_set())
    field.bind('<FocusIn>', lambda event: status.set('Нажмите тестовую клавишу'))
    field.bind('<FocusOut>', leave)
    field.bind('<KeyPress>', down)
    field.bind('<KeyRelease>', release)

    if sys.platform == 'win32':
        controls = tk.Frame(root)
        controls.pack(pady=5)
        tk.Label(controls, text='Вариант KD:').pack(side='left')
        tk.Spinbox(controls, from_=1, to=20, textvariable=variant, width=4).pack(side='left', padx=5)
        start_button = tk.Button(controls, text='Запустить KD.exe', command=start_kd)
        start_button.pack(side='left')

    root.protocol('WM_DELETE_WINDOW', close)
    tk.Button(root, text='Остановить', command=close).pack(pady=10)
    field.focus_set()
    try:
        root.mainloop()
    finally:
        events.stop()
        print(events.path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--test', action='store_true')
    parser.add_argument('--keys', nargs=KEY_COUNT, metavar='KEY')
    args = parser.parse_args()
    keys = tuple(key.lower() for key in args.keys) if args.keys else ()
    if keys and (len(set(keys)) != KEY_COUNT or any(not key for key in keys)):
        parser.error('Specify five distinct nonempty keys')
    if args.test:
        test(keys)
    else:
        run(keys)


if __name__ == '__main__':
    main()
