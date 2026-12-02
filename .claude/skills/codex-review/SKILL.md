---
name: codex-review
description: 把計畫或寫好的程式碼交給 OpenAI Codex（GPT）當第二位審核者，依 APPROVED / REVISE / BLOCKED 判定，最多來回三輪。使用者說「給 Codex 審」「交給 GPT 檢查」「第二個 AI 審核」「codex review」，或修改動到金流、權限、登入、資料刪除等高風險程式時使用。
argument-hint: "[plan|code] [要審核的範圍，例如 檔案路徑、commit 或 PLAN.md]"
allowed-tools: Bash(bash .claude/skills/codex-review/scripts/*), Bash(git diff:*), Bash(git status:*), Bash(git log:*), Read, Edit, Write
---

# Codex 交叉審核

你（Claude）負責寫；Codex 負責挑錯。Codex 只能**讀**，不能改任何檔案。

## 前置檢查

先執行：

```bash
bash .claude/skills/codex-review/scripts/codex-review.sh check
```

如果失敗，告訴使用者：
- 安裝：`npm install -g @openai/codex`
- 登入：`codex login`（用 ChatGPT 帳號登入即可，不需要 API key）

然後停止，不要假裝審核過。

## 開始新任務時

如果這是一個新的功能或新的審核（不是延續上一次的迴圈），先刪掉舊紀錄，輪數才會從 1 開始：

```bash
rm -rf .codex-review
```

## 判斷模式

- 使用者參數是 `plan`，或還沒開始寫程式 → **計畫審核**（第 1 節）
- 使用者參數是 `code`，或已經有修改 → **程式碼審核**（第 2 節）
- 使用者只說「做這個功能，並讓 Codex 審」→ 依序跑完整流程：
  看現有檔案 → 寫 PLAN.md → 計畫審核 → 實作 → 程式碼審核

## 1. 計畫審核

1. 先讀專案現有檔案（README、設定、資料庫 schema 等），把你所依據的「假設」和「來源檔案」寫進計畫。
2. 寫 `PLAN.md`，至少包含：要做什麼、不做什麼、要改哪些檔案、驗收條件、假設與來源。
3. 執行：
   ```bash
   bash .claude/skills/codex-review/scripts/codex-review.sh plan PLAN.md
   ```
4. 進入「審核迴圈」（第 3 節）。修改對象是 PLAN.md。

## 2. 程式碼審核

1. 確認要審核的範圍。預設是目前所有未提交的修改；使用者指定 commit 或分支時，把它當成第二個參數傳入（例如 `main`、`HEAD~1`）。
2. 執行：
   ```bash
   bash .claude/skills/codex-review/scripts/codex-review.sh code [基準，例如 HEAD 或 main]
   ```
3. 進入「審核迴圈」（第 3 節）。修改對象是程式碼。

## 3. 審核迴圈（最多 3 輪）

腳本會印出 Codex 的完整審核結果，並存到 `.codex-review/` 資料夾。第一行一定是判定：

| 判定 | 你要做的事 |
|------|-----------|
| `VERDICT: APPROVED` | 結束。向使用者回報通過，列出 Codex 提的 nit（如有）。 |
| `VERDICT: REVISE` | 逐條處理問題（見下方），然後**再跑一次同樣的指令**，輪數 +1。 |
| `VERDICT: BLOCKED` | 立刻停止，不要自己繞過。把 Codex 說的阻擋原因告訴使用者，請使用者決定。 |

處理 REVISE 的每一條問題時：
- **同意** → 修正。
- **不同意**（Codex 誤判、與需求衝突）→ 不改，但在 `.codex-review/LOG.md` 該輪下面寫一行「駁回：<問題> — <理由與證據>」。下一輪腳本會把 LOG.md 一起給 Codex 看。
- 不要為了讓 Codex 通過而刪掉功能、關掉檢查或跳過測試。

第 3 輪之後仍不是 APPROVED → 停止，向使用者回報剩下哪些問題、你的看法，讓使用者決定。

## 4. 最後回報給使用者

```
## Codex 審核結果：<APPROVED / 未通過 / BLOCKED>（共 N 輪）

### 每輪摘要
- 第 1 輪：REVISE — 找到 X 個問題（例：沒檢查權限、錯誤沒處理）
- 第 2 輪：APPROVED

### 已修正
- <問題> → <怎麼修的>（`檔案:行號`）

### 駁回（沒修）
- <問題> — <理由>

完整紀錄：.codex-review/LOG.md
```

不要 commit `.codex-review/` 資料夾，除非使用者要求。
