#!/usr/bin/env bash
set -euo pipefail

PORT="${1:-/dev/ttyUSB0}"
stty -F "$PORT" 115200 raw -echo cs8 -cstopb -parenb
python3 -u -c "import sys; f=open(sys.argv[1],'rb',buffering=0); [print(f'{b[0]:02X}') for b in iter(lambda: f.read(1), b'')]" "$PORT"
