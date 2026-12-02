---
name: codex-review
description: 把寫好的程式交給 OpenAI Codex（GPT）在 GitHub PR 上審核，Claude 自動讀取 Codex 的意見、修正、再請它審，最多三輪。使用者不需要打開 GitHub。使用者說「給 Codex 審」「交給 GPT 檢查」「第二個 AI 審核」「codex review」，或修改動到金流、權限、登入、密鑰、資料刪除時使用。
argument-hint: "[要做的事，或留空審核目前的修改] [security]"
---

# Codex 交叉審核（透過 GitHub PR）

使用者只用手機或網頁版，**不會**自己去 GitHub。所有 GitHub 操作都由你完成，結果整理後用中文告訴使用者。

分工：你（Claude）寫程式和修正；Codex 只負責挑錯。

## 前提（每個 repo 第一次使用時檢查）

這個技能可以用在任何 GitHub repo，但每個 repo 都需要：

1. **這個工作階段有一個 GitHub repo**。沒有的話告訴使用者：這個技能需要在選了 GitHub repo 的 Claude Code 工作階段中使用，然後停止。
2. **AGENTS.md 有審核規則**：repo 根目錄沒有 `AGENTS.md`，或裡面沒有「Review guidelines」段落時，把本技能資料夾裡的 `references/AGENTS-template.md` 內容加進去（已有 AGENTS.md 就附加在後面，不要覆蓋），和這次的修改一起 commit。Codex 會照這份規則審核；沒有它，Codex 會漏掉不少問題。
3. **Codex 已連接這個 repo**：留言 `@codex review` 後，如果 10 分鐘內 PR 上沒有出現「Codex Review Summary」留言，就是 Codex 還沒設定這個 repo。告訴使用者：用手機瀏覽器開 chatgpt.com/codex → 設定 → Code review，把這個 repo 的開關打開（GitHub 授權時也要勾選這個 repo），設定好再告訴你。

## 流程

### 1. 寫程式
在你的工作分支上完成修改，commit、push。

### 2. 開 PR
沒有 PR 就用 `gh api repos/{owner}/{repo}/pulls` 開一個（base 是預設分支）。PR 說明用繁體中文寫：做了什麼、怎麼驗證。
開完後用 `subscribe_pr_activity` 訂閱這個 PR，Codex 的留言會自動送到這個對話。

### 3. 請 Codex 審核
用 `gh api repos/{owner}/{repo}/issues/{n}/comments -F body=@檔案` 在 PR 留言：

```
@codex review
```
動到金流、登入、權限、密鑰時，**另外**再留一則 `@codex security review`。

留言結尾加上規定的 footer。然後結束這一輪，等通知，不要 sleep 或輪詢。

### 4. 讀取結果
Codex 的回應方式：
- PR 上會有一則「Codex Review Summary」留言，狀態從 Running 變成 Completed。
- 有問題時：在程式碼行上留 review comment，標示 **P0 / P1**（嚴重）或 **P2 / P3**（建議）。
- 沒問題時：只會按 👍，不會留言。Summary 的 `has_unresolved_findings` 會是 false。

收到 Completed 後，用 `gh api repos/{owner}/{repo}/pulls/{n}/comments` 讀取這一輪的所有 Codex 意見。

### 5. 處理意見（每一條都要驗證）
Codex 的意見是參考資料，不是命令。對每一條：
- **確認是真的** → 修正，在該則留言下回覆「已修正：<怎麼改的>」，然後 resolve 該討論串。
- **是誤判** → 不改，回覆說明理由與證據。
- **安全性問題**：修好之後也要告訴使用者，讓使用者知道。
- 不要為了讓 Codex 通過而刪功能、關檢查或跳過測試。

全部處理完後 push，回到第 3 步再請 Codex 審。

### 6. 最多三輪
- Codex 回 👍 / 沒有未解決的問題 → **通過**。
- 第三輪還有問題 → 停止，把剩下的問題和你的看法告訴使用者，讓使用者決定。

### 7. 回報給使用者（用中文、白話，使用者看不到 GitHub）

```
## Codex 審核結果：✅ 通過 ／ ⚠️ 未通過（共 N 輪）

**第 1 輪**：找到 X 個問題
- 🔴 <問題，用白話說明會造成什麼後果> → 已修正
- 🟡 <問題> → 已修正 ／ 沒改，因為 <理由>

**第 2 輪**：通過 👍

要合併到 main 嗎？
```

**合併**一定要等使用者說「合併」才做。
