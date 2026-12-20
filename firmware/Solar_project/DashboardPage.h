#ifndef DASHBOARD_PAGE_H
#define DASHBOARD_PAGE_H

#include <Arduino.h>

const char DASHBOARD_HTML[] PROGMEM = R"DASHBOARD(<!DOCTYPE html>
<html lang="en">
<head>
<meta charset="UTF-8" />
<meta name="viewport" content="width=device-width, initial-scale=1.0, viewport-fit=cover" />
<title>ESP32 Solar Tracker &amp; TinyML Dashboard</title>
<link rel="icon" href="data:," />
<style>
:root {
--bg-canvas: #070b14;
--bg-surface: #0f172a;
--bg-surface-2: #151f36;
--bg-elevated: #1e293b;
--border-subtle: rgba(148, 163, 184, 0.14);
--border-strong: rgba(148, 163, 184, 0.28);
--text-primary: #f1f5f9;
--text-secondary: #94a3b8;
--text-muted: #64748b;
--accent-sky: #38bdf8;
--accent-amber: #f59e0b;
--accent-emerald: #22c55e;
--accent-yellow: #eab308;
--accent-orange: #f97316;
--accent-red: #ef4444;
--accent-purple: #a855f7;
--accent-cyan: #06b6d4;
--radius-lg: 16px;
--radius-md: 12px;
--radius-sm: 8px;
--shadow-card: 0 10px 30px rgba(2, 6, 23, 0.45);
}
*,
*::before,
*::after {
box-sizing: border-box;
}
html,
body {
margin: 0;
padding: 0;
min-height: 100%;
overflow-x: hidden;
background:
radial-gradient(1100px 550px at 12% -10%, rgba(56, 189, 248, 0.12), transparent 60%),
radial-gradient(900px 500px at 88% -8%, rgba(245, 158, 11, 0.10), transparent 58%),
var(--bg-canvas);
color: var(--text-primary);
font-family: "Inter", "Segoe UI", system-ui, -apple-system, BlinkMacSystemFont, sans-serif;
line-height: 1.45;
-webkit-font-smoothing: antialiased;
}
.mono {
font-family: "JetBrains Mono", "Cascadia Code", "Consolas", ui-monospace, monospace;
font-variant-numeric: tabular-nums;
}
.sr-only {
position: absolute;
width: 1px;
height: 1px;
padding: 0;
margin: -1px;
overflow: hidden;
clip: rect(0, 0, 0, 0);
white-space: nowrap;
border: 0;
}
.hidden {
display: none !important;
}
.app-shell {
max-width: 1460px;
margin: 0 auto;
padding: 18px 20px 36px;
display: flex;
flex-direction: column;
gap: 16px;
}
.topbar {
background: rgba(15, 23, 42, 0.88);
backdrop-filter: blur(12px);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-lg);
padding: 14px 18px;
box-shadow: var(--shadow-card);
display: flex;
flex-wrap: wrap;
align-items: center;
justify-content: space-between;
gap: 14px 18px;
}
.topbar-brand {
display: flex;
align-items: center;
gap: 12px;
}
.brand-icon {
width: 42px;
height: 42px;
border-radius: 12px;
background: linear-gradient(135deg, rgba(245, 158, 11, 0.24), rgba(56, 189, 248, 0.22));
border: 1px solid rgba(245, 158, 11, 0.35);
color: #fbbf24;
display: grid;
place-items: center;
flex-shrink: 0;
}
.brand-icon svg {
width: 22px;
height: 22px;
}
.topbar-brand h1 {
margin: 0;
font-size: 1.15rem;
font-weight: 700;
letter-spacing: -0.015em;
}
.title-accent {
color: var(--accent-sky);
font-weight: 600;
}
.subtitle {
margin: 2px 0 0;
font-size: 0.78rem;
color: var(--text-secondary);
}
.connection-controls {
display: flex;
flex-wrap: wrap;
align-items: center;
gap: 10px;
flex: 1 1 360px;
justify-content: center;
}
.input-group {
display: flex;
align-items: center;
background: var(--bg-canvas);
border: 1px solid var(--border-strong);
border-radius: var(--radius-md);
padding: 3px 4px 3px 10px;
min-width: 260px;
flex: 1 1 280px;
max-width: 430px;
transition: border-color 0.2s ease, box-shadow 0.2s ease;
}
.input-group:focus-within {
border-color: var(--accent-sky);
box-shadow: 0 0 0 3px rgba(56, 189, 248, 0.16);
}
.input-prefix {
font-size: 0.72rem;
font-weight: 700;
letter-spacing: 0.06em;
color: var(--text-muted);
margin-right: 8px;
user-select: none;
}
.input-group input {
background: transparent;
border: none;
outline: none;
color: var(--text-primary);
font-size: 0.86rem;
font-family: "JetBrains Mono", "Cascadia Code", "Consolas", monospace;
width: 100%;
min-width: 0;
padding: 6px 8px 6px 0;
}
.btn {
appearance: none;
border: 1px solid transparent;
border-radius: var(--radius-sm);
padding: 7px 14px;
font-size: 0.84rem;
font-weight: 600;
cursor: pointer;
transition: transform 0.12s ease, background-color 0.2s ease, border-color 0.2s ease, opacity 0.2s ease;
display: inline-flex;
align-items: center;
justify-content: center;
gap: 7px;
white-space: nowrap;
}
.btn:active:not(:disabled) {
transform: scale(0.98);
}
.btn:disabled {
opacity: 0.45;
cursor: not-allowed;
}
.btn-sm {
padding: 5px 11px;
font-size: 0.78rem;
}
.btn-primary {
background: linear-gradient(135deg, #0284c7, #0ea5e9);
color: #ffffff;
}
.btn-primary:hover:not(:disabled) {
background: linear-gradient(135deg, #0369a1, #38bdf8);
}
.btn-secondary {
background: var(--bg-elevated);
border-color: var(--border-strong);
color: var(--text-primary);
}
.btn-secondary:hover:not(:disabled) {
background: #273549;
}
.btn-demo {
background: rgba(30, 41, 59, 0.9);
border-color: var(--border-strong);
color: var(--text-primary);
padding: 8px 14px;
border-radius: var(--radius-md);
}
.btn-demo:hover {
border-color: rgba(56, 189, 248, 0.55);
}
.btn-demo.is-active {
background: rgba(6, 182, 212, 0.16);
border-color: rgba(6, 182, 212, 0.65);
color: #67e8f9;
}
.demo-dot {
width: 8px;
height: 8px;
border-radius: 50%;
background: var(--text-muted);
}
.btn-demo.is-active .demo-dot {
background: #22d3ee;
box-shadow: 0 0 8px #22d3ee;
}
.status-cluster {
display: flex;
flex-wrap: wrap;
align-items: center;
gap: 8px;
}
.status-badge {
display: inline-flex;
align-items: center;
gap: 7px;
padding: 6px 12px;
border-radius: 999px;
font-size: 0.8rem;
font-weight: 600;
border: 1px solid transparent;
}
.status-pulse {
width: 8px;
height: 8px;
border-radius: 50%;
flex-shrink: 0;
}
.status-badge.is-connected {
background: rgba(34, 197, 94, 0.14);
border-color: rgba(34, 197, 94, 0.35);
color: #86efac;
}
.status-badge.is-connected .status-pulse {
background: var(--accent-emerald);
box-shadow: 0 0 0 0 rgba(34, 197, 94, 0.7);
animation: pulseRing 2s infinite;
}
.status-badge.is-disconnected {
background: rgba(239, 68, 68, 0.14);
border-color: rgba(239, 68, 68, 0.35);
color: #fca5a5;
}
.status-badge.is-disconnected .status-pulse {
background: var(--accent-red);
}
.status-badge.is-demo {
background: rgba(6, 182, 212, 0.14);
border-color: rgba(6, 182, 212, 0.42);
color: #67e8f9;
}
.status-badge.is-demo .status-pulse {
background: #22d3ee;
box-shadow: 0 0 0 0 rgba(34, 211, 238, 0.7);
animation: pulseRing 2s infinite;
}
@keyframes pulseRing {
0% { box-shadow: 0 0 0 0 rgba(56, 189, 248, 0.55); }
70% { box-shadow: 0 0 0 7px rgba(56, 189, 248, 0); }
100% { box-shadow: 0 0 0 0 rgba(56, 189, 248, 0); }
}
.meta-pill {
display: inline-flex;
align-items: center;
gap: 7px;
padding: 6px 11px;
border-radius: 999px;
background: rgba(15, 23, 42, 0.9);
border: 1px solid var(--border-subtle);
font-size: 0.78rem;
color: var(--text-secondary);
}
.meta-label {
color: var(--text-muted);
font-weight: 600;
}
.meta-sep {
color: var(--text-muted);
}
.rssi-bars {
display: inline-flex;
align-items: flex-end;
gap: 2px;
height: 12px;
}
.rssi-bars span {
width: 3px;
border-radius: 2px;
background: rgba(148, 163, 184, 0.25);
transition: background-color 0.25s ease;
}
.rssi-bars span:nth-child(1) { height: 4px; }
.rssi-bars span:nth-child(2) { height: 6px; }
.rssi-bars span:nth-child(3) { height: 9px; }
.rssi-bars span:nth-child(4) { height: 12px; }
.rssi-bars[data-level="1"] span:nth-child(1) { background: var(--accent-red); }
.rssi-bars[data-level="2"] span:nth-child(-n+2) { background: var(--accent-amber); }
.rssi-bars[data-level="3"] span:nth-child(-n+3) { background: var(--accent-sky); }
.rssi-bars[data-level="4"] span { background: var(--accent-emerald); }
.notice-banner {
background: rgba(245, 158, 11, 0.11);
border: 1px solid rgba(245, 158, 11, 0.35);
border-radius: var(--radius-md);
padding: 10px 14px;
display: flex;
flex-wrap: wrap;
align-items: center;
justify-content: space-between;
gap: 10px;
font-size: 0.84rem;
color: #fde68a;
}
.notice-actions {
display: flex;
gap: 8px;
}
.demo-bar {
background: rgba(6, 182, 212, 0.08);
border: 1px solid rgba(6, 182, 212, 0.28);
border-radius: var(--radius-md);
padding: 10px 16px;
display: flex;
flex-wrap: wrap;
align-items: center;
justify-content: space-between;
gap: 10px;
}
.demo-bar-label {
display: flex;
flex-wrap: wrap;
align-items: center;
gap: 8px;
font-size: 0.83rem;
}
.demo-bar-label strong {
color: #67e8f9;
}
.demo-bar-label span {
color: var(--text-secondary);
}
.demo-presets {
display: flex;
flex-wrap: wrap;
gap: 8px;
}
.preset-chip {
appearance: none;
background: rgba(15, 23, 42, 0.85);
border: 1px solid var(--border-strong);
color: var(--text-secondary);
border-radius: 999px;
padding: 5px 12px;
font-size: 0.78rem;
font-weight: 600;
cursor: pointer;
transition: all 0.18s ease;
}
.preset-chip:hover {
color: var(--text-primary);
border-color: rgba(103, 232, 249, 0.55);
}
.preset-chip.is-active {
background: rgba(6, 182, 212, 0.2);
border-color: #22d3ee;
color: #cffafe;
}
.dashboard-main {
display: flex;
flex-direction: column;
gap: 16px;
}
.card {
background: var(--bg-surface);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-lg);
box-shadow: var(--shadow-card);
}
.kpi-grid {
display: grid;
grid-template-columns: repeat(6, minmax(0, 1fr));
gap: 14px;
}
.kpi-card {
padding: 16px;
display: flex;
flex-direction: column;
justify-content: space-between;
gap: 10px;
transition: border-color 0.2s ease, transform 0.2s ease;
}
.kpi-card:hover {
border-color: var(--border-strong);
}
.kpi-head {
display: flex;
align-items: center;
justify-content: space-between;
gap: 8px;
}
.kpi-label {
font-size: 0.78rem;
font-weight: 600;
color: var(--text-secondary);
text-transform: uppercase;
letter-spacing: 0.04em;
}
.kpi-icon {
font-size: 1.05rem;
line-height: 1;
}
.kpi-value-row {
display: flex;
align-items: baseline;
gap: 6px;
}
.kpi-value {
font-size: 1.75rem;
font-weight: 700;
letter-spacing: -0.02em;
color: var(--text-primary);
}
.kpi-unit {
font-size: 0.8rem;
color: var(--text-muted);
font-weight: 600;
}
.kpi-foot {
font-size: 0.78rem;
color: var(--text-secondary);
}
.kpi-bar-track {
height: 6px;
background: rgba(148, 163, 184, 0.12);
border-radius: 999px;
overflow: hidden;
}
.kpi-bar-fill {
height: 100%;
border-radius: 999px;
transition: width 0.35s ease;
}
.fill-hum { background: linear-gradient(90deg, #0284c7, #38bdf8); }
.fill-air { background: linear-gradient(90deg, #8b5cf6, #ec4899); }
.fill-ldr { background: linear-gradient(90deg, #d97706, #fbbf24); }
.weather-badge-wrap {
display: flex;
align-items: center;
}
.weather-badge {
display: inline-flex;
align-items: center;
gap: 8px;
padding: 7px 12px;
border-radius: 999px;
font-size: 0.86rem;
font-weight: 700;
border: 1px solid transparent;
max-width: 100%;
}
.weather-badge.state-clear {
background: rgba(245, 158, 11, 0.15);
border-color: rgba(245, 158, 11, 0.42);
color: #fcd34d;
}
.weather-badge.state-raining {
background: rgba(59, 130, 246, 0.18);
border-color: rgba(59, 130, 246, 0.48);
color: #93c5fd;
}
.weather-badge.state-wiped {
background: rgba(6, 182, 212, 0.16);
border-color: rgba(6, 182, 212, 0.44);
color: #67e8f9;
}
.weather-badge.state-drying {
background: rgba(168, 85, 247, 0.16);
border-color: rgba(168, 85, 247, 0.44);
color: #d8b4fe;
}
.weather-badge.state-manual {
background: rgba(249, 115, 22, 0.16);
border-color: rgba(249, 115, 22, 0.45);
color: #fdba74;
}
.workspace-grid {
display: grid;
grid-template-columns: minmax(0, 1.35fr) minmax(0, 1fr);
gap: 16px;
}
.panel {
padding: 18px 20px;
display: flex;
flex-direction: column;
gap: 16px;
}
.panel-header {
display: flex;
align-items: flex-start;
justify-content: space-between;
gap: 12px;
}
.panel-header h2 {
margin: 0;
font-size: 1.05rem;
font-weight: 700;
}
.panel-subtitle {
margin: 3px 0 0;
font-size: 0.8rem;
color: var(--text-secondary);
}
.chip {
display: inline-flex;
align-items: center;
padding: 4px 10px;
border-radius: 999px;
font-size: 0.74rem;
font-weight: 700;
letter-spacing: 0.02em;
border: 1px solid transparent;
white-space: nowrap;
}
.chip-neutral {
background: rgba(148, 163, 184, 0.14);
border-color: rgba(148, 163, 184, 0.28);
color: var(--text-secondary);
}
.chip-ok {
background: rgba(34, 197, 94, 0.14);
border-color: rgba(34, 197, 94, 0.36);
color: #86efac;
}
.chip-warn {
background: rgba(234, 179, 8, 0.14);
border-color: rgba(234, 179, 8, 0.38);
color: #fde047;
}
.ai-top-grid {
display: grid;
grid-template-columns: repeat(2, minmax(0, 1fr));
gap: 12px;
}
.ai-subcard {
background: var(--bg-surface-2);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-md);
padding: 14px;
display: flex;
flex-direction: column;
gap: 9px;
}
.subcard-head-row {
display: flex;
align-items: center;
justify-content: space-between;
gap: 8px;
}
.subcard-label {
font-size: 0.76rem;
font-weight: 700;
text-transform: uppercase;
letter-spacing: 0.05em;
color: var(--text-secondary);
}
.aq-display {
display: flex;
align-items: center;
min-height: 40px;
}
.aq-badge {
display: inline-flex;
align-items: center;
gap: 8px;
padding: 8px 16px;
border-radius: 10px;
font-size: 1.05rem;
font-weight: 800;
letter-spacing: 0.01em;
border: 1px solid transparent;
}
.aq-badge.aq-good {
background: rgba(34, 197, 94, 0.18);
border-color: rgba(34, 197, 94, 0.55);
color: #4ade80;
}
.aq-badge.aq-moderate {
background: rgba(234, 179, 8, 0.18);
border-color: rgba(234, 179, 8, 0.55);
color: #facc15;
}
.aq-badge.aq-unhealthy {
background: rgba(249, 115, 22, 0.18);
border-color: rgba(249, 115, 22, 0.58);
color: #fb923c;
}
.aq-badge.aq-hazardous {
background: rgba(239, 68, 68, 0.2);
border-color: rgba(239, 68, 68, 0.65);
color: #f87171;
}
.aq-badge.aq-waiting {
background: rgba(148, 163, 184, 0.15);
border-color: rgba(148, 163, 184, 0.35);
color: var(--text-secondary);
}
.subcard-note {
margin: 0;
font-size: 0.76rem;
color: var(--text-muted);
}
.warmup-stats {
display: flex;
align-items: baseline;
gap: 8px;
}
.warmup-count {
font-size: 1.25rem;
font-weight: 700;
color: var(--text-primary);
}
.warmup-desc {
font-size: 0.8rem;
color: var(--text-secondary);
}
.warmup-segments {
display: grid;
grid-template-columns: repeat(5, 1fr);
gap: 6px;
}
.warmup-segments span {
height: 9px;
border-radius: 999px;
background: rgba(148, 163, 184, 0.16);
transition: background-color 0.3s ease, box-shadow 0.3s ease;
}
.warmup-segments span.is-filled {
background: linear-gradient(90deg, #0ea5e9, #22c55e);
box-shadow: 0 0 8px rgba(34, 197, 94, 0.35);
}
.warmup-segments.is-warming span.is-filled {
background: linear-gradient(90deg, #f59e0b, #eab308);
box-shadow: 0 0 8px rgba(245, 158, 11, 0.3);
}
.forecast-section {
display: flex;
flex-direction: column;
gap: 10px;
}
.forecast-head {
display: flex;
align-items: center;
justify-content: space-between;
gap: 10px;
}
.forecast-head h3 {
margin: 0;
font-size: 0.9rem;
font-weight: 600;
color: var(--text-primary);
}
.forecast-range {
font-size: 0.78rem;
color: var(--accent-sky);
}
.chart-box {
position: relative;
width: 100%;
background: rgba(7, 11, 20, 0.55);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-md);
padding: 10px 10px;
}
.chart-box canvas {
display: block;
width: 100%;
height: 100%;
touch-action: pan-y;
}
.chart-forecast {
height: 210px;
}
.chart-telemetry {
height: 290px;
}
.chart-fallback {
position: absolute;
inset: 0;
display: grid;
place-items: center;
padding: 16px;
text-align: center;
color: var(--text-secondary);
font-size: 0.84rem;
}
.forecast-cards {
display: grid;
grid-template-columns: repeat(6, minmax(0, 1fr));
gap: 8px;
}
.forecast-hour-card {
background: var(--bg-surface-2);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-sm);
padding: 8px 6px;
text-align: center;
display: flex;
flex-direction: column;
gap: 3px;
}
.forecast-hour-label {
font-size: 0.72rem;
font-weight: 700;
color: var(--text-muted);
}
.forecast-hour-temp {
font-size: 0.95rem;
font-weight: 700;
color: var(--text-primary);
}
.forecast-hour-delta {
font-size: 0.71rem;
font-weight: 600;
}
.delta-up { color: #fb923c; }
.delta-down { color: #38bdf8; }
.delta-flat { color: var(--text-muted); }
.mode-switch {
display: inline-flex;
align-items: center;
gap: 10px;
cursor: pointer;
user-select: none;
}
.mode-switch input {
position: absolute;
opacity: 0;
pointer-events: none;
}
.switch-track {
width: 48px;
height: 26px;
border-radius: 999px;
background: var(--bg-elevated);
border: 1px solid var(--border-strong);
padding: 2px;
display: inline-flex;
align-items: center;
transition: background-color 0.2s ease, border-color 0.2s ease;
}
.switch-thumb {
width: 20px;
height: 20px;
border-radius: 50%;
background: var(--text-secondary);
transition: transform 0.2s ease, background-color 0.2s ease;
}
.mode-switch input:checked + .switch-track {
background: rgba(249, 115, 22, 0.25);
border-color: rgba(249, 115, 22, 0.65);
}
.mode-switch input:checked + .switch-track .switch-thumb {
transform: translateX(22px);
background: var(--accent-orange);
}
.switch-label {
font-size: 0.82rem;
font-weight: 700;
color: var(--text-primary);
min-width: 54px;
}
.gauges-grid {
display: grid;
grid-template-columns: repeat(2, minmax(0, 1fr));
gap: 12px;
}
.gauge-card {
background: var(--bg-surface-2);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-md);
padding: 10px 12px 12px;
display: flex;
flex-direction: column;
align-items: center;
gap: 4px;
}
.arc-gauge {
width: 100%;
max-width: 175px;
height: auto;
overflow: visible;
}
.gauge-track {
fill: none;
stroke: rgba(148, 163, 184, 0.16);
stroke-width: 12;
stroke-linecap: round;
}
.gauge-fill {
fill: none;
stroke-width: 12;
stroke-linecap: round;
stroke-dasharray: 219.91;
stroke-dashoffset: 109.95;
transition: stroke-dashoffset 0.25s ease;
}
.gauge-fill-h { stroke: #38bdf8; }
.gauge-fill-v { stroke: #f59e0b; }
.gauge-needle {
stroke: #f8fafc;
stroke-width: 3;
stroke-linecap: round;
transform-box: view-box;
transform-origin: 90px 94px;
transition: transform 0.25s ease;
}
.gauge-pivot {
fill: #f8fafc;
}
.gauge-bound {
fill: var(--text-muted);
font-size: 10px;
font-family: "JetBrains Mono", monospace;
}
.gauge-meta {
display: flex;
align-items: baseline;
justify-content: space-between;
width: 100%;
padding: 0 4px;
}
.gauge-title {
font-size: 0.8rem;
color: var(--text-secondary);
font-weight: 600;
}
.gauge-readout {
font-size: 1.15rem;
font-weight: 700;
color: var(--text-primary);
}
.panel-preview-box {
background: var(--bg-surface-2);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-md);
padding: 10px 14px;
display: flex;
align-items: center;
gap: 14px;
}
.panel-stage {
width: 72px;
height: 52px;
perspective: 240px;
display: grid;
place-items: center;
flex-shrink: 0;
}
.solar-panel-3d {
width: 56px;
height: 36px;
border-radius: 5px;
background: linear-gradient(135deg, #0f294a, #1d4ed8);
border: 2px solid #93c5fd;
box-shadow: 0 6px 14px rgba(2, 6, 23, 0.65);
transition: transform 0.22s ease;
padding: 3px;
}
.solar-cells {
width: 100%;
height: 100%;
background-image:
linear-gradient(to right, rgba(147, 197, 253, 0.35) 1px, transparent 1px),
linear-gradient(to bottom, rgba(147, 197, 253, 0.35) 1px, transparent 1px);
background-size: 12px 10px;
}
.panel-preview-info {
display: flex;
flex-direction: column;
gap: 2px;
}
.preview-title {
font-size: 0.78rem;
font-weight: 600;
color: var(--text-secondary);
}
.preview-coords {
font-size: 0.84rem;
color: var(--text-primary);
}
.manual-controls {
background: var(--bg-surface-2);
border: 1px solid var(--border-subtle);
border-radius: var(--radius-md);
padding: 14px;
display: flex;
flex-direction: column;
gap: 12px;
transition: opacity 0.2s ease, border-color 0.2s ease;
}
.manual-controls.is-locked {
opacity: 0.65;
}
.manual-controls:not(.is-locked) {
border-color: rgba(249, 115, 22, 0.42);
}
.controls-top {
display: flex;
align-items: center;
justify-content: space-between;
gap: 8px;
}
.controls-hint {
font-size: 0.78rem;
color: var(--text-secondary);
}
.sync-badge {
font-size: 0.72rem;
font-weight: 700;
color: var(--text-muted);
padding: 2px 8px;
border-radius: 999px;
background: rgba(148, 163, 184, 0.12);
}
.sync-badge.is-sending {
color: #fde047;
background: rgba(234, 179, 8, 0.14);
}
.sync-badge.is-ok {
color: #86efac;
background: rgba(34, 197, 94, 0.14);
}
.sync-badge.is-err {
color: #fca5a5;
background: rgba(239, 68, 68, 0.15);
}
.slider-group {
display: flex;
flex-direction: column;
gap: 6px;
}
.slider-label-row {
display: flex;
align-items: center;
justify-content: space-between;
font-size: 0.84rem;
font-weight: 600;
}
.slider-value {
color: var(--accent-sky);
font-weight: 700;
}
input[type="range"] {
-webkit-appearance: none;
appearance: none;
width: 100%;
height: 10px;
margin: 6px 0;
border-radius: 999px;
background: rgba(148, 163, 184, 0.24);
outline: none;
cursor: pointer;
touch-action: none;
}
input[type="range"]:disabled {
cursor: not-allowed;
}
input[type="range"]::-webkit-slider-thumb {
-webkit-appearance: none;
appearance: none;
width: 24px;
height: 24px;
border-radius: 50%;
background: var(--accent-orange);
border: 2px solid #fff7ed;
box-shadow: 0 2px 8px rgba(0, 0, 0, 0.55);
transition: transform 0.12s ease;
}
input[type="range"]:not(:disabled)::-webkit-slider-thumb:hover {
transform: scale(1.12);
}
input[type="range"]:disabled::-webkit-slider-thumb {
background: var(--text-muted);
border-color: var(--bg-surface);
}
input[type="range"]::-moz-range-thumb {
width: 24px;
height: 24px;
border-radius: 50%;
background: var(--accent-orange);
border: 2px solid #fff7ed;
box-shadow: 0 2px 8px rgba(0, 0, 0, 0.55);
}
.manual-actions {
display: flex;
justify-content: flex-end;
}
.telemetry-header {
flex-wrap: wrap;
}
.telemetry-toolbar {
display: flex;
flex-wrap: wrap;
align-items: center;
gap: 10px;
}
.series-toggles {
display: flex;
flex-wrap: wrap;
align-items: center;
gap: 6px;
}
.series-pill {
appearance: none;
display: inline-flex;
align-items: center;
gap: 6px;
padding: 5px 10px;
border-radius: 999px;
background: rgba(15, 23, 42, 0.75);
border: 1px solid var(--border-subtle);
color: var(--text-muted);
font-size: 0.75rem;
font-weight: 600;
cursor: pointer;
transition: all 0.16s ease;
}
.series-pill.is-active {
color: var(--text-primary);
border-color: var(--border-strong);
background: var(--bg-elevated);
}
.series-pill:not(.is-active) {
opacity: 0.55;
text-decoration: line-through;
}
.series-dot {
width: 8px;
height: 8px;
border-radius: 50%;
}
.dot-temp { background: #fb923c; }
.dot-hum { background: #38bdf8; }
.dot-air { background: #a855f7; }
.telemetry-actions {
display: flex;
align-items: center;
gap: 8px;
}
@media (max-width: 1200px) {
.kpi-grid {
grid-template-columns: repeat(3, minmax(0, 1fr));
}
.workspace-grid {
grid-template-columns: 1fr;
}
}
@media (max-width: 720px) {
.app-shell {
padding: 12px 12px 28px;
gap: 12px;
}
.topbar {
padding: 14px;
}
.connection-controls {
width: 100%;
justify-content: stretch;
}
.input-group {
min-width: 0;
max-width: none;
width: 100%;
}
.input-group input {
font-size: 1rem;
min-height: 40px;
}
.btn,
.preset-chip,
.series-pill {
min-height: 40px;
}
.btn-demo {
width: 100%;
}
.panel {
padding: 14px;
}
.kpi-grid {
grid-template-columns: repeat(2, minmax(0, 1fr));
}
.ai-top-grid {
grid-template-columns: 1fr;
}
.forecast-cards {
grid-template-columns: repeat(3, minmax(0, 1fr));
}
.gauges-grid {
grid-template-columns: 1fr;
}
.chart-forecast {
height: 190px;
}
.chart-telemetry {
height: 245px;
}
}
@media (max-width: 600px) {
.kpi-grid {
grid-template-columns: 1fr;
}
.kpi-card {
padding: 14px 16px;
}
input[type="range"] {
height: 12px;
margin: 10px 0;
}
input[type="range"]::-webkit-slider-thumb {
width: 28px;
height: 28px;
}
input[type="range"]::-moz-range-thumb {
width: 28px;
height: 28px;
}
.manual-actions .btn {
width: 100%;
}
}
</style>
<script>window.__ESP32_EMBEDDED__ = true;</script>
<script>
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
ctx.beginPath();
drawSmoothCurve(ctx, pts);
ctx.strokeStyle = "#38bdf8";
ctx.lineWidth = 2.5;
ctx.stroke();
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
</script>
</head>
<body>
<div class="app-shell">
<header class="topbar">
<div class="topbar-brand">
<div class="brand-icon" aria-hidden="true">
<svg viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.8" stroke-linecap="round" stroke-linejoin="round">
<circle cx="12" cy="12" r="4"></circle>
<path d="M12 2v2"></path>
<path d="M12 20v2"></path>
<path d="m4.93 4.93 1.41 1.41"></path>
<path d="m17.66 17.66 1.41 1.41"></path>
<path d="M2 12h2"></path>
<path d="M20 12h2"></path>
<path d="m6.34 17.66-1.41 1.41"></path>
<path d="m19.07 4.93-1.41 1.41"></path>
</svg>
</div>
<div>
<h1>Solar Tracker <span class="title-accent">TinyML</span></h1>
<p class="subtitle">ESP32 Dual-Axis Tracking &amp; Environmental Telemetry</p>
</div>
</div>
<form class="connection-controls" id="connectionForm" autocomplete="off">
<label class="sr-only" for="espAddressInput">ESP32 Address</label>
<div class="input-group">
<span class="input-prefix">ESP32</span>
<input
type="text"
id="espAddressInput"
placeholder="http://solar-tracker.local or http://192.168.1.50"
spellcheck="false"
inputmode="url"
/>
<button type="submit" class="btn btn-primary" id="connectBtn">Connect</button>
</div>
<button type="button" class="btn btn-demo" id="demoToggleBtn" aria-pressed="false">
<span class="demo-dot" aria-hidden="true"></span>
<span id="demoBtnLabel">Demo Mode</span>
</button>
</form>
<div class="status-cluster">
<div class="status-badge is-disconnected" id="connectionBadge">
<span class="status-pulse" aria-hidden="true"></span>
<span id="connectionStatusText">Disconnected</span>
</div>
<div class="meta-pill" title="ESP32 Wi-Fi Signal Strength (RSSI)">
<div class="rssi-bars" id="rssiBars" data-level="0" aria-hidden="true">
<span></span><span></span><span></span><span></span>
</div>
<span id="rssiValue">-- dBm</span>
</div>
<div class="meta-pill" title="ESP32 IP Address &amp; Uptime">
<span class="meta-label">IP</span>
<span class="mono" id="deviceIpValue">--</span>
<span class="meta-sep">&middot;</span>
<span class="mono" id="uptimeValue">00:00:00</span>
</div>
<div class="meta-pill" title="Last Telemetry Update">
<span class="meta-label">Updated</span>
<span class="mono" id="lastUpdateValue">--:--:--</span>
</div>
</div>
</header>
<div class="notice-banner hidden" id="noticeBanner" role="status" aria-live="polite">
<div class="notice-content" id="noticeText"></div>
<div class="notice-actions" id="noticeActions"></div>
</div>
<section class="demo-bar hidden" id="demoBar" aria-label="Demo simulation scenarios">
<div class="demo-bar-label">
<strong>Demo Simulation</strong>
<span>Preview states without hardware:</span>
</div>
<div class="demo-presets">
<button type="button" class="preset-chip is-active" data-demo-preset="sunny">Clear &amp; Good Air</button>
<button type="button" class="preset-chip" data-demo-preset="moderate">Warm &amp; Moderate</button>
<button type="button" class="preset-chip" data-demo-preset="rain">Raining</button>
<button type="button" class="preset-chip" data-demo-preset="hazard">Hazard Alert</button>
</div>
</section>
<main class="dashboard-main">
<section class="kpi-grid" aria-label="Live Environment Telemetry">
<article class="card kpi-card">
<div class="kpi-head">
<span class="kpi-label">Temperature</span>
<span class="kpi-icon" aria-hidden="true">&#127777;</span>
</div>
<div class="kpi-value-row">
<span class="kpi-value mono" id="kpiTemp">--</span>
<span class="kpi-unit">&deg;C</span>
</div>
<div class="kpi-foot" id="kpiTempDelta">DHT11 Ambient</div>
</article>
<article class="card kpi-card">
<div class="kpi-head">
<span class="kpi-label">Humidity</span>
<span class="kpi-icon" aria-hidden="true">&#128167;</span>
</div>
<div class="kpi-value-row">
<span class="kpi-value mono" id="kpiHumidity">--</span>
<span class="kpi-unit">%</span>
</div>
<div class="kpi-bar-track">
<div class="kpi-bar-fill fill-hum" id="barHumidity" style="width: 0%"></div>
</div>
</article>
<article class="card kpi-card">
<div class="kpi-head">
<span class="kpi-label">Air Quality (MQ135)</span>
<span class="kpi-icon" aria-hidden="true">&#127788;</span>
</div>
<div class="kpi-value-row">
<span class="kpi-value mono" id="kpiAirRaw">--</span>
<span class="kpi-unit">raw</span>
</div>
<div class="kpi-bar-track">
<div class="kpi-bar-fill fill-air" id="barAirRaw" style="width: 0%"></div>
</div>
</article>
<article class="card kpi-card">
<div class="kpi-head">
<span class="kpi-label">Rain Sensor</span>
<span class="kpi-icon" aria-hidden="true">&#9748;</span>
</div>
<div class="kpi-value-row">
<span class="kpi-value mono" id="kpiRain">--</span>
<span class="kpi-unit">raw</span>
</div>
<div class="kpi-foot" id="kpiRainState">Dry surface</div>
</article>
<article class="card kpi-card">
<div class="kpi-head">
<span class="kpi-label">Light Intensity (LDR Avg)</span>
<span class="kpi-icon" aria-hidden="true">&#9728;</span>
</div>
<div class="kpi-value-row">
<span class="kpi-value mono" id="kpiLdr">--</span>
<span class="kpi-unit">raw</span>
</div>
<div class="kpi-bar-track">
<div class="kpi-bar-fill fill-ldr" id="barLdr" style="width: 0%"></div>
</div>
</article>
<article class="card kpi-card weather-card" id="weatherCard">
<div class="kpi-head">
<span class="kpi-label">Weather State</span>
<span class="kpi-unit">Live Status</span>
</div>
<div class="weather-badge-wrap">
<span class="weather-badge state-clear" id="weatherStateBadge">
<span class="weather-symbol" id="weatherSymbol" aria-hidden="true">&#9728;</span>
<span id="weatherStateText">Clear</span>
</span>
</div>
<div class="kpi-foot" id="weatherHint">Auto environmental assessment</div>
</article>
</section>
<section class="workspace-grid">
<article class="card panel ai-panel">
<div class="panel-header">
<div>
<h2>TinyML AI Insights</h2>
<p class="panel-subtitle">On-device air-quality classifier &amp; 6-horizon temperature regressor</p>
</div>
<span class="chip chip-neutral" id="aiReadyChip">Waiting for sensors</span>
</div>
<div class="ai-top-grid">
<div class="ai-subcard">
<div class="subcard-label">Predicted Air Quality</div>
<div class="aq-display">
<span class="aq-badge aq-waiting" id="airQualityBadge">Waiting for sensors</span>
</div>
<p class="subcard-note" id="airQualityNote">
Decision tree model using DHT11 temp, humidity &amp; MQ135 reading.
</p>
</div>
<div class="ai-subcard">
<div class="subcard-head-row">
<span class="subcard-label">Forecast Model Warm-Up</span>
<span class="chip chip-warn" id="historyReadyBadge">Warming Up</span>
</div>
<div class="warmup-stats">
<span class="warmup-count mono" id="warmupCountText">0 / 5</span>
<span class="warmup-desc">prior hours collected</span>
</div>
<div class="warmup-segments" id="warmupSegments" aria-label="Hourly history progress">
<span></span><span></span><span></span><span></span><span></span>
</div>
<p class="subcard-note" id="warmupNote">
Collecting hourly samples in RAM. Predictions stabilize once 5 prior hours exist.
</p>
</div>
</div>
<div class="forecast-section">
<div class="forecast-head">
<h3>6-Hour Temperature Forecast (+1h to +6h)</h3>
<span class="forecast-range mono" id="forecastSummary">--</span>
</div>
<div class="chart-box chart-forecast">
<canvas id="forecastChart" aria-label="6-hour temperature forecast chart"></canvas>
</div>
<div class="forecast-cards" id="forecastCards"></div>
</div>
</article>
<article class="card panel tracker-panel">
<div class="panel-header">
<div>
<h2>Dual-Axis Solar Tracker</h2>
<p class="panel-subtitle">Servo orientation &amp; manual override control</p>
</div>
<label class="mode-switch" for="manualModeToggle">
<input type="checkbox" id="manualModeToggle" />
<span class="switch-track" aria-hidden="true">
<span class="switch-thumb"></span>
</span>
<span class="switch-label" id="modeLabel">Auto</span>
</label>
</div>
<div class="gauges-grid">
<div class="gauge-card">
<svg class="arc-gauge" viewBox="0 0 180 112" aria-label="Horizontal angle gauge">
<path class="gauge-track" d="M 20 94 A 70 70 0 0 1 160 94" />
<path class="gauge-fill gauge-fill-h" id="gaugeFillH" d="M 20 94 A 70 70 0 0 1 160 94" />
<line class="gauge-needle" id="gaugeNeedleH" x1="90" y1="94" x2="90" y2="30" />
<circle class="gauge-pivot" cx="90" cy="94" r="5" />
<text class="gauge-bound" x="14" y="108">0&deg;</text>
<text class="gauge-bound" x="82" y="16">90&deg;</text>
<text class="gauge-bound" x="146" y="108">180&deg;</text>
</svg>
<div class="gauge-meta">
<span class="gauge-title">Horizontal (H)</span>
<span class="gauge-readout mono" id="gaugeValH">90&deg;</span>
</div>
</div>
<div class="gauge-card">
<svg class="arc-gauge" viewBox="0 0 180 112" aria-label="Vertical angle gauge">
<path class="gauge-track" d="M 20 94 A 70 70 0 0 1 160 94" />
<path class="gauge-fill gauge-fill-v" id="gaugeFillV" d="M 20 94 A 70 70 0 0 1 160 94" />
<line class="gauge-needle" id="gaugeNeedleV" x1="90" y1="94" x2="90" y2="30" />
<circle class="gauge-pivot" cx="90" cy="94" r="5" />
<text class="gauge-bound" x="14" y="108">0&deg;</text>
<text class="gauge-bound" x="82" y="16">90&deg;</text>
<text class="gauge-bound" x="146" y="108">180&deg;</text>
</svg>
<div class="gauge-meta">
<span class="gauge-title">Vertical (V)</span>
<span class="gauge-readout mono" id="gaugeValV">90&deg;</span>
</div>
</div>
</div>
<div class="panel-preview-box">
<div class="panel-stage">
<div class="solar-panel-3d" id="solarPanelPreview">
<div class="solar-cells"></div>
</div>
</div>
<div class="panel-preview-info">
<span class="preview-title">Panel Orientation Preview</span>
<span class="preview-coords mono" id="panelPreviewCoords">Azimuth 90&deg; &middot; Tilt 90&deg;</span>
</div>
</div>
<div class="manual-controls is-locked" id="manualControlsBox">
<div class="controls-top">
<span class="controls-hint" id="controlsHint">
Switch to <strong>Manual</strong> mode to move servos manually.
</span>
<span class="sync-badge" id="controlSyncBadge">Synced</span>
</div>
<div class="slider-group">
<div class="slider-label-row">
<label for="sliderH">Horizontal Servo Angle (H)</label>
<span class="slider-value mono" id="sliderValH">90&deg;</span>
</div>
<input type="range" id="sliderH" min="0" max="180" step="1" value="90" disabled />
</div>
<div class="slider-group">
<div class="slider-label-row">
<label for="sliderV">Vertical Servo Angle (V)</label>
<span class="slider-value mono" id="sliderValV">90&deg;</span>
</div>
<input type="range" id="sliderV" min="0" max="180" step="1" value="90" disabled />
</div>
<div class="manual-actions">
<button type="button" class="btn btn-secondary" id="centerServosBtn" disabled>
Center (90&deg; / 90&deg;)
</button>
</div>
</div>
</article>
</section>
<section class="card panel telemetry-panel" aria-label="Real-Time Telemetry Chart">
<div class="panel-header telemetry-header">
<div>
<h2>Real-Time Telemetry History</h2>
<p class="panel-subtitle">
Last 60 readings &middot; <span class="mono" id="historyCountText">0 / 60 points</span>
</p>
</div>
<div class="telemetry-toolbar">
<div class="series-toggles" id="seriesToggles">
<button type="button" class="series-pill is-active" data-series="temperature">
<span class="series-dot dot-temp"></span>Temp (&deg;C)
</button>
<button type="button" class="series-pill is-active" data-series="humidity">
<span class="series-dot dot-hum"></span>Humidity (%)
</button>
<button type="button" class="series-pill is-active" data-series="airQualityRaw">
<span class="series-dot dot-air"></span>Air (Raw)
</button>
</div>
<div class="telemetry-actions">
<button type="button" class="btn btn-secondary btn-sm" id="pausePollingBtn">Pause</button>
<button type="button" class="btn btn-secondary btn-sm" id="clearHistoryBtn">Clear</button>
</div>
</div>
</div>
<div class="chart-box chart-telemetry">
<canvas id="telemetryChart" aria-label="Real-time temperature, humidity, and air quality telemetry chart"></canvas>
</div>
</section>
</main>
</div>
</body>
</html>)DASHBOARD";

#endif
