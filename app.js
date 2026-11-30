(function () {
  "use strict";
  const KEY = "cicloraro_web_materials_v2";
  const CATEGORIES = ["Motor eletrico", "Ima industrial", "Equipamento eletronico", "Componente industrial", "Outro"];
  const CLASSIFICATIONS = ["Potencial para terras raras", "Potencial para minerais criticos", "Reaproveitamento de componentes", "Reciclagem especializada"];
  const SITUATIONS = ["Recebido", "Em triagem", "Classificado", "Aguardando destinacao", "Encaminhado"];
  let materials = readMaterials();
  let currentReport = "CATEGORIA";
  const $ = (selector) => document.querySelector(selector);
  const $$ = (selector) => Array.from(document.querySelectorAll(selector));
  const escapeHtml = (value) => String(value ?? "").replace(/[&<>"']/g, (char) => ({ "&": "&amp;", "<": "&lt;", ">": "&gt;", '"': "&quot;", "'": "&#039;" })[char]);
  function demoMaterials() {
    return [
      { id: "CR-001", category: "Motor eletrico", description: "Motor usado com ima permanente", mass: 12.5, origin: "Empresa parceira ficticia", receivedAt: "2026-11-04", classification: "Potencial para terras raras", status: "Encaminhado", destination: { place: "Unidade especializada ficticia", date: "2026-11-05" }, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-11-04T09:00:00.000Z" }, { event: "Situação", details: "Em triagem", at: "2026-11-04T09:15:00.000Z" }, { event: "Classificação", details: "Potencial para terras raras", at: "2026-11-04T10:00:00.000Z" }, { event: "Situação", details: "Aguardando destinacao", at: "2026-11-04T10:30:00.000Z" }, { event: "Encaminhamento", details: "Unidade especializada ficticia", at: "2026-11-05T14:00:00.000Z" }
      ] },
      { id: "CR-002", category: "Ima industrial", description: "Ima industrial retirado de equipamento", mass: 3.5, origin: "Fornecedor ficticio B", receivedAt: "2026-11-04", classification: "Potencial para minerais criticos", status: "Aguardando destinacao", destination: null, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-11-04T11:00:00.000Z" }, { event: "Classificação", details: "Potencial para minerais criticos", at: "2026-11-04T11:30:00.000Z" }, { event: "Situação", details: "Aguardando destinacao", at: "2026-11-04T12:00:00.000Z" }
      ] },
      { id: "CR-003", category: "Equipamento eletronico", description: "Placa de controle para triagem", mass: 1.8, origin: "Laboratorio academico ficticio", receivedAt: "2026-11-03", classification: "", status: "Em triagem", destination: null, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-11-03T15:00:00.000Z" }, { event: "Situação", details: "Em triagem", at: "2026-11-03T15:30:00.000Z" }
      ] },
      { id: "CR-004", category: "Componente industrial", description: "Componente separado para reaproveitamento", mass: 6.2, origin: "Empresa ficticia C", receivedAt: "2026-11-02", classification: "Reaproveitamento de componentes", status: "Classificado", destination: null, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-11-02T09:00:00.000Z" }, { event: "Classificação", details: "Reaproveitamento de componentes", at: "2026-11-02T10:00:00.000Z" }
      ] },
      { id: "CR-005", category: "Outro", description: "Fonte de alimentação para avaliação", mass: 2.4, origin: "Ponto de coleta ficticio", receivedAt: "2026-11-01", classification: "", status: "Recebido", destination: null, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-11-01T13:00:00.000Z" }
      ] },
      { id: "CR-006", category: "Motor eletrico", description: "Rotor separado para reciclagem especializada", mass: 14.6, origin: "Industria parceira ficticia", receivedAt: "2026-10-30", classification: "Reciclagem especializada", status: "Encaminhado", destination: { place: "Centro de triagem parceiro ficticio", date: "2026-11-01" }, history: [
        { event: "Cadastro", details: "Material recebido e registrado", at: "2026-10-30T08:00:00.000Z" }, { event: "Classificação", details: "Reciclagem especializada", at: "2026-10-30T10:00:00.000Z" }, { event: "Encaminhamento", details: "Centro de triagem parceiro ficticio", at: "2026-11-01T09:00:00.000Z" }
      ] }
    ];
  }
  function readMaterials() {
    try {
      const saved = localStorage.getItem(KEY);
      if (saved !== null) return JSON.parse(saved);
      const demo = demoMaterials();
      localStorage.setItem(KEY, JSON.stringify(demo));
      return demo;
    } catch (error) { return []; }
  }
  function save() { localStorage.setItem(KEY, JSON.stringify(materials)); }
  function download(name, content, type) {
    const blob = new Blob([content], { type });
    const link = document.createElement("a");
    link.href = URL.createObjectURL(blob); link.download = name; link.click();
    setTimeout(() => URL.revokeObjectURL(link.href), 500);
  }
  function exportJson() {
    download("cicloraro-backup.json", JSON.stringify({ sistema: "CicloRaro", gerado_em: now(), dados_ficticios: true, materiais: materials }, null, 2), "application/json");
    showToast("Backup JSON exportado.");
  }
  function exportCsv() {
    const header = ["id", "categoria", "descricao", "massa_kg", "procedencia", "data_recebimento", "classificacao", "situacao", "destino", "data_encaminhamento"];
    const quote = (value) => `"${String(value ?? "").replace(/"/g, '""')}"`;
    const rows = materials.map((item) => [item.id, item.category, item.description, item.mass, item.origin, item.receivedAt, item.classification, item.status, item.destination?.place, item.destination?.date].map(quote).join(";"));
    download("cicloraro-materiais.csv", `\ufeff${header.join(";")}\n${rows.join("\n")}`, "text/csv;charset=utf-8");
    showToast("Lista CSV exportada.");
  }
  function resetDemo() {
    if (!window.confirm("Restaurar os seis registros fictícios? Os dados cadastrados nesta página serão substituídos.")) return;
    materials = demoMaterials(); save(); renderDashboard(); renderMaterials(); renderMaterialOptions(); renderReport(); renderHistoryOptions(); showToast("Base demonstrativa restaurada.");
  }
  function now() { return new Date().toISOString(); }
  function formatMass(value) { return Number(value).toLocaleString("pt-BR", { minimumFractionDigits: 3, maximumFractionDigits: 3 }); }
  function formatDate(value) { if (!value) return "—"; const [year, month, day] = value.split("-"); return `${day}/${month}/${year}`; }
  function showToast(message, error) { const toast = $("#toast"); toast.textContent = message; toast.className = `toast show${error ? " error" : ""}`; clearTimeout(showToast.timer); showToast.timer = setTimeout(() => { toast.className = "toast"; }, 3300); }
  function validText(value, max) { return value && value.trim() && value.length <= max && !/[|\r\n]/.test(value); }
  function validDate(value) { if (!/^\d{4}-\d{2}-\d{2}$/.test(value)) return false; const date = new Date(`${value}T00:00:00`); return date.getFullYear() >= 2000 && date.getFullYear() <= 2100 && date.toISOString().slice(0, 10) === value; }
  function find(id) { return materials.find((material) => material.id === id); }
  function event(material, type, details) { material.history.push({ event: type, details, at: now() }); }
  function navigate(view) {
    $$(".view").forEach((section) => section.classList.toggle("active", section.id === `view-${view}`));
    $$(".nav-item").forEach((button) => button.classList.toggle("active", button.dataset.view === view));
    const active = $(`#view-${view}`); $("#page-kicker").textContent = active ? active.querySelector(".eyebrow").textContent.split("·")[0].trim() : "VISÃO GERAL";
    if (view === "dashboard") renderDashboard(); if (view === "materials") renderMaterials(); if (view === "operations") renderMaterialOptions(); if (view === "reports") renderReport(); if (view === "history") renderHistoryOptions();
    window.scrollTo({ top: 0, behavior: "smooth" });
  }
  function statusClass(status) { return status === "Encaminhado" ? "purple" : status === "Aguardando destinacao" || status === "Em triagem" ? "orange" : status === "Classificado" ? "green" : ""; }
  function renderDashboard() {
    const total = materials.length, mass = materials.reduce((sum, item) => sum + Number(item.mass), 0);
    $("#metric-total").textContent = total; $("#metric-mass").innerHTML = `${formatMass(mass)} <em>kg</em>`;
    $("#metric-processing").textContent = materials.filter((item) => item.status !== "Encaminhado" && item.status !== "Recebido").length;
    $("#metric-sent").textContent = materials.filter((item) => item.status === "Encaminhado").length;
    $("#metric-sent-note").textContent = `${materials.filter((item) => item.status === "Encaminhado").length} destinações registradas`;
    const counts = Object.fromEntries(SITUATIONS.map((status) => [status, materials.filter((item) => item.status === status).length]));
    const chart = $("#status-chart"), colors = ["var(--green)", "var(--orange)", "var(--purple)", "#c9d1cc"];
    const shown = [["Ativos", counts.Recebido + counts["Em triagem"], "green"], ["Classificados", counts.Classificado + counts["Aguardando destinacao"], "orange"], ["Encaminhados", counts.Encaminhado, "purple"]];
    const totalForChart = total || 1, degrees = shown.map((item) => (item[1] / totalForChart) * 360); let start = 0; const segments = shown.map((item, index) => { const end = start + degrees[index]; const part = `${colors[index]} ${start}deg ${end}deg`; start = end; return part; });
    chart.innerHTML = `<div class="donut" style="background:conic-gradient(${segments.join(",")},#edf0ed ${start}deg 360deg)"><div>${total}<small>LOTES</small></div></div><div class="legend">${shown.map((item, index) => `<div class="legend-item"><span class="legend-dot ${item[2]}"></span>${item[0]}<b>${item[1]}</b></div>`).join("")}</div>`;
    const activities = materials.flatMap((item) => item.history.map((entry) => ({ ...entry, id: item.id }))).sort((a, b) => b.at.localeCompare(a.at)).slice(0, 4);
    $("#recent-list").innerHTML = activities.length ? activities.map((item) => `<div class="activity"><span class="activity-dot">✓</span><div class="activity-text"><strong>${escapeHtml(item.event)} · ${escapeHtml(item.id)}</strong><small>${escapeHtml(item.details)}</small></div><time>${formatDate(item.at.slice(0, 10))}</time></div>`).join("") : '<div class="empty-state">Nenhuma atividade registrada.</div>';
  }
  function renderMaterials() {
    const query = ($("#material-search")?.value || "").toLowerCase(), filter = $("#material-filter")?.value || "";
    const rows = materials.filter((item) => (!filter || item.status === filter) && (!query || `${item.id} ${item.category} ${item.status}`.toLowerCase().includes(query))).sort((a, b) => a.id.localeCompare(b.id));
    $("#materials-table").innerHTML = rows.map((item) => `<tr><td>${escapeHtml(item.id)}</td><td>${escapeHtml(item.category)}</td><td>${formatMass(item.mass)} kg</td><td><span class="status-pill ${statusClass(item.status)}">${escapeHtml(item.status)}</span></td><td>${formatDate(item.receivedAt)}</td><td><button class="row-action" data-detail="${escapeHtml(item.id)}" title="Ver detalhes">→</button></td></tr>`).join("");
    $("#materials-empty").classList.toggle("hidden", rows.length > 0);
  }
  function renderMaterialOptions() {
    $$(".material-options").forEach((select) => { const previous = select.value; select.innerHTML = '<option value="">Selecione um material</option>' + materials.slice().sort((a, b) => a.id.localeCompare(b.id)).map((item) => `<option value="${escapeHtml(item.id)}">${escapeHtml(item.id)} · ${escapeHtml(item.status)}</option>`).join(""); select.value = find(previous) ? previous : ""; });
  }
  function renderReport() {
    const by = currentReport === "CATEGORIA" ? "category" : "status", groups = {};
    materials.forEach((item) => { const key = item[by]; if (!groups[key]) groups[key] = { count: 0, mass: 0 }; groups[key].count++; groups[key].mass += Number(item.mass); });
    const values = Object.entries(groups).sort((a, b) => a[0].localeCompare(b[0])), max = Math.max(...values.map((entry) => entry[1].mass), 1), totalMass = materials.reduce((sum, item) => sum + Number(item.mass), 0);
    $("#report-eyebrow").textContent = `RELATÓRIO POR ${currentReport === "CATEGORIA" ? "CATEGORIA" : "SITUAÇÃO"}`; $("#report-title").textContent = currentReport === "CATEGORIA" ? "Distribuição dos materiais" : "Fluxo operacional"; $("#report-total").textContent = `${values.length} grupos`;
    $("#report-content").innerHTML = values.length ? `<div>${values.map(([name, value]) => `<div class="report-row"><span>${escapeHtml(name)}</span><div class="report-bar-wrap"><div class="report-bar" style="width:${Math.max(4, value.mass / max * 100)}%"></div></div><strong>${value.count} lote${value.count === 1 ? "" : "s"}</strong><small>${formatMass(value.mass)} kg</small></div>`).join("")}</div><div class="report-summary"><div><strong>${materials.length}</strong><small>materiais</small></div><div><strong>${formatMass(totalMass)}</strong><small>kg catalogados</small></div></div>` : '<div class="empty-state">Cadastre materiais para gerar este relatório.</div>';
    $$(".report-tab").forEach((tab) => tab.classList.toggle("active", tab.dataset.report === currentReport));
  }
  function renderHistoryOptions() {
    const select = $("#history-material"), previous = select.value; select.innerHTML = '<option value="">Selecione</option>' + materials.slice().sort((a, b) => a.id.localeCompare(b.id)).map((item) => `<option value="${escapeHtml(item.id)}">${escapeHtml(item.id)}</option>`).join(""); select.value = find(previous) ? previous : (materials[0]?.id || ""); renderHistory();
  }
  function renderHistory() {
    const item = find($("#history-material").value), content = $("#history-content"); if (!item) { content.innerHTML = '<div class="empty-state">Cadastre um material para consultar seu histórico.</div>'; return; }
    content.innerHTML = `<div class="panel-heading"><div><p class="eyebrow">LINHA DO TEMPO</p><h2>${escapeHtml(item.id)} · ${escapeHtml(item.category)}</h2></div><span class="status-pill ${statusClass(item.status)}">${escapeHtml(item.status)}</span></div><div class="timeline">${item.history.slice().reverse().map((entry) => `<div class="timeline-item"><span class="timeline-dot"></span><time>${formatDate(entry.at.slice(0, 10))}</time><strong>${escapeHtml(entry.event)}</strong><small>${escapeHtml(entry.details)}</small></div>`).join("")}</div>`;
  }
  function openDetail(id) {
    const item = find(id); if (!item) return; $("#detail-content").innerHTML = `<p class="eyebrow">DETALHES DO MATERIAL</p><h2>${escapeHtml(item.id)}</h2><span class="status-pill ${statusClass(item.status)}">${escapeHtml(item.status)}</span><div class="detail-grid"><div><small>CATEGORIA</small><strong>${escapeHtml(item.category)}</strong></div><div><small>MASSA</small><strong>${formatMass(item.mass)} kg</strong></div><div><small>DESCRIÇÃO</small><strong>${escapeHtml(item.description)}</strong></div><div><small>PROCEDÊNCIA</small><strong>${escapeHtml(item.origin)}</strong></div><div><small>RECEBIMENTO</small><strong>${formatDate(item.receivedAt)}</strong></div><div><small>CLASSIFICAÇÃO</small><strong>${escapeHtml(item.classification || "—")}</strong></div><div><small>DESTINO</small><strong>${escapeHtml(item.destination?.place || "—")}</strong></div><div><small>DATA DE ENCAMINHAMENTO</small><strong>${formatDate(item.destination?.date)}</strong></div></div>`; $("#detail-dialog").showModal(); }
  function register(form) {
    const data = Object.fromEntries(new FormData(form).entries()), mass = Number(data.massa);
    if (!validText(data.id, 30) || !CATEGORIES.includes(data.categoria) || !validText(data.descricao, 150) || !validText(data.procedencia, 120) || !validDate(data.data) || !Number.isFinite(mass) || mass < 0 || mass > 1000000000) return showToast("Dados do cadastro inválidos ou incompletos.", true);
    if (find(data.id)) return showToast("Identificador já cadastrado.", true);
    const item = { id: data.id.trim(), category: data.categoria, description: data.descricao.trim(), mass, origin: data.procedencia.trim(), receivedAt: data.data, classification: "", status: "Recebido", destination: null, history: [] };
    event(item, "Cadastro", "Material recebido e registrado"); materials.push(item); save(); form.reset(); showToast(`Material ${item.id} cadastrado com sucesso.`); renderDashboard(); renderMaterials(); renderMaterialOptions(); renderReport(); renderHistoryOptions();
  }
  function classify(form) {
    const data = Object.fromEntries(new FormData(form).entries()), item = find(data.id); if (!item) return showToast("Material não encontrado.", true); if (!CLASSIFICATIONS.includes(data.classificacao)) return showToast("Classificação inválida.", true); if (item.status === "Encaminhado") return showToast("Material já encaminhado.", true); item.classification = data.classificacao; item.status = "Classificado"; event(item, "Classificação", data.classificacao); save(); showToast("Material classificado."); form.reset(); renderMaterialOptions(); renderDashboard(); renderMaterials(); renderReport(); renderHistoryOptions();
  }
  function updateStatus(form) {
    const data = Object.fromEntries(new FormData(form).entries()), item = find(data.id); if (!item) return showToast("Material não encontrado.", true); if (!["Em triagem", "Aguardando destinacao"].includes(data.situacao)) return showToast("Situação inválida.", true); if (item.status === "Encaminhado") return showToast("Material já encaminhado.", true); if (data.situacao === "Aguardando destinacao" && !item.classification) return showToast("Classifique o material antes dessa etapa.", true); item.status = data.situacao; event(item, "Situação", data.situacao); save(); showToast("Situação atualizada."); form.reset(); renderMaterialOptions(); renderDashboard(); renderMaterials(); renderReport(); renderHistoryOptions();
  }
  function send(form) {
    const data = Object.fromEntries(new FormData(form).entries()), item = find(data.id); if (!item) return showToast("Material não encontrado.", true); if (!validText(data.destino, 120) || !validDate(data.data)) return showToast("Destino ou data inválidos.", true); if (!item.classification) return showToast("Classifique antes de encaminhar.", true); if (item.status === "Encaminhado") return showToast("Material já encaminhado.", true); if (data.data < item.receivedAt) return showToast("Data anterior ao recebimento.", true); item.destination = { place: data.destino.trim(), date: data.data }; item.status = "Encaminhado"; event(item, "Encaminhamento", data.destino.trim()); save(); showToast("Encaminhamento registrado."); form.reset(); renderMaterialOptions(); renderDashboard(); renderMaterials(); renderReport(); renderHistoryOptions();
  }
  $$(".nav-item,[data-view]").forEach((button) => button.addEventListener("click", (event) => { const view = event.currentTarget.dataset.view; if (view) navigate(view); }));
  $("#register-form").addEventListener("submit", (event) => { event.preventDefault(); register(event.currentTarget); });
  $("#class-form").addEventListener("submit", (event) => { event.preventDefault(); classify(event.currentTarget); });
  $("#status-form").addEventListener("submit", (event) => { event.preventDefault(); updateStatus(event.currentTarget); });
  $("#dest-form").addEventListener("submit", (event) => { event.preventDefault(); send(event.currentTarget); });
  $("#material-search").addEventListener("input", renderMaterials); $("#material-filter").addEventListener("change", renderMaterials); $("#history-material").addEventListener("change", renderHistory);
  $$(".report-tab").forEach((tab) => tab.addEventListener("click", () => { currentReport = tab.dataset.report; renderReport(); }));
  document.addEventListener("click", (event) => { const button = event.target.closest("[data-detail]"); if (button) openDetail(button.dataset.detail); });
  $(".dialog-close").addEventListener("click", () => $("#detail-dialog").close());
  $("#export-json").addEventListener("click", exportJson); $("#export-csv").addEventListener("click", exportCsv); $("#reset-demo").addEventListener("click", resetDemo);
  $("#theme-toggle").addEventListener("click", () => { document.body.classList.toggle("warm-theme"); localStorage.setItem("cicloraro_theme", document.body.classList.contains("warm-theme") ? "warm" : "green"); });
  if (localStorage.getItem("cicloraro_theme") === "warm") document.body.classList.add("warm-theme");
  $("#today-label").textContent = new Intl.DateTimeFormat("pt-BR", { day: "2-digit", month: "short", year: "numeric" }).format(new Date()).replace(".", "").toUpperCase();
  document.querySelector('input[name="data"]').value = new Date().toISOString().slice(0, 10); document.querySelector('#dest-form input[name="data"]').value = new Date().toISOString().slice(0, 10);
  renderDashboard(); renderMaterials(); renderMaterialOptions(); renderReport(); renderHistoryOptions();
})();
