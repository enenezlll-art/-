#!/usr/bin/env bash
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
if ! command -v java >/dev/null 2>&1; then
  echo "缺少 Java。请安装 JDK 17。" >&2; exit 2
fi
if ! command -v gradle >/dev/null 2>&1; then
  echo "缺少 Gradle。请安装 Gradle，或用 Android Studio 打开 android/ 目录后构建。" >&2; exit 2
fi
if [[ -z "${ANDROID_SDK_ROOT:-${ANDROID_HOME:-}}" ]]; then
  echo "未设置 ANDROID_SDK_ROOT/ANDROID_HOME。请安装 Android SDK 并配置环境变量。" >&2; exit 2
fi
exec gradle -p "$HERE" --no-daemon :app:assembleDebug
