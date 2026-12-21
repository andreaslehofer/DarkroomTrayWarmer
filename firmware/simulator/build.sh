#!/bin/sh
# Baut den Simulator: Firmware-Code -> WebAssembly -> eine einzige HTML-Datei.
# Voraussetzung: Emscripten (https://emscripten.org), "source emsdk_env.sh"
set -e
cd "$(dirname "$0")"
F=../heizbox
em++ -O2 -Wall -std=c++17 -I$F sim.cpp \
  $F/frontend.cpp $F/ui.cpp $F/gfx.cpp $F/controller.cpp $F/control_core.cpp $F/settings.cpp \
  -sSINGLE_FILE=1 -sMODULARIZE=1 -sEXPORT_NAME=HeizboxSim -sENVIRONMENT=web \
  -sEXPORTED_RUNTIME_METHODS=HEAPU8,UTF8ToString -o /tmp/heizbox_sim.js
python3 - <<'PY'
t = open("template.html", encoding="utf-8").read()
js = open("/tmp/heizbox_sim.js", encoding="utf-8").read()
open("heizbox-simulator.html", "w", encoding="utf-8").write(t.replace("/*SIM_JS*/", js))
PY
echo "fertig: heizbox-simulator.html"
