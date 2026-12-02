# Code Review 詳細檢查清單

## 通用
- [ ] 函式是否對 `null` / `undefined` / 空字串 / 空陣列 有正確處理？
- [ ] 迴圈與索引的邊界是否正確（off-by-one）？
- [ ] 錯誤是否被吞掉（空的 `catch`、忽略回傳的錯誤）？
- [ ] 非同步程式是否都有 `await` / 錯誤處理？是否有競態條件？
- [ ] 日期時間是否考慮時區（例如 Asia/Taipei 與 UTC 的差異）？
- [ ] 浮點數金額計算是否會有誤差？
- [ ] 是否有遺留的 `console.log`、`debugger`、TODO 或註解掉的程式碼？
- [ ] 新邏輯是否有測試？舊測試是否仍然合理？

## 前端（HTML / CSS / JavaScript）
- [ ] 是否用 `innerHTML` 插入使用者可控的內容（XSS）？應改用 `textContent` 或跳脫。
- [ ] `addEventListener`、`setInterval` 是否在不需要時移除？
- [ ] `localStorage` 讀寫是否包在 `try/catch`，並處理 `JSON.parse` 失敗？
- [ ] DOM 查詢結果可能為 `null` 時是否有檢查？
- [ ] 手機寬度下版面是否正常（viewport、overflow）？
- [ ] 按鈕與表單是否有可存取性標籤（`aria-label`、`<label>`）？
- [ ] 外部資源（CDN script）是否鎖定版本？

## 後端 / API
- [ ] 所有輸入是否驗證（型別、長度、範圍）？
- [ ] SQL 是否使用參數化查詢？
- [ ] 是否有權限檢查（使用者只能存取自己的資料）？
- [ ] 密鑰是否從環境變數讀取，而非寫死在程式碼？
- [ ] 錯誤訊息是否洩漏內部資訊（堆疊、SQL）？
- [ ] 是否有 N+1 查詢？

## 資料與相容性
- [ ] 是否改變了既有 API 的回傳格式或儲存格式？舊資料還能讀嗎？
- [ ] 資料庫遷移是否可回滾？
