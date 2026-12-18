import argparse
import hashlib
from pathlib import Path
import shutil
import tempfile

NAMES = tuple(f'{i}.txt' for i in range(1, 11))


def digest(path):
    if path.is_symlink() or not path.is_file():
        raise ValueError(f'Expected a regular file: {path}')
    with path.open('rb') as file:
        return hashlib.file_digest(file, 'sha256').hexdigest()


def signatures(path):
    values = {line.strip().lower() for line in path.read_text().splitlines() if line.strip()}
    if not values or any(len(value) != 64 or any(c not in '0123456789abcdef' for c in value) for value in values):
        raise ValueError('Invalid signature list')
    return values


def snapshot(work):
    return {name: digest(work / name) for name in NAMES}


def write_section(file, title, values):
    file.write(title + '\n')
    for name, value in values.items():
        file.write(f'{name} - {value}\n')
    file.write('\n')


def run(manual):
    source = Path(__file__).resolve().parent / 'fixtures'
    work = Path(tempfile.mkdtemp(prefix='zi-lab5-'))
    for name in (*NAMES, 'VirusHashList.txt'):
        shutil.copyfile(source / name, work / name)

    original = snapshot(work)
    with (work / 'HashList.txt').open('x') as file:
        write_section(file, 'Origin hash:', original)

    known = signatures(work / 'VirusHashList.txt')
    if manual:
        print(f'Каталог тестовых копий: {work}', flush=True)
        input('После завершения работы проверенной тестовой утилиты в изолированном каталоге нажмите Enter: ')
    else:
        test_signature = original['2.txt']
        with (work / 'VirusHashList.txt').open('a') as file:
            file.write('\n' + test_signature + '\n')
        known.add(test_signature)
        shutil.copyfile(work / '2.txt', work / '1.txt')
        with (work / '3.txt').open('ab') as file:
            file.write(b'\nmodified\n')

    current = snapshot(work)
    changed = {name: value for name, value in current.items() if value != original[name]}
    infected = {name: value for name, value in current.items() if value in known}
    with (work / 'report.txt').open('x') as file:
        write_section(file, 'Origin hash:', original)
        write_section(file, 'Changed:', changed)
        write_section(file, 'Infected:', infected)

    for name in infected:
        (work / name).unlink()

    if not manual:
        if set(changed) != {'1.txt', '3.txt'} or set(infected) != {'1.txt', '2.txt'}:
            raise RuntimeError('Unexpected detection results')
        if any((work / name).exists() != (name not in infected) for name in NAMES):
            raise RuntimeError('Unexpected deletion results')

    print(work)
    print(f'Changed: {len(changed)}, infected: {len(infected)}')


def main():
    parser = argparse.ArgumentParser()
    parser.add_argument('--manual', action='store_true')
    run(parser.parse_args().manual)


if __name__ == '__main__':
    main()
