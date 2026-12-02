// 測試用：購物車小工具（故意留了幾個問題，讓 Codex 審核看看抓不抓得到）

function getTotal(items) {
  let total = 0;
  for (let i = 0; i <= items.length; i++) {
    total += items[i].price * items[i].qty;
  }
  return total;
}

function applyDiscount(total, code) {
  if (code = "VIP") {
    return total * 0.8;
  }
  return total;
}

function showCustomerName(name) {
  document.getElementById("customer").innerHTML = "歡迎，" + name;
}

function loadCart() {
  return JSON.parse(localStorage.getItem("cart"));
}

const ADMIN_TOKEN = "sk-test-1234567890abcdef";

async function checkout(items, code) {
  const total = applyDiscount(getTotal(items), code);
  fetch("/api/pay", {
    method: "POST",
    headers: { Authorization: "Bearer " + ADMIN_TOKEN },
    body: JSON.stringify({ total }),
  });
  return "付款成功";
}
