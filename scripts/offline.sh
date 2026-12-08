#!/usr/bin/env sh
# Offline-first: needs only a local C++23 compiler (CMake optional). Downloads nothing.
#   ./scripts/offline.sh            build, test, start the chatbot
#   ./scripts/offline.sh gallery    build, test, render every mood
set -eu
cd "$(dirname "$0")/.."
mkdir -p build
if command -v cmake >/dev/null 2>&1; then
  cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
  cmake --build build --parallel
  ctest --test-dir build --output-on-failure
else
  CXX=${CXX:-g++}
  lib="src/math.cpp src/advanced.cpp src/scene.cpp src/image.cpp src/renderer.cpp src/renderer3d.cpp src/chatbot.cpp"
  $CXX -std=c++23 -O2 -pthread -Iinclude $lib src/main.cpp -o build/pf-chat
  $CXX -std=c++23 -O2 -pthread -Iinclude $lib tests/test_main.cpp -o build/pf-tests
  (cd build && ./pf-tests)
fi
if [ "${1:-}" = gallery ]; then
  mkdir -p gallery
  for m in sunset dawn night winter storm; do ./build/pf-chat --mood "$m" --render "gallery/$m.png"; done
  ./build/pf-chat --render3d gallery/sunset3d.png --size 960x540
else
  exec ./build/pf-chat
fi
