#!/bin/sh
set -eu
cd "$(dirname "$0")/.."
bin=$(mktemp -t lin-test)
trap 'rm "$bin"' EXIT
clang++ -std=c++17 -Wno-format-security -Itests -Iesphome/components/precision_plex_lin tests/test.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Wno-format-security -DPRECISION_PLEX_RX_ONLY -Itests -Iesphome/components/precision_plex_lin tests/receiver.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Iesphome/components/lippert_capture tests/can_capture.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Iesphome/components/lippert_capture tests/sofa.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Iesphome/components/lippert_capture tests/slide_health.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Iesphome/components/lippert_capture tests/travel.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Wno-format-security -Itests -Iesphome/components/precision_plex_lin tests/startup_test.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -Wno-format-security -Itests -Iesphome/components/precision_plex_lin tests/can_test.cpp -o "$bin"
"$bin"
clang++ -std=c++17 -DPLEX_HVAC_TRACE -Wno-format-security -Itests -Iesphome/components/precision_plex_lin tests/trace.cpp -o "$bin"
"$bin"
