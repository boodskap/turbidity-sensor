#!/bin/sh
# Checks that need no hardware. Needs g++.
# The radio messages and the payload formatter are tested in the receiver's repository.
set -e
cd "$(dirname "$0")/.."
out=$(mktemp -d)
trap 'rm -rf "$out"' EXIT
g++ -std=c++11 -Wall -Wextra tests/test_math.cpp -o "$out/math"
"$out/math"
# The sketch itself, with stand-ins for the board, the probes and sensor_node.h
for f in turbidity_sensor.ino turbidity_math.h clean_probe.h config.h sensor_link.h; do cp "firmware/turbidity_sensor/$f" "$out"; done
cp tests/fake_node/*.h tests/test_sketch.cpp "$out"
g++ -std=c++11 -Wall -Wextra -I"$out" "$out/test_sketch.cpp" -o "$out/sketch"
"$out/sketch"
