const seedInventory = [
  { id: 101, name: "Printer Paper A4", stock: 22, buyPrice: 350, sellPrice: 500, category: "Office" },
  { id: 205, name: "Wireless Mouse", stock: 4, buyPrice: 900, sellPrice: 1450, category: "Electronics" },
  { id: 309, name: "Receipt Book", stock: 17, buyPrice: 120, sellPrice: 220, category: "Stationery" },
  { id: 412, name: "USB Flash 32GB", stock: 3, buyPrice: 650, sellPrice: 1100, category: "Accessories" },
  { id: 515, name: "Desk Organizer", stock: 9, buyPrice: 430, sellPrice: 780, category: "Workspace" }
];

const state = {
  activeSection: "dashboard",
  role: "admin",
  search: "",
  notice: "Dashboard ready.",
  dailyRevenue: 48250,
  monthlyRevenue: 1264300,
  expenses: 684200,
  inventory: seedInventory.map((item) => ({ ...item })),
  activity: [
    { title: "Sale recorded", detail: "Receipt Book x3 sold to walk-in customer", time: "09:12 AM", tone: "accent" },
    { title: "Low stock alert", detail: "USB Flash 32GB dropped below reorder level", time: "10:28 AM", tone: "warning" },
    { title: "Restock queued", detail: "Wireless Mouse supplier delivery expected tomorrow", time: "11:41 AM", tone: "neutral" }
  ]
};

let app = null;
const STORAGE_KEY = "snw-business-system-state";

