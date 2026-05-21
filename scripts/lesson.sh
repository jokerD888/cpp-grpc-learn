#!/usr/bin/env bash
# scripts/lesson.sh NN
# 智能识别课的形态：
#   - 有 _server + _client → 后台起 server，前台跑 client
#   - 只有 _demo          → 直接跑 demo
set -euo pipefail

NN=${1:?用法: ./scripts/lesson.sh NN，例如 01}
ROOT=$(cd "$(dirname "$0")/.." && pwd)
BUILD=$ROOT/build

LESSON_DIR=$(ls -d "$ROOT"/lessons/"$NN"-* 2>/dev/null | head -n1)
[[ -z "$LESSON_DIR" ]] && { echo "没找到第 $NN 课目录"; exit 1; }
LESSON_NAME=$(basename "$LESSON_DIR")

# 配置 + 增量构建
[[ -f "$BUILD/build.ninja" ]] || cmake -S "$ROOT" -B "$BUILD" -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build "$BUILD"

LESSON_BIN_DIR="$BUILD/lessons/$LESSON_NAME"
SERVER="$LESSON_BIN_DIR/${LESSON_NAME}_server"
CLIENT="$LESSON_BIN_DIR/${LESSON_NAME}_client"
DEMO="$LESSON_BIN_DIR/${LESSON_NAME}_demo"

if [[ -x "$SERVER" && -x "$CLIENT" ]]; then
    "$SERVER" &
    SERVER_PID=$!
    trap 'kill $SERVER_PID 2>/dev/null || true; wait 2>/dev/null || true' EXIT
    sleep 0.5
    "$CLIENT"
elif [[ -x "$DEMO" ]]; then
    "$DEMO"
else
    echo "Lesson $NN 编译产物不在预期位置：" >&2
    ls "$LESSON_BIN_DIR" >&2 || true
    exit 1
fi
