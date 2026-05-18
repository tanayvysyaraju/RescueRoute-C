#!/usr/bin/env bash
set -euo pipefail
mkdir -p logs
valgrind --leak-check=full --show-leak-kinds=all --error-exitcode=2 ./bin/rescue_route --nodes 200 --ambulances 20 --incidents 200 --duration 500 --tick-ms 1 2>&1 | tee logs/valgrind.txt
echo "Valgrind run finished, see logs/valgrind.txt"