function escapeHtml(value) {
  return String(value)
    .replace(/&/g, "&amp;")
    .replace(/</g, "&lt;")
    .replace(/>/g, "&gt;")
    .replace(/"/g, "&quot;")
    .replace(/'/g, "&#039;");
}

function normalizeNumber(value, fallback = 0) {
  const number = Number(value);
  return Number.isFinite(number) ? number : fallback;
}

function restoreStoredState() {
  try {
    const saved = JSON.parse(localStorage.getItem(STORAGE_KEY));
    if (!saved || typeof saved !== "object") {
      return;
    }

    const sectionIds = getSections().map((section) => section.id);
    if (sectionIds.includes(saved.activeSection)) state.activeSection = saved.activeSection;
    if (saved.role === "admin" || saved.role === "staff") state.role = saved.role;
    if (typeof saved.search === "string") state.search = saved.search;
    if (typeof saved.notice === "string") state.notice = saved.notice;
    state.dailyRevenue = normalizeNumber(saved.dailyRevenue, state.dailyRevenue);
    state.monthlyRevenue = normalizeNumber(saved.monthlyRevenue, state.monthlyRevenue);
    state.expenses = normalizeNumber(saved.expenses, state.expenses);

    if (Array.isArray(saved.inventory)) {
      const inventory = saved.inventory
        .map((item) => ({
          id: normalizeNumber(item.id),
          name: String(item.name || "").trim(),
          stock: normalizeNumber(item.stock),
          buyPrice: normalizeNumber(item.buyPrice),
          sellPrice: normalizeNumber(item.sellPrice),
          category: String(item.category || "").trim()
        }))
        .filter((item) => item.id > 0 && item.name && item.category && item.stock >= 0 && item.buyPrice >= 0 && item.sellPrice >= 0);

      if (inventory.length) {
        state.inventory = inventory;
      }
    }

    if (Array.isArray(saved.activity)) {
      state.activity = saved.activity.slice(0, 8).map((entry) => ({
        title: String(entry.title || "Activity"),
        detail: String(entry.detail || ""),
        time: String(entry.time || "Just now"),
        tone: ["accent", "warning", "neutral"].includes(entry.tone) ? entry.tone : "neutral"
      }));
    }
  } catch (error) {
    state.notice = "Saved browser data could not be loaded, so seed records are active.";
  }
}

function persistState() {
  try {
    localStorage.setItem(STORAGE_KEY, JSON.stringify(state));
  } catch (error) {
    state.notice = "Browser storage is unavailable; changes are active for this session only.";
  }
}

function formatCurrency(value) {
  return new Intl.NumberFormat("en-KE", {
    style: "currency",
    currency: "KES",
    maximumFractionDigits: 0
  }).format(value);
}

function getSections() {
  return [
    { id: "dashboard", label: "Overview", icon: "OV" },
    { id: "restock", label: "Restocking", icon: "RS" },
    { id: "inventory", label: "Inventory", icon: "IN" },
    { id: "sales", label: "Sales", icon: "SA" },
    { id: "reports", label: "Reports", icon: "RP" }
  ];
}

function computeMetrics() {
  const inventoryValue = state.inventory.reduce((sum, item) => sum + item.stock * item.buyPrice, 0);
  const lowStock = state.inventory.filter((item) => item.stock < 5).length;
  const profit = state.monthlyRevenue - state.expenses;
  return { inventoryValue, lowStock, profit };
}

function getFilteredInventory() {
  const query = state.search.trim().toLowerCase();
  if (!query) {
    return state.inventory;
  }

  return state.inventory.filter((item) =>
    item.name.toLowerCase().includes(query) ||
    String(item.id).includes(query) ||
    item.category.toLowerCase().includes(query)
  );
}

function getSectionTitle() {
  if (state.activeSection === "dashboard") return "Business Dashboard";
  if (state.activeSection === "restock") return "Restocking Desk";
  if (state.activeSection === "inventory") return "Inventory Records";
  if (state.activeSection === "sales") return "Sales Desk";
  return "Performance Reports";
}

function getSectionSubtitle() {
  if (state.activeSection === "dashboard") return "Track sales, stock pressure, and operator activity from one workspace.";
  if (state.activeSection === "restock") return "Add new products or increase stock levels from one dedicated form.";
  if (state.activeSection === "inventory") return "Review product records and focus on shelf movement.";
  if (state.activeSection === "sales") return "Capture transactions quickly with the active stock list.";
  return "Read the current business position and procurement signals.";
}

function getBreadcrumb() {
  const current = getSections().find((section) => section.id === state.activeSection);
  return `Dashboard / ${current ? current.label : "Overview"}`;
}

function renderSidebar() {
  return `
    <aside class="sidebar">
      <div class="sidebar-top">
        <div class="brand-block">
          <img class="brand-mark" src="samwak business system.jpeg" alt="SNW Business System hardware and plumbing logo" />
          <div>
            <p class="eyebrow">Hardware & Plumbing</p>
            <h1>Business System</h1>
          </div>
        </div>

        <div class="sidebar-summary">
          <p class="eyebrow">Workspace</p>
          <strong>${formatCurrency(state.dailyRevenue)}</strong>
          <span>Collected today across active tills.</span>
        </div>

        <nav class="nav">
          ${getSections().map((section) => `
            <button class="nav-link ${state.activeSection === section.id ? "is-active" : ""}" data-section="${section.id}">
              <span class="nav-icon">${section.icon}</span>
              <span>${section.label}</span>
            </button>
          `).join("")}
        </nav>
      </div>

      <div class="profile-card">
        <div class="profile-avatar">${state.role === "admin" ? "AD" : "ST"}</div>
        <div>
          <p class="eyebrow">Signed In As</p>
          <h3>${state.role === "admin" ? "Administrator" : "Staff Member"}</h3>
          <span>${state.role === "admin" ? "Full access to stock, exports, and reports." : "Daily operations and sales workspace."}</span>
        </div>
      </div>
    </aside>
  `;
}

function renderTopbar() {
  return `
    <header class="topbar">
      <div class="topbar-copy">
        <p class="eyebrow">Operational Workspace</p>
        <div class="breadcrumb-row">
          <span class="breadcrumb">${getBreadcrumb()}</span>
        </div>
        <h2>${getSectionTitle()}</h2>
        <p>${getSectionSubtitle()}</p>
      </div>

      <div class="topbar-tools">
        <label class="search-field">
          <span class="search-icon">SR</span>
          <input id="search-input" type="search" placeholder="Search product, ID, category" value="${escapeHtml(state.search)}" />
        </label>
        <button class="icon-button" type="button" aria-label="Notifications" data-toolbar-action="notifications">NT</button>
        <button class="primary-button" type="button" data-toolbar-action="add-record">Restock</button>
        <button class="secondary-button" type="button" data-toolbar-action="export-view">Export</button>
      </div>
    </header>
  `;
}

function renderNoticeBar() {
  return `
    <section class="notice-bar">
      <strong>System Message</strong>
      <span id="action-response">${escapeHtml(state.notice)}</span>
    </section>
  `;
}

function renderMetricCards(metrics) {
  const cards = [
    { label: "Monthly Revenue", value: formatCurrency(state.monthlyRevenue), detail: "Gross revenue across the active cycle." },
    { label: "Net Profit", value: formatCurrency(metrics.profit), detail: "Revenue minus purchase costs." },
    { label: "Inventory Value", value: formatCurrency(metrics.inventoryValue), detail: "Based on current stock and buy prices." },
    { label: "Low Stock Items", value: String(metrics.lowStock), detail: metrics.lowStock ? "Items need restocking attention." : "No urgent reorder pressure." }
  ];

  return `
    <section class="metric-grid">
      ${cards.map((card) => `
        <article class="metric-card">
          <p class="eyebrow">${escapeHtml(card.label)}</p>
          <h3>${escapeHtml(card.value)}</h3>
          <span>${escapeHtml(card.detail)}</span>
        </article>
      `).join("")}
    </section>
  `;
}

function renderInventoryRows() {
  const rows = getFilteredInventory();

  if (!rows.length) {
    return `
      <tr>
        <td colspan="6" class="empty-state">No products match this search yet.</td>
      </tr>
    `;
  }

  return rows.map((item) => `
    <tr>
      <td>#${item.id}</td>
      <td>${escapeHtml(item.name)}</td>
      <td>${escapeHtml(item.category)}</td>
      <td>${item.stock}</td>
      <td>${formatCurrency(item.sellPrice)}</td>
      <td><span class="stock-pill ${item.stock < 5 ? "stock-pill--low" : "stock-pill--ok"}">${item.stock < 5 ? "Low" : "Stable"}</span></td>
    </tr>
  `).join("");
}

function renderOverviewPanel(metrics) {
  return `
    <section class="overview-band">
      <article class="overview-card overview-card--primary">
        <p class="eyebrow">Daily Snapshot</p>
        <h3>${formatCurrency(state.dailyRevenue)}</h3>
        <p>Collected today with margin stability supported by office and accessory lines.</p>
      </article>
      <article class="overview-card">
        <p class="eyebrow">Stock Pressure</p>
        <h3>${metrics.lowStock} flagged items</h3>
        <p>${metrics.lowStock ? "A replenishment plan is needed for at least one fast-moving item." : "All stock levels are currently healthy."}</p>
      </article>
      <article class="overview-card">
        <p class="eyebrow">Operating Cost</p>
        <h3>${formatCurrency(state.expenses)}</h3>
        <p>Current expense line used for profit tracking and monthly review.</p>
      </article>
    </section>
  `;
}

function renderInventoryPanel() {
  return `
    <article class="panel data-panel">
      <div class="panel-heading">
        <div>
          <p class="eyebrow">Data Grid</p>
          <h3>Inventory records</h3>
        </div>
        <span class="panel-badge">${getFilteredInventory().length} items</span>
      </div>
      <div class="table-wrap">
        <table>
          <thead>
            <tr>
              <th>ID</th>
              <th>Name</th>
              <th>Category</th>
              <th>Stock</th>
              <th>Selling Price</th>
              <th>Status</th>
            </tr>
          </thead>
          <tbody>
            ${renderInventoryRows()}
          </tbody>
        </table>
      </div>
    </article>
  `;
}

function renderRestockPanel() {
  const lowStock = state.inventory.filter((item) => item.stock < 5);

  return `
    <section class="detail-grid">
      <article class="panel form-panel">
        <div class="panel-heading">
          <div>
            <p class="eyebrow">Restocking</p>
            <h3>Add or update stock</h3>
          </div>
          <span class="panel-badge">Admin</span>
        </div>
        <form id="restock-form" class="stack-form">
          <label>
            Product ID
            <input type="number" name="productId" min="1" placeholder="Example: 620" required />
          </label>
          <label>
            Product Name
            <input type="text" name="name" placeholder="Required for new products" />
          </label>
          <label>
            Category
            <input type="text" name="category" placeholder="Example: Stationery" />
          </label>
          <div class="form-row">
            <label>
              Quantity
              <input type="number" name="quantity" min="1" value="1" required />
            </label>
            <label>
              Buy Price
              <input type="number" name="buyPrice" min="0" step="1" placeholder="0" />
            </label>
            <label>
              Sell Price
              <input type="number" name="sellPrice" min="0" step="1" placeholder="0" />
            </label>
          </div>
          <button class="primary-button" type="submit">Save Stock</button>
        </form>
      </article>

      <article class="panel spotlight-panel">
        <p class="eyebrow">Restock Queue</p>
        <h3>${lowStock.length ? `${lowStock.length} items need attention` : "Stock levels healthy"}</h3>
        <div class="queue-list">
          ${lowStock.length ? lowStock.map((item) => `
            <div class="queue-item">
              <span>${escapeHtml(item.name)}</span>
              <strong>${item.stock} left</strong>
            </div>
          `).join("") : `<p class="muted-copy">No urgent purchase order is needed right now.</p>`}
        </div>
      </article>
    </section>
  `;
}

function renderActivityPanel() {
  return `
    <article class="panel side-panel">
      <div class="panel-heading">
        <div>
          <p class="eyebrow">Activity Feed</p>
          <h3>Recent events</h3>
        </div>
      </div>
      <div class="activity-list">
        ${state.activity.map((entry) => `
          <article class="activity activity--${entry.tone}">
            <div>
              <h4>${escapeHtml(entry.title)}</h4>
              <p>${escapeHtml(entry.detail)}</p>
            </div>
            <span>${escapeHtml(entry.time)}</span>
          </article>
        `).join("")}
      </div>
    </article>
  `;
}

function renderActionPanel() {
  const lowStockNames = state.inventory.filter((item) => item.stock < 5).map((item) => item.name).join(", ");

  return `
    <article class="panel side-panel">
      <div class="panel-heading">
        <div>
          <p class="eyebrow">Actions</p>
          <h3>Operator controls</h3>
        </div>
      </div>
      <div class="action-grid">
        <button class="primary-button" data-action="restock-suggestions">Restock Plan</button>
        <button class="primary-button" data-action="simulate-sale">Simulate Sale</button>
        <button class="primary-button" data-action="toggle-role">Switch Role</button>
      </div>
      <p class="action-response">${escapeHtml(lowStockNames ? `Restock focus: ${lowStockNames}.` : "Stock levels are balanced for now.")}</p>
    </article>
  `;
}

function renderSalesPanel() {
  const bestSeller = [...state.inventory].sort((a, b) => b.sellPrice - a.sellPrice)[0];

  return `
    <section class="detail-grid">
      <article class="panel form-panel">
        <div class="panel-heading">
          <div>
            <p class="eyebrow">Sales Desk</p>
            <h3>Record a transaction</h3>
          </div>
        </div>
        <form id="sale-form" class="stack-form">
          <label>
            Product
            <select name="productId">
              ${state.inventory.map((item) => `<option value="${item.id}" ${item.stock === 0 ? "disabled" : ""}>${escapeHtml(item.name)}${item.stock === 0 ? " - out of stock" : ""}</option>`).join("")}
            </select>
          </label>
          <label>
            Quantity
            <input type="number" name="quantity" min="1" value="1" />
          </label>
          <button class="primary-button" type="submit">Record Sale</button>
        </form>
      </article>

      <article class="panel spotlight-panel">
        <p class="eyebrow">Top Item</p>
        <h3>${escapeHtml(bestSeller.name)}</h3>
        <p>This product leads the current price ladder and should stay visible in the active sales mix.</p>
        <div class="spotlight-metrics">
          <strong>${formatCurrency(bestSeller.sellPrice)}</strong>
          <span>${bestSeller.stock} units available</span>
        </div>
      </article>
    </section>
  `;
}

function renderReportPanel(metrics) {
  return `
    <section class="detail-grid">
      <article class="panel report-panel">
        <p class="eyebrow">Performance</p>
        <h3>Margin remains positive</h3>
        <p>Current profit stands at ${formatCurrency(metrics.profit)} with revenue maintaining distance from the expense line.</p>
      </article>
      <article class="panel report-panel">
        <p class="eyebrow">Procurement</p>
        <h3>Restock planning needed</h3>
        <p>${metrics.lowStock ? "Low-stock items should be prioritized in the next supplier order." : "No immediate procurement response is required."}</p>
      </article>
    </section>
  `;
}

function renderMainContent(metrics) {
  const sectionViews = {
    dashboard: `
      ${renderMetricCards(metrics)}
      ${renderOverviewPanel(metrics)}
      <section class="content-grid">
        ${renderInventoryPanel()}
        <section class="side-stack">
          ${renderActivityPanel()}
          ${renderActionPanel()}
        </section>
      </section>
    `,
    restock: `
      ${renderMetricCards(metrics)}
      ${renderRestockPanel()}
      ${renderInventoryPanel()}
    `,
    inventory: `
      ${renderMetricCards(metrics)}
      ${renderInventoryPanel()}
    `,
    sales: `
      ${renderMetricCards(metrics)}
      ${renderSalesPanel()}
      ${renderInventoryPanel()}
    `,
    reports: `
      ${renderMetricCards(metrics)}
      ${renderReportPanel(metrics)}
    `
  };

  return `
    <main class="workspace">
      ${renderTopbar()}
      ${renderNoticeBar()}
      ${sectionViews[state.activeSection] || sectionViews.dashboard}
    </main>
  `;
}

function renderDashboard(options = {}) {
  if (!app) {
    return;
  }

  persistState();
  const metrics = computeMetrics();

  app.innerHTML = `
    <div class="shell">
      ${renderSidebar()}
      ${renderMainContent(metrics)}
    </div>
  `;

  bindEvents();

  if (options.focusSearch) {
    const searchInput = document.querySelector("#search-input");
    if (searchInput) {
      searchInput.focus();
      searchInput.setSelectionRange(searchInput.value.length, searchInput.value.length);
    }
  }
}

function bindSectionEvents() {
  document.querySelectorAll("[data-section]").forEach((button) => {
    button.addEventListener("click", () => {
      state.activeSection = button.dataset.section;
      renderDashboard();
    });
  });
}

function bindSearch() {
  const searchInput = document.querySelector("#search-input");
  if (!searchInput) {
    return;
  }

  searchInput.addEventListener("input", (event) => {
    state.search = event.target.value;
    renderDashboard({ focusSearch: true });
  });
}

function bindQuickActions() {
  document.querySelectorAll("[data-action]").forEach((button) => {
    button.addEventListener("click", () => {
      if (button.dataset.action === "restock-suggestions") {
        const lowStock = state.inventory.filter((item) => item.stock < 5);
        state.notice = lowStock.length
          ? `Suggested purchase order: ${lowStock.map((item) => `${item.name} x${8 - item.stock}`).join(", ")}.`
          : "No urgent restock order needed right now.";
        renderDashboard();
      }

      if (button.dataset.action === "simulate-sale") {
        const target = state.inventory.find((item) => item.stock > 0);
        if (!target) {
          state.notice = "No stock is available for a simulated sale.";
          renderDashboard();
          return;
        }

        target.stock = Math.max(0, target.stock - 1);
        state.dailyRevenue += target.sellPrice;
        state.monthlyRevenue += target.sellPrice;
        state.activity.unshift({
          title: "Simulated sale",
          detail: `${target.name} sold from the UI preview`,
          time: "Just now",
          tone: "accent"
        });
        state.notice = `Simulated sale recorded for ${target.name}.`;
        renderDashboard();
      }

      if (button.dataset.action === "toggle-role") {
        state.role = state.role === "admin" ? "staff" : "admin";
        state.notice = `Switched to ${state.role} view.`;
        renderDashboard();
      }
    });
  });
}

function bindToolbarActions() {
  document.querySelectorAll("[data-toolbar-action]").forEach((button) => {
    button.addEventListener("click", () => {
      if (button.dataset.toolbarAction === "add-record") {
        state.activeSection = "restock";
        state.notice = "Restocking form opened.";
        renderDashboard();
      }

      if (button.dataset.toolbarAction === "notifications") {
        const lowStock = state.inventory.filter((item) => item.stock < 5).length;
        state.notice = lowStock ? `${lowStock} product(s) need restocking.` : "No low-stock alerts right now.";
        renderDashboard();
      }

      if (button.dataset.toolbarAction === "export-view") {
        exportInventoryCsv();
        state.notice = `CSV export downloaded for ${getSectionTitle().toLowerCase()}.`;
        renderDashboard();
      }
    });
  });
}

function escapeCsv(value) {
  const text = String(value);
  return /[",\n\r]/.test(text) ? `"${text.replace(/"/g, '""')}"` : text;
}

function exportInventoryCsv() {
  const rows = [
    ["ID", "Name", "Category", "Stock", "Buy Price", "Sell Price", "Status"],
    ...getFilteredInventory().map((item) => [
      item.id,
      item.name,
      item.category,
      item.stock,
      item.buyPrice,
      item.sellPrice,
      item.stock < 5 ? "Low" : "Stable"
    ])
  ];
  const csv = rows.map((row) => row.map(escapeCsv).join(",")).join("\n");
  const blob = new Blob([csv], { type: "text/csv;charset=utf-8" });
  const url = URL.createObjectURL(blob);
  const link = document.createElement("a");

  link.href = url;
  link.download = "snw-inventory-export.csv";
  document.body.appendChild(link);
  link.click();
  link.remove();
  URL.revokeObjectURL(url);
}

function bindSaleForm() {
  const saleForm = document.querySelector("#sale-form");
  if (!saleForm) {
    return;
  }

  saleForm.addEventListener("submit", (event) => {
    event.preventDefault();
    const formData = new FormData(saleForm);
    const productId = Number(formData.get("productId"));
    const quantity = Number(formData.get("quantity"));
    const product = state.inventory.find((item) => item.id === productId);

    if (!product || quantity < 1) {
      return;
    }

    if (product.stock < quantity) {
      state.notice = `Not enough stock for ${product.name}.`;
      renderDashboard();
      return;
    }

    product.stock -= quantity;
    state.dailyRevenue += product.sellPrice * quantity;
    state.monthlyRevenue += product.sellPrice * quantity;
    state.activity.unshift({
      title: "Sale captured",
      detail: `${product.name} x${quantity} sold successfully`,
      time: "Just now",
      tone: "accent"
    });
    state.activeSection = "dashboard";
    state.notice = `Sale captured for ${product.name} x${quantity}.`;
    renderDashboard();
  });
}

function bindRestockForm() {
  const restockForm = document.querySelector("#restock-form");
  if (!restockForm) {
    return;
  }

  restockForm.addEventListener("submit", (event) => {
    event.preventDefault();
    const formData = new FormData(restockForm);
    const productId = Number(formData.get("productId"));
    const quantity = Number(formData.get("quantity"));
    const buyPrice = Number(formData.get("buyPrice"));
    const sellPrice = Number(formData.get("sellPrice"));
    const name = String(formData.get("name") || "").trim();
    const category = String(formData.get("category") || "").trim();

    if (!productId || quantity < 1) {
      state.notice = "Enter a valid product ID and quantity.";
      renderDashboard();
      return;
    }

    const product = state.inventory.find((item) => item.id === productId);

    if (product) {
      product.stock += quantity;
      if (buyPrice > 0) product.buyPrice = buyPrice;
      if (sellPrice > 0) product.sellPrice = sellPrice;
      if (name) product.name = name;
      if (category) product.category = category;
      state.expenses += product.buyPrice * quantity;
      state.notice = `${product.name} restocked by ${quantity} units.`;
      state.activity.unshift({
        title: "Stock updated",
        detail: `${product.name} received ${quantity} new units`,
        time: "Just now",
        tone: "neutral"
      });
    } else {
      if (!name || !category || buyPrice <= 0 || sellPrice <= 0) {
        state.notice = "New products need a name, category, buy price, and sell price.";
        renderDashboard();
        return;
      }

      state.inventory.push({ id: productId, name, stock: quantity, buyPrice, sellPrice, category });
      state.expenses += buyPrice * quantity;
      state.notice = `${name} added with ${quantity} units.`;
      state.activity.unshift({
        title: "Product added",
        detail: `${name} added to inventory`,
        time: "Just now",
        tone: "accent"
      });
    }

    state.activeSection = "inventory";
    renderDashboard();
  });
}

function bindEvents() {
  bindSectionEvents();
  bindSearch();
  bindQuickActions();
  bindToolbarActions();
  bindSaleForm();
  bindRestockForm();
}

function startApp() {
  app = document.querySelector("#app");
  if (!app) {
    return;
  }

  restoreStoredState();
  renderDashboard();
}

if (document.readyState === "loading") {
  document.addEventListener("DOMContentLoaded", startApp);
} else {
  startApp();
}
