#!/bin/bash
# KernMon 一键推送到 GitHub
# 用法: bash push.sh <TOKEN> <用户名> [仓库名]
set -e

TOKEN="$1"
USER="$2"
REPO="${3:-KernMon}"

if [ -z "$TOKEN" ] || [ -z "$USER" ]; then
  echo "用法: bash push.sh <TOKEN> <用户名> [仓库名]"
  echo "  TOKEN   GitHub Personal Access Token（要勾 repo + workflow）"
  echo "  USER    GitHub 用户名"
  echo "  REPO    仓库名，默认 KernMon"
  exit 1
fi

export GIT_CONFIG_NOSYSTEM=1
export HOME="/storage/emulated/0/KernMon提权合并/.githome"
mkdir -p "$HOME"
cd "$(dirname "$0")"
git config --global --add safe.directory "$(pwd)" 2>/dev/null || true

URL="https://${USER}:${TOKEN}@github.com/${USER}/${REPO}.git"

if git remote get-url origin >/dev/null 2>&1; then
  git remote set-url origin "$URL"
  echo "→ 更新 remote"
else
  git remote add origin "$URL"
  echo "→ 添加 remote"
fi

echo "→ 推送到 github.com/${USER}/${REPO}"
git push -u origin main

echo
echo "✅ 完成。去 https://github.com/${USER}/${REPO}/actions 点 Run workflow"
echo "   参数保持默认即可：kmi=android12-5.10  package=com.kernmon.root  disable_manager_check=true"
