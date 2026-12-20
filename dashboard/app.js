(() => {
  "use strict";

  const STORAGE_KEY_URL = "solar_tracker_esp_url";
  const DEFAULT_ESP_URL = "http://solar-tracker.local";
  const POLL_INTERVAL_MS = 1500;
  const FETCH_TIMEOUT_MS = 2500;
  const CONTROL_DEBOUNCE_MS = 140;
  const CONTROL_HOLD_MS = 2000;
  const MAX_HISTORY_POINTS = 60;
  const GAUGE_ARC_LENGTH = Math.PI * 70;

  const isHostedOnEsp32 = Boolean(window.__ESP32_EMBEDDED__) || (
    (window.location.protocol === "http:" || window.location.protocol === "https:") &&
    window.location.hostname !== "localhost" &&
    window.location.hostname !== "127.0.0.1" &&
    (window.location.port === "" || window.location.port === "80")
  );

  const state = {
    espUrl: isHostedOnEsp32 ? window.location.origin : DEFAULT_ESP_URL,
    demoMode: false,
    demoPreset: "sunny",
    demoTick: 0,
    demoManualMode: false,
    demoAngleH: 108,
    demoAngleV: 64,
    pollingPaused: false,
    pollTimerId: null,
    pollInFlight: false,
    activeFetchController: null,
    consecutiveErrors: 0,
    lastTemp: null,
    manualMode: false,
    angleH: 90,
    angleV: 90,
    isDraggingH: false,
    isDraggingV: false,
    controlHoldUntil: 0,
    controlDebounceTimer: null,
    lastSentControl: { manualMode: null, angleH: null, angleV: null },
    forecastData: [0, 0, 0, 0, 0, 0],
    forecastAiReady: false,
    forecastHoverIdx: null,
    telemetryHoverIdx: null,
    visibleSeries: {
      temperature: true,
      humidity: true,
      airQualityRaw: true
    },
    history: {
      labels: [],
      temperature: [],
      humidity: [],
      airQualityRaw: []
    }
  };

  const dom = {};

  function cacheDom() {
    const ids = [
      "connectionForm", "espAddressInput", "connectBtn", "demoToggleBtn", "demoBtnLabel",
      "connectionBadge", "connectionStatusText", "rssiBars", "rssiValue",
      "deviceIpValue", "uptimeValue", "lastUpdateValue",
      "noticeBanner", "noticeText", "noticeActions", "demoBar",
      "kpiTemp", "kpiTempDelta", "kpiHumidity", "barHumidity",
      "kpiAirRaw", "barAirRaw", "kpiRain", "kpiRainState",
      "kpiLdr", "barLdr", "weatherStateBadge", "weatherSymbol", "weatherStateText", "weatherHint",
      "aiReadyChip", "airQualityBadge", "airQualityNote",
      "historyReadyBadge", "warmupCountText", "warmupSegments", "warmupNote",
      "forecastSummary", "forecastChart", "forecastCards",
      "manualModeToggle", "modeLabel",
      "gaugeFillH", "gaugeNeedleH", "gaugeValH",
      "gaugeFillV", "gaugeNeedleV", "gaugeValV",
      "solarPanelPreview", "panelPreviewCoords",
      "manualControlsBox", "controlsHint", "controlSyncBadge",
      "sliderH", "sliderV", "sliderValH", "sliderValV", "centerServosBtn",
      "historyCountText", "seriesToggles", "pausePollingBtn", "clearHistoryBtn",
      "telemetryChart"
    ];
    for (const id of ids) {
      dom[id] = document.getElementById(id);
    }
  }

  function normalizeBaseUrl(rawValue) {
    let url = (rawValue || "").trim();
    if (!url) {
      return isHostedOnEsp32 ? window.location.origin : DEFAULT_ESP_URL;
    }
    if (!/^https?:\/\//i.test(url)) {
      url = "http://" + url;
    }
    url = url.replace(/\/+(api\/(data|control))?\/?$/i, "");
    url = url.replace(/\/+$/, "");
    return url || DEFAULT_ESP_URL;
  }

  function clamp(num, min, max) {
    return Math.min(max, Math.max(min, num));
  }

  function formatTime(date) {
    return date.toLocaleTimeString([], { hour12: false, hour: "2-digit", minute: "2-digit", second: "2-digit" });
  }

  function formatUptime(totalSec) {
    const sec = Math.max(0, Math.floor(Number(totalSec) || 0));
    const h = Math.floor(sec / 3600);
    const m = Math.floor((sec % 3600) / 60);
    const s = sec % 60;
    return [h, m, s].map((v) => String(v).padStart(2, "0")).join(":");
  }

  function getRssiLevel(rssi) {
    if (!rssi || rssi === 0) return { level: 0, label: "--" };
    if (rssi >= -55) return { level: 4, label: "Excellent" };
    if (rssi >= -67) return { level: 3, label: "Good" };
    if (rssi >= -78) return { level: 2, label: "Fair" };
    return { level: 1, label: "Weak" };
  }

  function escapeHtml(text) {
    return String(text)
      .replace(/&/g, "&amp;")
      .replace(/</g, "&lt;")
      .replace(/>/g, "&gt;")
      .replace(/"/g, "&quot;");
  }

  /* ---------- Lightweight Zero-Dependency Canvas Charts ---------- */
  function prepareCanvas(canvas) {
    if (!canvas) return null;
    const rect = canvas.getBoundingClientRect();
    const width = Math.max(1, Math.floor(rect.width));
    const height = Math.max(1, Math.floor(rect.height));
    const dpr = Math.min(window.devicePixelRatio || 1, 2);
    if (canvas.width !== Math.round(width * dpr) || canvas.height !== Math.round(height * dpr)) {
      canvas.width = Math.round(width * dpr);
      canvas.height = Math.round(height * dpr);
    }
    const ctx = canvas.getContext("2d");
    ctx.setTransform(dpr, 0, 0, dpr, 0, 0);
    ctx.clearRect(0, 0, width, height);
    return { ctx, width, height };
  }

  function drawRoundedRect(ctx, x, y, w, h, r) {
    const radius = Math.min(r, w / 2, h / 2);
    ctx.beginPath();
    ctx.moveTo(x + radius, y);
    ctx.arcTo(x + w, y, x + w, y + h, radius);
    ctx.arcTo(x + w, y + h, x, y + h, radius);
    ctx.arcTo(x, y + h, x, y, radius);
    ctx.arcTo(x, y, x + w, y, radius);
    ctx.closePath();
  }

  function drawSmoothCurve(ctx, pts) {
    if (pts.length === 0) return;
    ctx.moveTo(pts[0].x, pts[0].y);
    if (pts.length === 1) return;
    for (let i = 0; i < pts.length - 1; i++) {
      const p0 = pts[Math.max(0, i - 1)];
      const p1 = pts[i];
      const p2 = pts[i + 1];
      const p3 = pts[Math.min(pts.length - 1, i + 2)];
      const cp1x = p1.x + (p2.x - p0.x) / 6;
      const cp1y = p1.y + (p2.y - p0.y) / 6;
      const cp2x = p2.x - (p3.x - p1.x) / 6;
      const cp2y = p2.y - (p3.y - p1.y) / 6;
      ctx.bezierCurveTo(cp1x, cp1y, cp2x, cp2y, p2.x, p2.y);
    }
  }

  function computeRange(values, minPad, fallbackMin, fallbackMax) {
    if (!values.length) return { min: fallbackMin, max: fallbackMax };
    let lo = Math.min(...values);
    let hi = Math.max(...values);
    if (lo === hi) {
      lo -= minPad;
      hi += minPad;
    } else {
      const pad = Math.max((hi - lo) * 0.18, minPad * 0.5);
      lo -= pad;
      hi += pad;
    }
    return { min: lo, max: hi };
  }

  function drawForecastChart() {
    const surface = prepareCanvas(dom.forecastChart);
    if (!surface) return;
    const { ctx, width, height } = surface;
    const pad = { top: 24, right: 18, bottom: 26, left: 38 };
    const plotW = Math.max(20, width - pad.left - pad.right);
    const plotH = Math.max(20, height - pad.top - pad.bottom);
    const labels = ["+1h", "+2h", "+3h", "+4h", "+5h", "+6h"];

    ctx.font = '11px "JetBrains Mono", Consolas, monospace';

    if (!state.forecastAiReady) {
      for (let i = 0; i <= 3; i++) {
        const y = pad.top + (plotH * i) / 3;
        ctx.strokeStyle = "rgba(148, 163, 184, 0.10)";
        ctx.beginPath();
        ctx.moveTo(pad.left, y);
        ctx.lineTo(pad.left + plotW, y);
        ctx.stroke();
      }
      ctx.fillStyle = "#64748b";
      ctx.textAlign = "center";
      ctx.textBaseline = "middle";
      ctx.font = '12px "Inter", "Segoe UI", system-ui, sans-serif';
      ctx.fillText("Waiting for valid DHT11 readings...", pad.left + plotW / 2, pad.top + plotH / 2);
      return;
    }

    const values = state.forecastData;
    const { min, max } = computeRange(values, 1.8, 15, 35);
    const span = Math.max(0.5, max - min);

    const gridSteps = 4;
    for (let i = 0; i <= gridSteps; i++) {
      const ratio = i / gridSteps;
      const y = pad.top + plotH * ratio;
      const val = max - span * ratio;
      ctx.strokeStyle = "rgba(148, 163, 184, 0.11)";
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(pad.left, y);
      ctx.lineTo(pad.left + plotW, y);
      ctx.stroke();

      ctx.fillStyle = "#94a3b8";
      ctx.textAlign = "right";
      ctx.textBaseline = "middle";
      ctx.fillText(`${val.toFixed(0)}°`, pad.left - 7, y);
    }

    const pts = values.map((v, idx) => ({
      x: pad.left + (plotW * idx) / 5,
      y: pad.top + ((max - v) / span) * plotH,
      val: v,
      label: labels[idx]
    }));

    // Gradient fill
    const grad = ctx.createLinearGradient(0, pad.top, 0, pad.top + plotH);
    grad.addColorStop(0, "rgba(56, 189, 248, 0.34)");
    grad.addColorStop(1, "rgba(56, 189, 248, 0.0)");
    ctx.beginPath();
    drawSmoothCurve(ctx, pts);
    ctx.lineTo(pts[pts.length - 1].x, pad.top + plotH);
    ctx.lineTo(pts[0].x, pad.top + plotH);
    ctx.closePath();
    ctx.fillStyle = grad;
    ctx.fill();

    // Curve stroke
    ctx.beginPath();
    drawSmoothCurve(ctx, pts);
    ctx.strokeStyle = "#38bdf8";
    ctx.lineWidth = 2.5;
    ctx.stroke();

    // X labels, points, and inline temperature readouts
    pts.forEach((pt, idx) => {
      const isHovered = state.forecastHoverIdx === idx;
      ctx.fillStyle = "#94a3b8";
      ctx.textAlign = "center";
      ctx.textBaseline = "top";
      ctx.font = '11px "JetBrains Mono", Consolas, monospace';
      ctx.fillText(pt.label, pt.x, pad.top + plotH + 7);

      ctx.beginPath();
      ctx.arc(pt.x, pt.y, isHovered ? 6 : 4, 0, Math.PI * 2);
      ctx.fillStyle = "#0f172a";
      ctx.fill();
      ctx.lineWidth = isHovered ? 3 : 2;
      ctx.strokeStyle = isHovered ? "#f8fafc" : "#38bdf8";
      ctx.stroke();

      ctx.fillStyle = isHovered ? "#ffffff" : "#bae6fd";
      ctx.textBaseline = "bottom";
      ctx.font = 'bold 11px "JetBrains Mono", Consolas, monospace';
      ctx.fillText(`${pt.val.toFixed(1)}°`, pt.x, Math.max(12, pt.y - 8));
    });
  }

  function drawTelemetryChart() {
    const surface = prepareCanvas(dom.telemetryChart);
    if (!surface) return;
    const { ctx, width, height } = surface;
    const pad = { top: 18, right: 48, bottom: 26, left: 42 };
    const plotW = Math.max(20, width - pad.left - pad.right);
    const plotH = Math.max(20, height - pad.top - pad.bottom);

    const n = state.history.labels.length;
    if (n === 0) {
      for (let i = 0; i <= 4; i++) {
        const y = pad.top + (plotH * i) / 4;
        ctx.strokeStyle = "rgba(148, 163, 184, 0.10)";
        ctx.beginPath();
        ctx.moveTo(pad.left, y);
        ctx.lineTo(pad.left + plotW, y);
        ctx.stroke();
      }
      ctx.fillStyle = "#64748b";
      ctx.textAlign = "center";
      ctx.textBaseline = "middle";
      ctx.font = '12px "Inter", "Segoe UI", system-ui, sans-serif';
      ctx.fillText("Waiting for telemetry points...", pad.left + plotW / 2, pad.top + plotH / 2);
      return;
    }

    const leftVals = [];
    if (state.visibleSeries.temperature) leftVals.push(...state.history.temperature);
    if (state.visibleSeries.humidity) leftVals.push(...state.history.humidity);
    const leftRange = computeRange(leftVals, 5, 10, 80);
    const leftSpan = Math.max(1, leftRange.max - leftRange.min);

    const airVals = state.visibleSeries.airQualityRaw ? state.history.airQualityRaw : [];
    const airRange = computeRange(airVals, 120, 400, 2400);
    const airSpan = Math.max(10, airRange.max - airRange.min);

    ctx.font = '10.5px "JetBrains Mono", Consolas, monospace';
    const gridSteps = 4;
    for (let i = 0; i <= gridSteps; i++) {
      const ratio = i / gridSteps;
      const y = pad.top + plotH * ratio;
      ctx.strokeStyle = "rgba(148, 163, 184, 0.10)";
      ctx.lineWidth = 1;
      ctx.beginPath();
      ctx.moveTo(pad.left, y);
      ctx.lineTo(pad.left + plotW, y);
      ctx.stroke();

      if (leftVals.length) {
        const lv = leftRange.max - leftSpan * ratio;
        ctx.fillStyle = "#94a3b8";
        ctx.textAlign = "right";
        ctx.textBaseline = "middle";
        ctx.fillText(lv.toFixed(0), pad.left - 6, y);
      }

      if (airVals.length) {
        const rv = airRange.max - airSpan * ratio;
        ctx.fillStyle = "#c084fc";
        ctx.textAlign = "left";
        ctx.textBaseline = "middle";
        ctx.fillText(String(Math.round(rv)), pad.left + plotW + 6, y);
      }
    }

    const getX = (idx) => (n === 1 ? pad.left + plotW / 2 : pad.left + (plotW * idx) / (n - 1));

    function plotSeries(values, rangeMin, rangeSpan, color) {
      const pts = values.map((v, idx) => ({
        x: getX(idx),
        y: pad.top + ((rangeMin + rangeSpan - v) / rangeSpan) * plotH
      }));
      ctx.beginPath();
      if (pts.length === 1) {
        ctx.arc(pts[0].x, pts[0].y, 3.5, 0, Math.PI * 2);
        ctx.fillStyle = color;
        ctx.fill();
      } else {
        ctx.moveTo(pts[0].x, pts[0].y);
        for (let i = 1; i < pts.length; i++) {
          ctx.lineTo(pts[i].x, pts[i].y);
        }
        ctx.strokeStyle = color;
        ctx.lineWidth = 2;
        ctx.lineJoin = "round";
        ctx.stroke();
      }
      return pts;
    }

    const plotted = [];
    if (state.visibleSeries.temperature) {
      plotted.push({
        label: "Temp",
        unit: "°C",
        color: "#fb923c",
        values: state.history.temperature,
        pts: plotSeries(state.history.temperature, leftRange.min, leftSpan, "#fb923c")
      });
    }
    if (state.visibleSeries.humidity) {
      plotted.push({
        label: "Hum",
        unit: "%",
        color: "#38bdf8",
        values: state.history.humidity,
        pts: plotSeries(state.history.humidity, leftRange.min, leftSpan, "#38bdf8")
      });
    }
    if (state.visibleSeries.airQualityRaw) {
      plotted.push({
        label: "Air",
        unit: "raw",
        color: "#a855f7",
        values: state.history.airQualityRaw,
        pts: plotSeries(state.history.airQualityRaw, airRange.min, airSpan, "#a855f7")
      });
    }

    // X-axis timestamp ticks (up to 4 cleanly spaced labels)
    ctx.fillStyle = "#94a3b8";
    ctx.textBaseline = "top";
    const tickCount = Math.min(n, width < 480 ? 3 : 5);
    const shown = new Set();
    for (let t = 0; t < tickCount; t++) {
      const idx = tickCount === 1 ? 0 : Math.round((t * (n - 1)) / (tickCount - 1));
      if (shown.has(idx)) continue;
      shown.add(idx);
      const x = getX(idx);
      ctx.textAlign = idx === 0 ? "left" : idx === n - 1 ? "right" : "center";
      ctx.fillText(state.history.labels[idx], x, pad.top + plotH + 7);
    }

    // Interactive hover / touch crosshair & tooltip
    if (state.telemetryHoverIdx !== null && state.telemetryHoverIdx >= 0 && state.telemetryHoverIdx < n && plotted.length) {
      const idx = state.telemetryHoverIdx;
      const hx = getX(idx);

      ctx.strokeStyle = "rgba(226, 232, 240, 0.32)";
      ctx.lineWidth = 1;
      ctx.setLineDash([4, 3]);
      ctx.beginPath();
      ctx.moveTo(hx, pad.top);
      ctx.lineTo(hx, pad.top + plotH);
      ctx.stroke();
      ctx.setLineDash([]);

      plotted.forEach((s) => {
        const pt = s.pts[idx];
        ctx.beginPath();
        ctx.arc(pt.x, pt.y, 4.5, 0, Math.PI * 2);
        ctx.fillStyle = "#0f172a";
        ctx.fill();
        ctx.lineWidth = 2.5;
        ctx.strokeStyle = s.color;
        ctx.stroke();
      });

      const lines = [state.history.labels[idx]];
      plotted.forEach((s) => {
        const v = s.values[idx];
        const formatted = s.unit === "raw" ? String(Math.round(v)) : v.toFixed(1);
        lines.push(`${s.label}: ${formatted} ${s.unit}`);
      });

      ctx.font = '11px "JetBrains Mono", Consolas, monospace';
      const boxW = Math.max(...lines.map((l) => ctx.measureText(l).width)) + 18;
      const boxH = lines.length * 16 + 12;
      const boxX = hx > width * 0.6 ? Math.max(pad.left, hx - boxW - 10) : Math.min(width - pad.right - boxW, hx + 10);
      const boxY = pad.top + 6;

      drawRoundedRect(ctx, boxX, boxY, boxW, boxH, 8);
      ctx.fillStyle = "rgba(15, 23, 42, 0.94)";
      ctx.fill();
      ctx.strokeStyle = "rgba(148, 163, 184, 0.35)";
      ctx.lineWidth = 1;
      ctx.stroke();

      lines.forEach((line, li) => {
        ctx.fillStyle = li === 0 ? "#cbd5e1" : plotted[li - 1].color;
        ctx.textAlign = "left";
        ctx.textBaseline = "top";
        ctx.fillText(line, boxX + 9, boxY + 7 + li * 16);
      });
    }
  }

  function wireCanvasPointer(canvas, getCount, padLeft, padRight, setHoverIdx, redraw) {
    if (!canvas) return;
    const handleMove = (event) => {
      const count = getCount();
      if (count <= 0) return;
      const rect = canvas.getBoundingClientRect();
      const plotW = Math.max(1, rect.width - padLeft - padRight);
      const relX = clamp(event.clientX - rect.left - padLeft, 0, plotW);
      const idx = count === 1 ? 0 : Math.round((relX / plotW) * (count - 1));
      setHoverIdx(idx);
      redraw();
    };
    const handleLeave = () => {
      setHoverIdx(null);
      redraw();
    };
    canvas.addEventListener("pointerdown", handleMove);
    canvas.addEventListener("pointermove", handleMove);
    canvas.addEventListener("pointerleave", handleLeave);
    canvas.addEventListener("pointercancel", handleLeave);
  }

  function initCharts() {
    wireCanvasPointer(
      dom.forecastChart,
      () => (state.forecastAiReady ? 6 : 0),
      38,
      18,
      (idx) => { state.forecastHoverIdx = idx; },
      drawForecastChart
    );
    wireCanvasPointer(
      dom.telemetryChart,
      () => state.history.labels.length,
      42,
      48,
      (idx) => { state.telemetryHoverIdx = idx; },
      drawTelemetryChart
    );

    const redrawAll = () => {
      drawForecastChart();
      drawTelemetryChart();
    };

    if (typeof window.ResizeObserver !== "undefined") {
      const observer = new ResizeObserver(redrawAll);
      observer.observe(dom.forecastChart.parentElement);
      observer.observe(dom.telemetryChart.parentElement);
    } else {
      window.addEventListener("resize", redrawAll);
    }
  }

  /* ---------- Connection & Notice Banner ---------- */
  function setConnectionStatus(status) {
    dom.connectionBadge.classList.remove("is-connected", "is-disconnected", "is-demo");
    if (status === "demo") {
      dom.connectionBadge.classList.add("is-demo");
      dom.connectionStatusText.textContent = "Demo Mode";
    } else if (status === "connected") {
      dom.connectionBadge.classList.add("is-connected");
      dom.connectionStatusText.textContent = "Connected";
    } else {
      dom.connectionBadge.classList.add("is-disconnected");
      dom.connectionStatusText.textContent = "Disconnected";
    }
  }

  function showNotice(htmlText, showDemoAction = false) {
    dom.noticeText.innerHTML = htmlText;
    dom.noticeActions.innerHTML = "";
    if (showDemoAction && !state.demoMode) {
      const btn = document.createElement("button");
      btn.type = "button";
      btn.className = "btn btn-secondary btn-sm";
      btn.textContent = "Switch to Demo Mode";
      btn.addEventListener("click", () => setDemoMode(true));
      dom.noticeActions.appendChild(btn);
    }
    dom.noticeBanner.classList.remove("hidden");
  }

  function hideNotice() {
    dom.noticeBanner.classList.add("hidden");
  }

  /* ---------- UI Rendering ---------- */
  function renderWeatherBadge(weatherState) {
    const badge = dom.weatherStateBadge;
    badge.classList.remove("state-clear", "state-raining", "state-wiped", "state-drying", "state-manual");

    const text = weatherState || "Clear";
    dom.weatherStateText.textContent = text;

    if (text === "Raining") {
      badge.classList.add("state-raining");
      dom.weatherSymbol.innerHTML = "&#127783;";
      dom.weatherHint.textContent = "Rain sensor triggered (> 5 raw)";
    } else if (text === "Wiped") {
      badge.classList.add("state-wiped");
      dom.weatherSymbol.innerHTML = "&#10024;";
      dom.weatherHint.textContent = "Rain stopped; surface cleared";
    } else if (text === "Coming Rain / Drying") {
      badge.classList.add("state-drying");
      dom.weatherSymbol.innerHTML = "&#127781;";
      dom.weatherHint.textContent = "High humidity (> 85%) detected";
    } else if (text === "Manual Mode") {
      badge.classList.add("state-manual");
      dom.weatherSymbol.innerHTML = "&#127899;";
      dom.weatherHint.textContent = "Manual servo override active";
    } else {
      badge.classList.add("state-clear");
      dom.weatherSymbol.innerHTML = "&#9728;";
      dom.weatherHint.textContent = "Optimal solar tracking weather";
    }
  }

  function renderAirQualityBadge(airClass, aiReady) {
    const badge = dom.airQualityBadge;
    badge.classList.remove("aq-good", "aq-moderate", "aq-unhealthy", "aq-hazardous", "aq-waiting");

    if (!aiReady || airClass === "Waiting for sensors") {
      badge.classList.add("aq-waiting");
      badge.textContent = "Waiting for sensors";
      dom.aiReadyChip.className = "chip chip-warn";
      dom.aiReadyChip.textContent = "Warming Sensors";
      dom.airQualityNote.textContent = "Waiting for valid DHT11 & MQ135 readings.";
      return;
    }

    dom.aiReadyChip.className = "chip chip-ok";
    dom.aiReadyChip.textContent = "AI Active";

    const normalized = String(airClass || "Unknown");
    badge.textContent = normalized;

    if (normalized === "Good") {
      badge.classList.add("aq-good");
      dom.airQualityNote.textContent = "Clean ambient air detected by TinyML Decision Tree.";
    } else if (normalized === "Moderate") {
      badge.classList.add("aq-moderate");
      dom.airQualityNote.textContent = "Moderate gas/particulate concentration detected.";
    } else if (normalized === "Unhealthy") {
      badge.classList.add("aq-unhealthy");
      dom.airQualityNote.textContent = "Elevated pollutants detected. Consider ventilation.";
    } else if (normalized === "Hazardous") {
      badge.classList.add("aq-hazardous");
      dom.airQualityNote.textContent = "Critical MQ135 reading! High pollution level.";
    } else {
      badge.classList.add("aq-waiting");
      dom.airQualityNote.textContent = "TinyML classifier active.";
    }
  }

  function renderWarmupProgress(historyReady, pastHoursCount) {
    const count = clamp(Number(pastHoursCount) || 0, 0, 5);
    dom.warmupCountText.textContent = `${count} / 5`;

    const segments = dom.warmupSegments.querySelectorAll("span");
    segments.forEach((seg, idx) => {
      seg.classList.toggle("is-filled", idx < count);
    });

    if (historyReady) {
      dom.warmupSegments.classList.remove("is-warming");
      dom.historyReadyBadge.className = "chip chip-ok";
      dom.historyReadyBadge.textContent = "Fully Ready";
      dom.warmupNote.textContent = "All 5 prior hourly temperature & humidity lags collected.";
    } else {
      dom.warmupSegments.classList.add("is-warming");
      dom.historyReadyBadge.className = "chip chip-warn";
      dom.historyReadyBadge.textContent = "Warming Up";
      dom.warmupNote.textContent =
        `Bootstrapping missing lags (${5 - count} hour${5 - count === 1 ? "" : "s"} remaining for full accuracy).`;
    }
  }

  function renderForecast(forecastArr, currentTemp, aiReady) {
    const values = Array.isArray(forecastArr) && forecastArr.length === 6
      ? forecastArr.map((v) => Number(v))
      : [0, 0, 0, 0, 0, 0];

    state.forecastData = values;
    state.forecastAiReady = Boolean(aiReady);
    drawForecastChart();

    if (aiReady) {
      const minT = Math.min(...values);
      const maxT = Math.max(...values);
      dom.forecastSummary.textContent = `${minT.toFixed(1)}°C – ${maxT.toFixed(1)}°C`;
    } else {
      dom.forecastSummary.textContent = "Waiting for sensors";
    }

    dom.forecastCards.innerHTML = "";
    values.forEach((val, idx) => {
      const card = document.createElement("div");
      card.className = "forecast-hour-card";

      const hourEl = document.createElement("span");
      hourEl.className = "forecast-hour-label";
      hourEl.textContent = `+${idx + 1}h`;

      const tempEl = document.createElement("span");
      tempEl.className = "forecast-hour-temp mono";
      tempEl.textContent = aiReady ? `${val.toFixed(1)}°` : "--";

      const deltaEl = document.createElement("span");
      deltaEl.className = "forecast-hour-delta mono ";
      if (aiReady && Number.isFinite(currentTemp)) {
        const diff = val - currentTemp;
        if (Math.abs(diff) < 0.05) {
          deltaEl.classList.add("delta-flat");
          deltaEl.textContent = "0.0°";
        } else if (diff > 0) {
          deltaEl.classList.add("delta-up");
          deltaEl.textContent = `+${diff.toFixed(1)}°`;
        } else {
          deltaEl.classList.add("delta-down");
          deltaEl.textContent = `${diff.toFixed(1)}°`;
        }
      } else {
        deltaEl.classList.add("delta-flat");
        deltaEl.textContent = "--";
      }

      card.append(hourEl, tempEl, deltaEl);
      dom.forecastCards.appendChild(card);
    });
  }

  function renderServoGauges(angleH, angleV) {
    const h = clamp(Math.round(Number(angleH) || 0), 0, 180);
    const v = clamp(Math.round(Number(angleV) || 0), 0, 180);

    dom.gaugeValH.textContent = `${h}°`;
    dom.gaugeValV.textContent = `${v}°`;

    const offsetH = GAUGE_ARC_LENGTH * (1 - h / 180);
    const offsetV = GAUGE_ARC_LENGTH * (1 - v / 180);
    dom.gaugeFillH.style.strokeDashoffset = offsetH.toFixed(2);
    dom.gaugeFillV.style.strokeDashoffset = offsetV.toFixed(2);

    dom.gaugeNeedleH.style.transform = `rotate(${h - 90}deg)`;
    dom.gaugeNeedleV.style.transform = `rotate(${v - 90}deg)`;

    const yawDeg = ((h - 90) * 0.45).toFixed(1);
    const pitchDeg = ((90 - v) * 0.45).toFixed(1);
    dom.solarPanelPreview.style.transform = `rotateY(${yawDeg}deg) rotateX(${pitchDeg}deg)`;
    dom.panelPreviewCoords.textContent = `Azimuth ${h}° · Tilt ${v}°`;
  }

  function renderControlPanelState(manualMode, angleH, angleV, forceSliders = false) {
    state.manualMode = Boolean(manualMode);
    dom.manualModeToggle.checked = state.manualMode;
    dom.modeLabel.textContent = state.manualMode ? "Manual" : "Auto";

    dom.manualControlsBox.classList.toggle("is-locked", !state.manualMode);
    dom.sliderH.disabled = !state.manualMode;
    dom.sliderV.disabled = !state.manualMode;
    dom.centerServosBtn.disabled = !state.manualMode;

    dom.controlsHint.innerHTML = state.manualMode
      ? "<strong>Manual Mode Active:</strong> Drag sliders to position servos."
      : "Switch to <strong>Manual</strong> mode to move servos manually.";

    const h = clamp(Math.round(Number(angleH) || 0), 0, 180);
    const v = clamp(Math.round(Number(angleV) || 0), 0, 180);

    if (forceSliders || (!state.isDraggingH && Date.now() >= state.controlHoldUntil)) {
      state.angleH = h;
      dom.sliderH.value = String(h);
      dom.sliderValH.textContent = `${h}°`;
    }

    if (forceSliders || (!state.isDraggingV && Date.now() >= state.controlHoldUntil)) {
      state.angleV = v;
      dom.sliderV.value = String(v);
      dom.sliderValV.textContent = `${v}°`;
    }

    const displayH = Number(dom.sliderH.value);
    const displayV = Number(dom.sliderV.value);
    if (state.isDraggingH || state.isDraggingV || Date.now() < state.controlHoldUntil) {
      renderServoGauges(displayH, displayV);
    } else {
      renderServoGauges(h, v);
    }
  }

  function appendTelemetryPoint(temp, humidity, airRaw) {
    const timeLabel = formatTime(new Date());
    state.history.labels.push(timeLabel);
    state.history.temperature.push(Number(temp.toFixed(2)));
    state.history.humidity.push(Number(humidity.toFixed(1)));
    state.history.airQualityRaw.push(Math.round(airRaw));

    if (state.history.labels.length > MAX_HISTORY_POINTS) {
      state.history.labels.shift();
      state.history.temperature.shift();
      state.history.humidity.shift();
      state.history.airQualityRaw.shift();
    }

    dom.historyCountText.textContent = `${state.history.labels.length} / ${MAX_HISTORY_POINTS} points`;
    drawTelemetryChart();
  }

  function clearHistory() {
    state.history.labels = [];
    state.history.temperature = [];
    state.history.humidity = [];
    state.history.airQualityRaw = [];
    state.telemetryHoverIdx = null;
    dom.historyCountText.textContent = `0 / ${MAX_HISTORY_POINTS} points`;
    drawTelemetryChart();
  }

  function renderTelemetry(data) {
    const temp = Number(data.temperature) || 0;
    const hum = Number(data.humidity) || 0;
    const airRaw = Number(data.airQualityRaw) || 0;
    const rain = Number(data.rainLevel) || 0;
    const ldr = Number(data.ldrAvg) || 0;

    dom.kpiTemp.textContent = temp.toFixed(1);
    if (state.lastTemp !== null) {
      const delta = temp - state.lastTemp;
      if (Math.abs(delta) < 0.05) {
        dom.kpiTempDelta.textContent = "Steady vs previous";
      } else {
        dom.kpiTempDelta.textContent = `${delta > 0 ? "+" : ""}${delta.toFixed(1)}°C vs last read`;
      }
    }
    state.lastTemp = temp;

    dom.kpiHumidity.textContent = hum.toFixed(1);
    dom.barHumidity.style.width = `${clamp(hum, 0, 100)}%`;

    dom.kpiAirRaw.textContent = String(Math.round(airRaw));
    dom.barAirRaw.style.width = `${clamp((airRaw / 4095) * 100, 0, 100).toFixed(1)}%`;

    dom.kpiRain.textContent = String(Math.round(rain));
    dom.kpiRainState.textContent = rain > 5 ? "Wet / Rain detected" : "Dry surface";

    dom.kpiLdr.textContent = String(Math.round(ldr));
    dom.barLdr.style.width = `${clamp((ldr / 4095) * 100, 0, 100).toFixed(1)}%`;

    renderWeatherBadge(data.weatherState);
    renderAirQualityBadge(data.airQualityClass, Boolean(data.aiReady));
    renderWarmupProgress(Boolean(data.historyReady), data.pastHoursCount);
    renderForecast(data.tempForecast6h, temp, Boolean(data.aiReady));

    const preserveModeWhileHolding = Date.now() < state.controlHoldUntil;
    const targetMode = preserveModeWhileHolding ? state.manualMode : Boolean(data.manualMode);
    renderControlPanelState(targetMode, data.angleH, data.angleV);

    const rssi = Number(data.wifiRssi) || 0;
    const rssiInfo = getRssiLevel(rssi);
    dom.rssiBars.dataset.level = String(rssiInfo.level);
    dom.rssiValue.textContent = rssi !== 0 ? `${rssi} dBm (${rssiInfo.label})` : "-- dBm";
    dom.deviceIpValue.textContent = data.ipAddress || "--";
    dom.uptimeValue.textContent = formatUptime(data.uptimeSec);
    dom.lastUpdateValue.textContent = formatTime(new Date());

    appendTelemetryPoint(temp, hum, airRaw);
  }

  /* ---------- Demo Data Simulator ---------- */
  function generateDemoData() {
    state.demoTick += 1;
    const t = state.demoTick * 0.22;

    let baseTemp = 27.4 + Math.sin(t) * 0.8;
    let baseHum = 48.0 + Math.cos(t * 0.8) * 3.2;
    let baseAir = 960 + Math.round(Math.sin(t * 1.1) * 95);
    let rain = 0;
    let ldr = 3150 + Math.round(Math.sin(t * 0.6) * 180);
    let airClass = "Good";
    let weatherState = "Clear";

    if (state.demoPreset === "moderate") {
      baseTemp = 35.1 + Math.sin(t) * 0.6;
      baseHum = 56.5 + Math.cos(t) * 2.5;
      baseAir = 1520 + Math.round(Math.sin(t) * 110);
      ldr = 2780 + Math.round(Math.cos(t * 0.5) * 140);
      airClass = "Moderate";
    } else if (state.demoPreset === "rain") {
      baseTemp = 22.3 + Math.sin(t) * 0.4;
      baseHum = 88.5 + Math.cos(t * 0.7) * 2.2;
      baseAir = 1120 + Math.round(Math.sin(t) * 70);
      rain = 1840 + Math.round(Math.sin(t * 1.5) * 120);
      ldr = 890 + Math.round(Math.sin(t) * 60);
      airClass = "Good";
      weatherState = "Raining";
    } else if (state.demoPreset === "hazard") {
      baseTemp = 40.4 + Math.sin(t) * 0.7;
      baseHum = 62.0 + Math.cos(t) * 2.0;
      baseAir = 2760 + Math.round(Math.sin(t * 1.3) * 160);
      ldr = 2150 + Math.round(Math.cos(t) * 150);
      airClass = baseAir > 2489 ? "Hazardous" : "Unhealthy";
    }

    if (!state.demoManualMode) {
      state.demoAngleH = Math.round(95 + Math.sin(t * 0.4) * 35);
      state.demoAngleV = Math.round(68 + Math.cos(t * 0.35) * 22);
    } else if (weatherState === "Clear") {
      weatherState = "Manual Mode";
    }

    const pastHoursCount = Math.min(5, 2 + Math.floor(state.demoTick / 4));
    const historyReady = pastHoursCount >= 5;

    const forecast = [1, 2, 3, 4, 5, 6].map((h) => {
      const curve = Math.sin((h / 6) * Math.PI) * 2.1 - h * 0.15;
      return Number((baseTemp + curve).toFixed(2));
    });

    return {
      temperature: Number(baseTemp.toFixed(2)),
      humidity: Number(baseHum.toFixed(2)),
      airQualityRaw: baseAir,
      rainLevel: rain,
      ldrAvg: ldr,
      weatherState,
      manualMode: state.demoManualMode,
      angleH: state.demoAngleH,
      angleV: state.demoAngleV,
      aiReady: true,
      airQualityClass: airClass,
      tempForecast6h: forecast,
      historyReady,
      pastHoursCount,
      wifiRssi: -54 + Math.round(Math.sin(t) * 3),
      ipAddress: "192.168.1.50 (Demo)",
      uptimeSec: state.demoTick * 2 + 1240
    };
  }

  /* ---------- Network Polling & Control Requests ---------- */
  function stopActiveRequest() {
    if (state.activeFetchController) {
      state.activeFetchController.abort();
      state.activeFetchController = null;
    }
  }

  function scheduleNextPoll(delayMs = POLL_INTERVAL_MS) {
    if (state.pollTimerId !== null) {
      clearTimeout(state.pollTimerId);
    }
    state.pollTimerId = setTimeout(pollOnce, delayMs);
  }

  async function pollOnce() {
    if (state.pollingPaused) {
      scheduleNextPoll(POLL_INTERVAL_MS);
      return;
    }

    if (state.demoMode) {
      setConnectionStatus("demo");
      hideNotice();
      renderTelemetry(generateDemoData());
      scheduleNextPoll(POLL_INTERVAL_MS);
      return;
    }

    if (state.pollInFlight) {
      scheduleNextPoll(POLL_INTERVAL_MS);
      return;
    }

    state.pollInFlight = true;
    const controller = new AbortController();
    state.activeFetchController = controller;
    const timeoutId = setTimeout(() => controller.abort(), FETCH_TIMEOUT_MS);

    try {
      const res = await fetch(`${state.espUrl}/api/data`, {
        method: "GET",
        cache: "no-store",
        signal: controller.signal
      });
      if (!res.ok) {
        throw new Error(`HTTP ${res.status}`);
      }
      const data = await res.json();
      state.consecutiveErrors = 0;
      setConnectionStatus("connected");
      hideNotice();
      renderTelemetry(data);
    } catch (err) {
      if (err && err.name === "AbortError" && state.demoMode) {
        return;
      }
      state.consecutiveErrors += 1;
      setConnectionStatus("disconnected");

      if (window.location.protocol === "file:") {
        showNotice(
          `<strong>Tip:</strong> Opening <code>index.html</code> directly from disk (<code>file://</code>) can trigger browser CORS/network blocks. Double-click <code>start_dashboard.bat</code> or open your ESP32 IP directly in a browser.`,
          true
        );
      } else {
        showNotice(
          `Cannot reach ESP32 at <code>${escapeHtml(state.espUrl)}</code>. Verify both devices are on the same Wi-Fi/hotspot, or enter the ESP32 IP shown in Serial Monitor.`,
          true
        );
      }
    } finally {
      clearTimeout(timeoutId);
      if (state.activeFetchController === controller) {
        state.activeFetchController = null;
      }
      state.pollInFlight = false;
      scheduleNextPoll(POLL_INTERVAL_MS);
    }
  }

  function setSyncBadge(mode, text) {
    dom.controlSyncBadge.classList.remove("is-sending", "is-ok", "is-err");
    if (mode === "sending") dom.controlSyncBadge.classList.add("is-sending");
    if (mode === "ok") dom.controlSyncBadge.classList.add("is-ok");
    if (mode === "err") dom.controlSyncBadge.classList.add("is-err");
    dom.controlSyncBadge.textContent = text;
  }

  async function sendControlUpdate(payload) {
    state.controlHoldUntil = Date.now() + CONTROL_HOLD_MS;

    if (state.demoMode) {
      if (typeof payload.manualMode === "boolean") state.demoManualMode = payload.manualMode;
      if (typeof payload.angleH === "number") state.demoAngleH = clamp(Math.round(payload.angleH), 0, 180);
      if (typeof payload.angleV === "number") state.demoAngleV = clamp(Math.round(payload.angleV), 0, 180);
      state.lastSentControl = {
        manualMode: state.demoManualMode,
        angleH: state.demoAngleH,
        angleV: state.demoAngleV
      };
      setSyncBadge("ok", "Demo Synced");
      renderControlPanelState(state.demoManualMode, state.demoAngleH, state.demoAngleV, true);
      return;
    }

    setSyncBadge("sending", "Sending...");
    const controller = new AbortController();
    const timeoutId = setTimeout(() => controller.abort(), FETCH_TIMEOUT_MS);

    try {
      const res = await fetch(`${state.espUrl}/api/control`, {
        method: "POST",
        headers: { "Content-Type": "application/json" },
        body: JSON.stringify(payload),
        signal: controller.signal
      });
      if (!res.ok) {
        throw new Error(`HTTP ${res.status}`);
      }
      const updated = await res.json();
      state.lastSentControl = {
        manualMode: Boolean(updated.manualMode),
        angleH: Number(updated.angleH),
        angleV: Number(updated.angleV)
      };
      setSyncBadge("ok", "Synced");
    } catch (_err) {
      setSyncBadge("err", "Send Failed");
    } finally {
      clearTimeout(timeoutId);
    }
  }

  function scheduleDebouncedSliderSend() {
    if (state.controlDebounceTimer !== null) {
      clearTimeout(state.controlDebounceTimer);
    }
    const h = Number(dom.sliderH.value);
    const v = Number(dom.sliderV.value);
    state.controlHoldUntil = Date.now() + CONTROL_HOLD_MS;
    setSyncBadge("sending", "Pending...");

    state.controlDebounceTimer = setTimeout(() => {
      state.controlDebounceTimer = null;
      sendControlUpdate({ manualMode: state.manualMode, angleH: h, angleV: v });
    }, CONTROL_DEBOUNCE_MS);
  }

  function flushSliderSend() {
    if (state.controlDebounceTimer !== null) {
      clearTimeout(state.controlDebounceTimer);
      state.controlDebounceTimer = null;
    }
    const h = Number(dom.sliderH.value);
    const v = Number(dom.sliderV.value);
    if (
      state.lastSentControl.manualMode !== state.manualMode ||
      state.lastSentControl.angleH !== h ||
      state.lastSentControl.angleV !== v
    ) {
      sendControlUpdate({ manualMode: state.manualMode, angleH: h, angleV: v });
    }
  }

  function setDemoMode(enabled) {
    state.demoMode = Boolean(enabled);
    dom.demoToggleBtn.classList.toggle("is-active", state.demoMode);
    dom.demoToggleBtn.setAttribute("aria-pressed", String(state.demoMode));
    dom.demoBtnLabel.textContent = state.demoMode ? "Exit Demo" : "Demo Mode";
    dom.demoBar.classList.toggle("hidden", !state.demoMode);

    stopActiveRequest();
    clearHistory();
    state.lastTemp = null;
    state.controlHoldUntil = 0;

    if (state.demoMode) {
      state.demoTick = 0;
      state.demoManualMode = false;
      setConnectionStatus("demo");
      hideNotice();
    } else {
      setConnectionStatus("disconnected");
    }

    pollOnce();
  }

  function bindEvents() {
    dom.connectionForm.addEventListener("submit", (event) => {
      event.preventDefault();
      const normalized = normalizeBaseUrl(dom.espAddressInput.value);
      state.espUrl = normalized;
      dom.espAddressInput.value = normalized;
      if (!isHostedOnEsp32) {
        try {
          localStorage.setItem(STORAGE_KEY_URL, normalized);
        } catch (_e) {
          // Ignore storage errors
        }
      }

      if (state.demoMode) {
        setDemoMode(false);
        return;
      }

      stopActiveRequest();
      clearHistory();
      state.lastTemp = null;
      pollOnce();
    });

    dom.demoToggleBtn.addEventListener("click", () => {
      setDemoMode(!state.demoMode);
    });

    dom.demoBar.addEventListener("click", (event) => {
      const btn = event.target.closest("[data-demo-preset]");
      if (!btn) return;
      state.demoPreset = btn.dataset.demoPreset;
      dom.demoBar.querySelectorAll(".preset-chip").forEach((chip) => {
        chip.classList.toggle("is-active", chip === btn);
      });
      if (state.demoMode) {
        renderTelemetry(generateDemoData());
      }
    });

    dom.manualModeToggle.addEventListener("change", () => {
      const nextMode = dom.manualModeToggle.checked;
      const currentH = Number(dom.sliderH.value);
      const currentV = Number(dom.sliderV.value);
      renderControlPanelState(nextMode, currentH, currentV, true);
      const payload = nextMode
        ? { manualMode: true, angleH: currentH, angleV: currentV }
        : { manualMode: false };
      sendControlUpdate(payload);
    });

    function wireSlider(sliderEl, valEl, dragKey) {
      sliderEl.addEventListener("pointerdown", () => {
        state[dragKey] = true;
      });
      sliderEl.addEventListener("pointerup", () => {
        state[dragKey] = false;
      });
      sliderEl.addEventListener("pointercancel", () => {
        state[dragKey] = false;
      });
      sliderEl.addEventListener("input", () => {
        state[dragKey] = true;
        valEl.textContent = `${sliderEl.value}°`;
        renderServoGauges(dom.sliderH.value, dom.sliderV.value);
        scheduleDebouncedSliderSend();
      });
      sliderEl.addEventListener("change", () => {
        state[dragKey] = false;
        valEl.textContent = `${sliderEl.value}°`;
        renderServoGauges(dom.sliderH.value, dom.sliderV.value);
        flushSliderSend();
      });
    }

    wireSlider(dom.sliderH, dom.sliderValH, "isDraggingH");
    wireSlider(dom.sliderV, dom.sliderValV, "isDraggingV");

    dom.centerServosBtn.addEventListener("click", () => {
      if (!state.manualMode) return;
      dom.sliderH.value = "90";
      dom.sliderV.value = "90";
      dom.sliderValH.textContent = "90°";
      dom.sliderValV.textContent = "90°";
      renderServoGauges(90, 90);
      sendControlUpdate({ manualMode: true, angleH: 90, angleV: 90 });
    });

    dom.seriesToggles.addEventListener("click", (event) => {
      const pill = event.target.closest("[data-series]");
      if (!pill) return;
      const key = pill.dataset.series;
      state.visibleSeries[key] = !state.visibleSeries[key];
      pill.classList.toggle("is-active", state.visibleSeries[key]);
      drawTelemetryChart();
    });

    dom.pausePollingBtn.addEventListener("click", () => {
      state.pollingPaused = !state.pollingPaused;
      dom.pausePollingBtn.textContent = state.pollingPaused ? "Resume" : "Pause";
    });

    dom.clearHistoryBtn.addEventListener("click", () => {
      clearHistory();
    });
  }

  function init() {
    cacheDom();

    let defaultUrl = isHostedOnEsp32 ? window.location.origin : DEFAULT_ESP_URL;
    if (!isHostedOnEsp32) {
      try {
        const stored = localStorage.getItem(STORAGE_KEY_URL);
        if (stored) defaultUrl = normalizeBaseUrl(stored);
      } catch (_e) {
        // Ignore storage access failures
      }
    }

    state.espUrl = defaultUrl;
    dom.espAddressInput.value = defaultUrl;

    initCharts();
    renderForecast([0, 0, 0, 0, 0, 0], NaN, false);
    renderControlPanelState(false, 90, 90, true);
    bindEvents();
    pollOnce();
  }

  document.addEventListener("DOMContentLoaded", init);
})();
