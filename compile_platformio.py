#!/usr/bin/env python3
"""Compile examples/AlphaMatrixPixelsBase_PlatformIO with PlatformIO.

The PlatformIO Core installer always puts pio in one place. Cursor and other
Python launches do not read the shell PATH, so this script uses that path
directly.

  Linux, macOS: ~/.platformio/penv/bin/pio
  Windows:      %USERPROFILE%\\.platformio\\penv\\Scripts\\pio.exe

Usage:
  python3 compile_platformio.py
  python3 compile_platformio.py -e esp01_1m -v
"""

from __future__ import annotations

import sys
from pathlib import Path

from os_script import cd, ensure_path_exists, is_wnd, run

REPO_ROOT = Path(__file__).resolve().parent
PROJECT_DIR = REPO_ROOT / 'examples' / 'AlphaMatrixPixelsBase_PlatformIO'
DEFAULT_ENV = 'esp01_1m'


def pio_executable() -> Path:
    penv = Path.home() / '.platformio' / 'penv'
    if is_wnd():
        return penv / 'Scripts' / 'pio.exe'
    return penv / 'bin' / 'pio'


def main() -> int:
    try:
        project_dir = ensure_path_exists(PROJECT_DIR)
        pio = ensure_path_exists(pio_executable())
    except (FileNotFoundError, NotADirectoryError) as error:
        print(error, file=sys.stderr)
        return 1

    extra = sys.argv[1:]
    cmd = [pio, 'run']
    if extra:
        cmd.extend(extra)
    else:
        cmd.extend(['-e', DEFAULT_ENV])

    print(f'Using {pio}', flush=True)
    print(f'Project {project_dir}', flush=True)
    cd(project_dir)
    result = run(cmd)
    code = result.returncode
    return 0 if code is None else int(code)


if __name__ == '__main__':
    sys.exit(main())
