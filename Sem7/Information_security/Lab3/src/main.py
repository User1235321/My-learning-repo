import argparse
from datetime import datetime
from pathlib import Path
import tempfile
import time

KEYS = ('a', 's', 'd', 'f', 'g')


def timestamp():
    return datetime.now().strftime('%d.%m.%Y %H:%M:%S.%f')[:-3]


class EventLog:
    def __init__(self):
        stamp = datetime.now().strftime('%Y%m%d-%H%M%S-')
        self.path = Path(tempfile.mkdtemp(prefix=stamp)) / 'log.txt'
        self.pressed = set()
        self.file = self.path.open('x', encoding='utf-8')
        self.write(f'Program start at {timestamp()}')

    def write(self, text):
        self.file.write(text + '\n')
        self.file.flush()

    def down(self, key):
        if key in KEYS and key not in self.pressed:
            self.pressed.add(key)
            self.write(f"{timestamp()} down '{key}'")

    def release(self, key):
        if key in self.pressed:
            self.pressed.remove(key)
            self.write(f"{timestamp()} release '{key}'")

    def stop(self):
        self.pressed.clear()
        self.write(f'Program stop at {timestamp()}')
        self.file.close()


def test():
    events = EventLog()
    for key in KEYS:
        events.down(key)
        events.down(key)
        time.sleep(0.01)
        events.release(key)
        events.release(key)
    events.down('x')
    events.release('x')
    events.stop()
    lines = events.path.read_text(encoding='utf-8').splitlines()
    expected = [f"{action} '{key}'" for key in KEYS for action in ('down', 'release')]
    actual = [line.split(' ', 2)[2] for line in lines[1:-1]]
    if actual != expected or not lines[0].startswith('Program start at ') or not lines[-1].startswith('Program stop at '):
        raise RuntimeError('Event log mismatch')
    print(events.path)


def run():
    import tkinter as tk

    root = tk.Tk()
    root.title('ЛР3 — регистрация тестовых клавиш')
    events = EventLog()
    tk.Label(root, text='События фиксируются только в этом окне.\nТестовые клавиши: A, S, D, F, G.').pack(padx=20, pady=12)
    status = tk.StringVar(value='Нажмите тестовую клавишу')
    tk.Label(root, textvariable=status).pack(pady=5)
    tk.Label(root, text=str(events.path)).pack(padx=10, pady=5)

    def down(event):
        events.down(event.keysym.lower())
        status.set(f'Нажата: {event.keysym.upper()}')

    def release(event):
        events.release(event.keysym.lower())
        status.set(f'Отпущена: {event.keysym.upper()}')

    for key in KEYS:
        for symbol in (key, key.upper()):
            root.bind(f'<KeyPress-{symbol}>', down)
            root.bind(f'<KeyRelease-{symbol}>', release)

    root.protocol('WM_DELETE_WINDOW', root.destroy)
    tk.Button(root, text='Остановить', command=root.destroy).pack(pady=10)
    root.focus_set()
    try:
        root.mainloop()
    finally:
        events.stop()
        print(events.path)


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--test', action='store_true')
    args = parser.parse_args()
    if args.test:
        test()
    else:
        run()


if __name__ == '__main__':
    main()
