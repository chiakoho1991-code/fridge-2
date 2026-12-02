#!/usr/bin/env bash
# 用法：
#   codex-review.sh check              檢查 Codex 是否安裝並登入
#   codex-review.sh plan [PLAN.md]     審核計畫
#   codex-review.sh code [基準]        審核程式碼（預設基準 HEAD = 未提交的修改）
set -euo pipefail

SKILL_DIR="$(cd "$(dirname "$0")/.." && pwd)"
ROOT="$(git rev-parse --show-toplevel 2>/dev/null || pwd)"
OUT_DIR="$ROOT/.codex-review"
LOG="$OUT_DIR/LOG.md"
MAX_ROUNDS=3
MODE="${1:-}"

die() { echo "錯誤：$*" >&2; exit 1; }

check() {
  command -v codex >/dev/null || die "找不到 codex 指令。請執行：npm install -g @openai/codex"
  codex login status >/dev/null 2>&1 || die "Codex 尚未登入。請執行：codex login"
  echo "OK：$(codex --version 2>/dev/null)"
}

case "$MODE" in
  check) check; exit 0 ;;
  plan|code) check >/dev/null ;;
  *) die "用法：codex-review.sh check|plan [檔案]|code [基準]" ;;
esac

mkdir -p "$OUT_DIR"
[ -f "$OUT_DIR/.gitignore" ] || echo '*' > "$OUT_DIR/.gitignore"
[ -f "$LOG" ] || printf '# Codex 審核紀錄\n' > "$LOG"

# 計算這是同一模式的第幾輪
ROUND=$(( $(grep -c "^## \[$MODE\] 第 " "$LOG" || true) + 1 ))
if [ "$ROUND" -gt "$MAX_ROUNDS" ]; then
  die "已經審核 $MAX_ROUNDS 輪，請交給使用者決定。（要重新開始請刪除 $LOG）"
fi

PROMPT_FILE="$OUT_DIR/prompt-$MODE-$ROUND.md"
RESULT_FILE="$OUT_DIR/result-$MODE-$ROUND.md"

{
  cat "$SKILL_DIR/prompts/$MODE.md"
  echo
  if [ "$MODE" = plan ]; then
    TARGET="${2:-PLAN.md}"
    [ -f "$ROOT/$TARGET" ] || die "找不到計畫檔 $TARGET"
    echo "# 計畫內容（$TARGET）"
    cat "$ROOT/$TARGET"
  else
    BASE="${2:-HEAD}"
    DIFF="$(cd "$ROOT" && git diff "$BASE" --)"
    # 一併附上尚未被 git 追蹤的新檔案
    UNTRACKED="$(cd "$ROOT" && git ls-files --others --exclude-standard)"
    [ -n "$DIFF$UNTRACKED" ] || die "沒有可審核的修改（基準：$BASE）"
    echo "# 這次的修改（git diff $BASE）"
    echo '```diff'
    echo "$DIFF"
    echo '```'
    if [ -n "$UNTRACKED" ]; then
      echo "# 新增但尚未加入 git 的檔案（請自行打開閱讀）"
      echo "$UNTRACKED"
    fi
  fi
  echo
  echo "# 先前審核紀錄（含 Claude 的駁回理由）"
  cat "$LOG"
} > "$PROMPT_FILE"

echo ">>> 交給 Codex 審核：$MODE 第 $ROUND/$MAX_ROUNDS 輪 ..." >&2

# read-only 沙盒：Codex 只能讀檔，不能改檔、不能連網
codex exec \
  --sandbox read-only \
  --cd "$ROOT" \
  --output-last-message "$RESULT_FILE" \
  - < "$PROMPT_FILE" > "$OUT_DIR/codex-$MODE-$ROUND.log" 2>&1 \
  || die "codex exec 執行失敗，詳見 $OUT_DIR/codex-$MODE-$ROUND.log"

VERDICT="$(grep -m1 -oE 'VERDICT: *(APPROVED|REVISE|BLOCKED)' "$RESULT_FILE" | sed 's/VERDICT: *//' || true)"
[ -n "$VERDICT" ] || VERDICT="REVISE"   # 格式不對時保守處理

{
  echo
  echo "## [$MODE] 第 $ROUND 輪 — $VERDICT（$(date '+%Y-%m-%d %H:%M')）"
  echo
  cat "$RESULT_FILE"
} >> "$LOG"

cat "$RESULT_FILE"
echo
echo "=== 判定：$VERDICT（第 $ROUND/$MAX_ROUNDS 輪，紀錄：.codex-review/LOG.md）==="
