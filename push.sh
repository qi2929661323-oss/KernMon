#!/bin/bash
# KernMon 推送到 GitHub
# 用法:
#   bash push.sh <TOKEN>               → 推到新分支 kernmon（不动你现有的东西）
#   bash push.sh <TOKEN> KernMon       → 同上，仓库名 KernMon
#   bash push.sh <TOKEN> KernMon force → 强制覆盖 main（你仓库里原有的东西会被清掉）
set -e

TOKEN="$1"
REPO="${2:-KernMon}"
MODE="${3:-safe}"

if [ -z "$TOKEN" ]; then
  echo "用法: bash push.sh <TOKEN> [仓库名] [force]"
  exit 1
fi

export GIT_CONFIG_NOSYSTEM=1
export HOME="/storage/emulated/0/KernMon提权合并/.githome"
mkdir -p "$HOME"
cd "$(dirname "$0")"
git config --global --add safe.directory "$(pwd)" 2>/dev/null || true

echo "→ 查用户名..."
RESP=$(curl -s -H "Authorization: token $TOKEN" -H "Accept: application/vnd.github+json" https://api.github.com/user)
USER=$(echo "$RESP" | python3 -c "import sys,json; print(json.load(sys.stdin).get('login',''))" 2>/dev/null)
if [ -z "$USER" ]; then
  echo "❌ token 无效:"; echo "$RESP" | head -5; exit 1
fi
echo "   $USER"

echo "→ 找仓库 $REPO ..."
FOUND=$(curl -s -H "Authorization: token $TOKEN" https://api.github.com/repos/$USER/$REPO)
FULL=$(echo "$FOUND" | python3 -c "import sys,json; d=json.load(sys.stdin); print(d.get('full_name',''))" 2>/dev/null)
if [ -z "$FULL" ]; then
  echo "⚠️ 没找到。你名下的仓库："
  curl -s -H "Authorization: token $TOKEN" https://api.github.com/user/repos?per_page=100 \
    | python3 -c "import sys,json; [print('     ', r['full_name']) for r in json.load(sys.stdin)]" 2>/dev/null | head -20
  exit 1
fi
echo "   ✅ $FULL"

URL="https://${USER}:${TOKEN}@github.com/${FULL}.git"
if git remote get-url origin >/dev/null 2>&1; then
  git remote set-url origin "$URL"
else
  git remote add origin "$URL"
fi

DEFAULT_BRANCH=$(echo "$FOUND" | python3 -c "import sys,json; print(json.load(sys.stdin).get('default_branch','main'))" 2>/dev/null)
echo "→ 远端默认分支: $DEFAULT_BRANCH"

if [ "$MODE" = "force" ]; then
  echo "→ 强制覆盖 $DEFAULT_BRANCH"
  git push -f origin main:$DEFAULT_BRANCH
  echo
  echo "✅ 覆盖完成（仓库里原有的东西已经没了）"
else
  echo "→ 推到新分支 kernmon（不碰 $DEFAULT_BRANCH）"
  git push -u origin main:kernmon --force
  echo
  echo "✅ 完成。分支 kernmon 已创建，你原有的 $DEFAULT_BRANCH 没动。"
  echo "   看一眼: https://github.com/$FULL/tree/kernmon"
  echo "   满意了想换成主分支: bash push.sh <TOKEN> $REPO force"
fi
echo
echo "   Actions: https://github.com/$FULL/actions"
