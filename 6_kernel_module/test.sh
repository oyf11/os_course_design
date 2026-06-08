#!/bin/bash
echo "=== Initial content ==="
cat /proc/mystats

echo -e "\n=== Write 'Hello Kernel' ==="
sudo sh -c "echo 'Hello Kernel' > /proc/mystats"
cat /proc/mystats

echo -e "\n=== Write 'reset' (clear read count) ==="
sudo sh -c "echo 'reset' > /proc/mystats"
cat /proc/mystats

echo -e "\n=== Read three more times ==="
cat /proc/mystats > /dev/null
cat /proc/mystats > /dev/null
cat /proc/mystats

echo "=== Final content ==="
cat /proc/mystats
