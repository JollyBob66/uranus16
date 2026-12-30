#!/bin/sh
# once per machine: fm1-dock at the commit that .github/workflows/build.yml builds on, and the splash made from docs/
set -e
cd "$(dirname "$0")/.."
[ -d fm1-dock ] || git clone -q https://github.com/joakimeriksson/fm1-dock.git fm1-dock
git -C fm1-dock checkout -q "$(sed -n 's/.*fm1-dock checkout \([0-9a-f]\{40\}\).*/\1/p' .github/workflows/build.yml)"
python3 tools/splash.py
