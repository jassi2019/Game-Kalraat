#!/bin/bash
# Usage: Tools/ue_run.sh script.py   -> script ko khule hue editor mein chalata hai aur output dikhata hai
D=/c/Unreal/Kaalraat/Saved/Bridge; mkdir -p "$D"; N=cmd_$(date +%s%N)
cp "$1" "$D/$N.tmp" && mv "$D/$N.tmp" "$D/$N.py"
for i in $(seq 1 ${2:-120}); do [ -f "$D/$N.out" ] && { cat "$D/$N.out"; rm "$D/$N.out"; exit 0; }; sleep 1; done
echo BRIDGE_TIMEOUT; exit 1
