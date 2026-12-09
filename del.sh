#!/bin/bash
# 删 GitHub 仓库
# 用法: bash del.sh <TOKEN> [仓库名]
# token 必须勾 delete_repo
set -e
TOKEN="$1"
REPO="${2:-KernMon}"

[ -z "$TOKEN" ] && { echo "用法: bash del.sh <TOKEN> [仓库名]"; exit 1; }

USER=$(curl -s -H "Authorization: token $TOKEN" https://api.github.com/user \
  | python3 -c "import sys,json;print(json.load(sys.stdin).get('login',''))" 2>/dev/null)

if [ -z "$USER" ]; then
  echo "❌ token 无效"
  exit 1
fi

echo "用户: $USER"
echo "目标: $USER/$REPO"

CODE=$(curl -s -o /dev/null -w '%{http_code}' -H "Authorization: token $TOKEN" https://api.github.com/repos/$USER/$REPO)
if [ "$CODE" != "200" ]; then
  echo "⚠️ 仓库 HTTP $CODE"
  echo "你名下的仓库："
  curl -s -H "Authorization: token $TOKEN" "https://api.github.com/user/repos?per_page=100" \
    | python3 -c "import sys,json;[print('   ',r['full_name']) for r in json.load(sys.stdin)]" 2>/dev/null
  exit 1
fi

echo
echo "⚠️ 这会永久删除 $USER/$REPO，无法恢复"
printf "输入 yes 确认: "
read -r OK
[ "$OK" = "yes" ] || { echo "已取消"; exit 0; }

RESP=$(curl -s -w '\n%{http_code}' -X DELETE \
  -H "Authorization: token $TOKEN" \
  -H "Accept: application/vnd.github+json" \
  https://api.github.com/repos/$USER/$REPO)

HTTP=$(echo "$RESP" | tail -1)
BODY=$(echo "$RESP" | head -n -1)

if [ "$HTTP" = "204" ]; then
  echo "✅ 已删除 $USER/$REPO"
else
  echo "❌ 失败 HTTP $HTTP"
  echo "$BODY" | head -5
  echo
  echo "常见原因：token 没勾 delete_repo"
fi
