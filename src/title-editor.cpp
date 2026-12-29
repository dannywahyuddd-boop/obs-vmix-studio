/*
OBS vMix Studio UI - Title Editor Module (Engine V2)
Copyright (C) 2026 Multimaxx Production

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
*/

#include "title-editor.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QAction>
#include <QCheckBox>
#include <QColor>
#include <QColorDialog>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QFont>
#include <QFontComboBox>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMenu>
#include <QMessageBox>
#include <QPlainTextEdit>
#include <QPointer>
#include <QPushButton>
#include <QSaveFile>
#include <QSettings>
#include <QSlider>
#include <QSpinBox>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <vector>

namespace vmix_title {

namespace {

constexpr int TEMPLATE_COUNT = 4;
constexpr int ACCENT_COUNT = 5;
constexpr int ANIM_COUNT = 6;
constexpr int EASE_COUNT = 4;
const char *ENGINE_MARKER = "VMIX_TITLE_ENGINE_V2";

struct AccentSpec {
	const char *name;
	const char *primary;
	const char *glow;
	const char *text_on_primary;
};

constexpr std::array<AccentSpec, ACCENT_COUNT> ACCENTS = {{
	{"Broadcast Blue", "#2563eb", "#60a5fa", "#ffffff"},
	{"Studio Green", "#16a34a", "#4ade80", "#ffffff"},
	{"News Red", "#dc2626", "#f87171", "#ffffff"},
	{"Wedding Gold", "#d97706", "#fbbf24", "#ffffff"},
	{"Clean White", "#e2e8f0", "#ffffff", "#0f172a"},
}};

struct TitleDesign {
	QString accent_hex = "#2563eb";
	QString bg_hex = "#0f172a";
	int bg_opacity = 93;
	QString head_hex = "#ffffff";
	QString sub_hex = "#93c5fd";
	QString font_family = "Segoe UI";
	int head_size = 42;
	int sub_size = 24;
	bool bold_head = true;
	bool uppercase_head = false;
	bool text_shadow = true;
	int radius = 8;
	int pad_pct = 100;
	int pos_x = 0;
	int pos_y = 0;
	int scale_pct = 100;
	int anim_type = 0;
	int ease_type = 0;
	int in_dur_ms = 450;
	int out_dur_ms = 350;
	int auto_hide_sec = 0;
};

struct TitlePreset {
	QString label;
	QString headline;
	QString subtitle;
	int template_id = 0;
	int accent_id = 0;
	bool has_design = false;
	TitleDesign design;
};

struct TitleConfig {
	std::string scene_name;
	QString folder_id;
	int template_id = 0;
	int accent_id = 0;
	QString headline = "NAMA PEMBICARA";
	QString subtitle = "Jabatan / Keterangan Acara";
	int ticker_speed = 5;
	int ticker_mode = 0;
	int ticker_dir = 0;
	QString ticker_sep = QString::fromUtf8("  \xE2\x80\xA2  ");
	bool ticker_show_badge = true;
	bool visible = true;
	bool replay_flag = false;
	uint64_t anim_seq = 1;
	uint64_t revision = 1;
	TitleDesign design;
	std::vector<TitlePreset> presets;
};

const char *HTML_PART_1 = R"HTML(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8">
<!-- VMIX_TITLE_ENGINE_V2 -->
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body {
    width: 1920px;
    height: 1080px;
    overflow: hidden;
    background: transparent;
    font-family: var(--font-family, "Segoe UI", Arial, sans-serif);
    -webkit-font-smoothing: antialiased;
  }
  .tpl {
    position: absolute;
    inset: 0;
    pointer-events: none;
    visibility: hidden;
  }
  .tpl.tpl-current { visibility: visible; }

  .anim-box {
    opacity: 0;
    transform: var(--off-transform, translate3d(-84px, 0, 0));
    transition:
      transform var(--out-dur, 350ms) var(--ease, cubic-bezier(0.22, 1, 0.36, 1)),
      opacity var(--out-dur, 350ms) ease;
    will-change: transform, opacity;
  }
  .anim-box.show {
    opacity: 1;
    transform: translate3d(0, 0, 0) scale(1);
    transition:
      transform var(--in-dur, 450ms) var(--ease, cubic-bezier(0.22, 1, 0.36, 1)),
      opacity var(--in-dur, 450ms) ease;
  }
  .anim-box.use-wipe {
    opacity: 1;
    transform: translate3d(0, 0, 0) scale(1);
    clip-path: inset(0 100% 0 0);
    transition:
      clip-path var(--out-dur, 350ms) var(--ease, cubic-bezier(0.22, 1, 0.36, 1)),
      opacity var(--out-dur, 350ms) ease;
    will-change: clip-path, opacity;
  }
  .anim-box.use-wipe.show {
    clip-path: inset(0 0 0 0);
    transition:
      clip-path var(--in-dur, 450ms) var(--ease, cubic-bezier(0.22, 1, 0.36, 1)),
      opacity var(--in-dur, 450ms) ease;
  }
)HTML";

const char *HTML_PART_2 = R"HTML(
  /* Template 0: Lower Third Modern */
  .l3-pos {
    position: absolute;
    left: 96px;
    bottom: 96px;
    transform-origin: left bottom;
    transform: translate3d(var(--pos-x, 0px), var(--pos-y, 0px), 0) scale(var(--scale, 1));
  }
  .l3-wrap {
    display: flex;
    align-items: stretch;
    max-width: 1420px;
  }
  .l3-bar {
    flex: 0 0 12px;
    background: var(--accent, #2563eb);
    border-radius: var(--radius, 8px) 0 0 var(--radius, 8px);
    box-shadow: 0 0 18px var(--accent-glow, #60a5fa);
  }
  .l3-card {
    background: var(--card-bg, rgba(15, 23, 42, 0.93));
    border: 1px solid var(--card-border, rgba(148, 163, 184, 0.24));
    border-left: none;
    border-radius: 0 var(--radius, 8px) var(--radius, 8px) 0;
    padding: calc(16px * var(--pad, 1)) calc(32px * var(--pad, 1))
             calc(16px * var(--pad, 1)) calc(24px * var(--pad, 1));
    min-width: 400px;
  }
  .l3-head {
    color: var(--head-color, #ffffff);
    font-size: var(--head-size, 42px);
    font-weight: var(--head-weight, 800);
    text-transform: var(--head-upper, none);
    text-shadow: var(--txt-shadow, 0 2px 8px rgba(0, 0, 0, 0.65));
    letter-spacing: 0.3px;
    line-height: 1.15;
  }
  .l3-sub {
    margin-top: 6px;
    color: var(--sub-color, #93c5fd);
    font-size: var(--sub-size, 24px);
    font-weight: 600;
    text-shadow: var(--txt-shadow, 0 2px 8px rgba(0, 0, 0, 0.55));
    letter-spacing: 0.3px;
    line-height: 1.25;
  }

  /* Template 1: Running Text / Ticker */
  .tk-pos {
    position: absolute;
    left: 0;
    right: 0;
    bottom: 42px;
    transform-origin: center bottom;
    transform: translate3d(var(--pos-x, 0px), var(--pos-y, 0px), 0) scale(var(--scale, 1));
  }
  .tk-wrap {
    display: flex;
    align-items: stretch;
    min-height: calc(58px * var(--pad, 1));
    background: var(--card-bg, rgba(11, 15, 20, 0.94));
    border-top: 3px solid var(--accent, #2563eb);
    border-bottom: 1px solid var(--card-border, rgba(148, 163, 184, 0.18));
    border-radius: var(--radius, 0px);
    overflow: hidden;
  }
  .tk-badge {
    flex: 0 0 auto;
    display: flex;
    align-items: center;
    padding: 8px calc(28px * var(--pad, 1));
    background: var(--accent, #2563eb);
    color: var(--accent-fg, #ffffff);
    font-size: var(--head-size, 26px);
    font-weight: var(--head-weight, 800);
    text-transform: var(--head-upper, uppercase);
    letter-spacing: 1px;
    z-index: 2;
    box-shadow: 4px 0 14px rgba(0, 0, 0, 0.35);
  }
  .tk-track {
    flex: 1 1 auto;
    overflow: hidden;
    display: flex;
    align-items: center;
    position: relative;
  }
  .tk-rail {
    display: flex;
    align-items: center;
    white-space: nowrap;
    will-change: transform;
    transform: translate3d(0, 0, 0);
  }
  .tk-unit {
    display: inline-block;
    white-space: nowrap;
    color: var(--sub-color, #f8fafc);
    font-size: var(--sub-size, 28px);
    font-weight: 600;
    text-shadow: var(--txt-shadow, 0 2px 6px rgba(0, 0, 0, 0.65));
    letter-spacing: 0.4px;
    padding: 8px 0;
  }
  .tk-sep {
    color: var(--accent-glow, #60a5fa);
    font-weight: 800;
  }
)HTML";

const char *HTML_PART_3 = R"HTML(
  /* Template 2: Event / Wedding Title */
  .ev-pos {
    position: absolute;
    left: 50%;
    bottom: 108px;
    transform-origin: center bottom;
    transform: translate3d(calc(-50% + var(--pos-x, 0px)), var(--pos-y, 0px), 0) scale(var(--scale, 1));
  }
  .ev-wrap {
    min-width: 680px;
    max-width: 1520px;
    padding: calc(24px * var(--pad, 1)) calc(52px * var(--pad, 1));
    text-align: center;
    background: var(--card-bg, rgba(15, 23, 42, 0.93));
    border: 1px solid var(--card-border, rgba(255, 255, 255, 0.16));
    border-top: 4px solid var(--accent, #d97706);
    border-radius: var(--radius, 10px);
  }
  .ev-head {
    color: var(--head-color, #ffffff);
    font-family: var(--font-family, Georgia, "Times New Roman", serif);
    font-size: var(--head-size, 54px);
    font-weight: var(--head-weight, 700);
    text-transform: var(--head-upper, none);
    text-shadow: var(--txt-shadow, 0 3px 10px rgba(0, 0, 0, 0.65));
    letter-spacing: 1px;
    line-height: 1.15;
  }
  .ev-line {
    width: 140px;
    height: 3px;
    margin: 14px auto;
    background: var(--accent, #d97706);
    border-radius: 2px;
  }
  .ev-sub {
    color: var(--sub-color, #e2e8f0);
    font-size: var(--sub-size, 24px);
    font-weight: 600;
    text-shadow: var(--txt-shadow, 0 2px 6px rgba(0, 0, 0, 0.55));
    letter-spacing: 2px;
    text-transform: uppercase;
  }

  /* Template 3: Broadcast Pill / Glass Bar */
  .pl-pos {
    position: absolute;
    left: 96px;
    bottom: 92px;
    transform-origin: left bottom;
    transform: translate3d(var(--pos-x, 0px), var(--pos-y, 0px), 0) scale(var(--scale, 1));
  }
  .pl-wrap {
    display: inline-flex;
    align-items: center;
    gap: 18px;
    max-width: 1520px;
    padding: calc(10px * var(--pad, 1)) calc(26px * var(--pad, 1))
             calc(10px * var(--pad, 1)) calc(10px * var(--pad, 1));
    background: var(--card-bg, rgba(15, 23, 42, 0.90));
    border: 1px solid var(--card-border, rgba(255, 255, 255, 0.2));
    border-radius: var(--radius, 36px);
  }
  .pl-pill {
    flex: 0 0 auto;
    padding: calc(10px * var(--pad, 1)) calc(22px * var(--pad, 1));
    background: var(--accent, #2563eb);
    color: var(--accent-fg, #ffffff);
    font-size: var(--head-size, 30px);
    font-weight: var(--head-weight, 800);
    text-transform: var(--head-upper, uppercase);
    border-radius: calc(var(--radius, 36px) * 0.85);
    letter-spacing: 0.6px;
  }
  .pl-sub {
    color: var(--sub-color, #f8fafc);
    font-size: var(--sub-size, 26px);
    font-weight: 600;
    text-shadow: var(--txt-shadow, 0 2px 6px rgba(0, 0, 0, 0.6));
  }
</style>
</head>
<body>
  <div id="tpl0" class="tpl"><div class="l3-pos"><div id="box0" class="anim-box l3-wrap">
    <div class="l3-bar"></div>
    <div class="l3-card"><div id="l3Head" class="l3-head"></div><div id="l3Sub" class="l3-sub"></div></div>
  </div></div></div>
  <div id="tpl1" class="tpl"><div class="tk-pos"><div id="box1" class="anim-box tk-wrap">
    <div id="tkBadge" class="tk-badge"></div>
    <div id="tkTrack" class="tk-track"><div id="tkRail" class="tk-rail"></div></div>
  </div></div></div>
  <div id="tpl2" class="tpl"><div class="ev-pos"><div id="box2" class="anim-box ev-wrap">
    <div id="evHead" class="ev-head"></div><div class="ev-line"></div><div id="evSub" class="ev-sub"></div>
  </div></div></div>
  <div id="tpl3" class="tpl"><div class="pl-pos"><div id="box3" class="anim-box pl-wrap">
    <div id="plHead" class="pl-pill"></div><div id="plSub" class="pl-sub"></div>
  </div></div></div>
)HTML";

const char *HTML_PART_4 = R"HTML(
<script>
  var lastRev = -1;
  var curTpl = -1;
  var curVisible = false;
  var curAnimSeq = -1;
  var curOutDur = 350;
  var hideTimers = [null, null, null, null];

  var tkRaf = null;
  var tkLastTs = 0;
  var tkOffset = 0;
  var tkUnitW = 0;
  var tkSpeedPx = 180;
  var tkMode = 0;
  var tkDir = 0;
  var tkSig = "";
  var tkPendingMeasure = false;

  var OFF_TX = [
    "translate3d(-96px, 0, 0)",
    "translate3d(0, 88px, 0)",
    "translate3d(96px, 0, 0)",
    "translate3d(0, 0, 0)",
    "scale(0.84)",
    "translate3d(0, 0, 0)"
  ];
  var EASES = [
    "cubic-bezier(0.22, 1, 0.36, 1)",
    "cubic-bezier(0.4, 0, 0.2, 1)",
    "ease-in-out",
    "cubic-bezier(0.34, 1.56, 0.64, 1)"
  ];

  function calcTickerPx(spd) {
    var s = Math.max(1, Math.min(10, spd || 5));
    return 30 + (s * 24) + (s * s * 1.3);
  }

  function stopTicker() {
    if (tkRaf !== null) {
      cancelAnimationFrame(tkRaf);
      tkRaf = null;
    }
    tkLastTs = 0;
  }

  function measureAndFillTicker(resetPos) {
    var track = document.getElementById("tkTrack");
    var rail = document.getElementById("tkRail");
    if (!track || !rail) return false;
    var first = rail.querySelector(".tk-unit");
    if (!first) return false;
    var tw = track.getBoundingClientRect().width;
    var uw = first.getBoundingClientRect().width;
    if (tw < 20 || uw < 5) {
      tkPendingMeasure = true;
      return false;
    }
    tkPendingMeasure = false;
    tkUnitW = uw;
    if (tkMode === 0) {
      var needed = Math.min(24, Math.max(2, Math.ceil((tw + uw) / uw) + 1));
      var cur = rail.querySelectorAll(".tk-unit").length;
      while (cur < needed) {
        rail.appendChild(first.cloneNode(true));
        cur++;
      }
      if (resetPos || tkOffset <= -tkUnitW || tkOffset > 0) {
        tkOffset = (tkDir === 0) ? 0 : -tkUnitW;
      }
    } else {
      if (resetPos) {
        tkOffset = (tkDir === 0) ? tw : -tkUnitW;
      }
    }
    rail.style.transform = "translate3d(" + tkOffset.toFixed(2) + "px, 0, 0)";
    return true;
  }

  function buildTickerDom(text, sep, mode, dir, sig, forceReset) {
    var rail = document.getElementById("tkRail");
    if (!rail) return;
    tkMode = mode;
    tkDir = dir;
    if (sig === tkSig && !forceReset) {
      if (tkPendingMeasure) measureAndFillTicker(false);
      return;
    }
    tkSig = sig;
    while (rail.firstChild) rail.removeChild(rail.firstChild);
    var unit = document.createElement("span");
    unit.className = "tk-unit";
    var body = document.createTextNode(text || " ");
    unit.appendChild(body);
    if (mode === 0) {
      var sp = document.createElement("span");
      sp.className = "tk-sep";
      sp.textContent = sep || "  \u2022  ";
      unit.appendChild(sp);
    }
    rail.appendChild(unit);
    measureAndFillTicker(true);
  }
)HTML";

const char *HTML_PART_5 = R"HTML(
  function tickFrame(ts) {
    if (!tkLastTs) tkLastTs = ts;
    var dt = Math.min(0.05, Math.max(0, (ts - tkLastTs) / 1000));
    tkLastTs = ts;

    var track = document.getElementById("tkTrack");
    var rail = document.getElementById("tkRail");
    if (track && rail) {
      if (tkPendingMeasure || tkUnitW < 5) {
        measureAndFillTicker(false);
      }
      if (tkUnitW >= 5) {
        var tw = track.getBoundingClientRect().width;
        if (tkMode === 0) {
          if (tkDir === 0) {
            tkOffset -= tkSpeedPx * dt;
            if (tkOffset <= -tkUnitW) tkOffset += tkUnitW;
          } else {
            tkOffset += tkSpeedPx * dt;
            if (tkOffset >= 0) tkOffset -= tkUnitW;
          }
        } else {
          if (tkDir === 0) {
            tkOffset -= tkSpeedPx * dt;
            if (tkOffset < -tkUnitW) tkOffset = tw;
          } else {
            tkOffset += tkSpeedPx * dt;
            if (tkOffset > tw) tkOffset = -tkUnitW;
          }
        }
        rail.style.transform = "translate3d(" + tkOffset.toFixed(2) + "px, 0, 0)";
      }
    }
    tkRaf = requestAnimationFrame(tickFrame);
  }

  function startTicker() {
    if (tkRaf === null) {
      tkLastTs = 0;
      tkRaf = requestAnimationFrame(tickFrame);
    }
  }

  function showAnimated(tplIdx, doRestart) {
    if (hideTimers[tplIdx]) { clearTimeout(hideTimers[tplIdx]); hideTimers[tplIdx] = null; }
    var tplEl = document.getElementById("tpl" + tplIdx);
    var box = document.getElementById("box" + tplIdx);
    if (!tplEl || !box) return;
    tplEl.classList.add("tpl-current");
    if (doRestart || !box.classList.contains("show")) {
      box.style.transition = "none";
      box.classList.remove("show");
      void box.offsetWidth;
      box.style.transition = "";
      requestAnimationFrame(function() {
        requestAnimationFrame(function() { box.classList.add("show"); });
      });
    }
  }

  function hideAnimated(tplIdx, delayMs) {
    var tplEl = document.getElementById("tpl" + tplIdx);
    var box = document.getElementById("box" + tplIdx);
    if (!tplEl || !box) return;
    box.classList.remove("show");
    if (hideTimers[tplIdx]) clearTimeout(hideTimers[tplIdx]);
    hideTimers[tplIdx] = setTimeout(function() {
      hideTimers[tplIdx] = null;
      if (!box.classList.contains("show")) {
        tplEl.classList.remove("tpl-current");
        if (tplIdx === 1) stopTicker();
      }
    }, Math.max(80, delayMs + 80));
  }

  window.__vmixApplyState = function(s) {
    if (!s || s.rev === lastRev) return;
    lastRev = s.rev;

    var root = document.documentElement;
    var tpl = Math.max(0, Math.min(3, s.template || 0));
    var aType = Math.max(0, Math.min(5, s.animType || 0));
    var eType = Math.max(0, Math.min(3, s.easeType || 0));
    var inDur = Math.max(100, s.inDur || 450);
    var outDur = Math.max(100, s.outDur || 350);
    curOutDur = outDur;

    root.style.setProperty("--accent", s.accent || "#2563eb");
    root.style.setProperty("--accent-glow", s.glow || "#60a5fa");
    root.style.setProperty("--accent-fg", s.fg || "#ffffff");
    root.style.setProperty("--card-bg", s.cardBg || "rgba(15, 23, 42, 0.93)");
    root.style.setProperty("--card-border", s.cardBorder || "rgba(148, 163, 184, 0.24)");
    root.style.setProperty("--head-color", s.headColor || "#ffffff");
    root.style.setProperty("--sub-color", s.subColor || "#93c5fd");
    root.style.setProperty("--font-family", s.fontCss || '"Segoe UI", Arial, sans-serif');
    root.style.setProperty("--head-size", (s.headSize || 42) + "px");
    root.style.setProperty("--sub-size", (s.subSize || 24) + "px");
    root.style.setProperty("--head-weight", s.boldHead ? "800" : "500");
    root.style.setProperty("--head-upper", s.uppercaseHead ? "uppercase" : "none");
    root.style.setProperty("--txt-shadow", s.textShadow ? "0 2px 10px rgba(0, 0, 0, 0.72)" : "none");
    root.style.setProperty("--radius", (s.radius || 0) + "px");
    root.style.setProperty("--pad", ((s.padPct || 100) / 100).toFixed(2));
    root.style.setProperty("--pos-x", (s.posX || 0) + "px");
    root.style.setProperty("--pos-y", (s.posY || 0) + "px");
    root.style.setProperty("--scale", ((s.scalePct || 100) / 100).toFixed(2));
    root.style.setProperty("--off-transform", OFF_TX[aType]);
    root.style.setProperty("--ease", EASES[eType]);
    root.style.setProperty("--in-dur", inDur + "ms");
    root.style.setProperty("--out-dur", outDur + "ms");

    for (var i = 0; i < 4; i++) {
      var bx = document.getElementById("box" + i);
      if (bx) bx.classList.toggle("use-wipe", aType === 5);
    }

    document.getElementById("l3Head").textContent = s.headline || "";
    var l3Sub = document.getElementById("l3Sub");
    l3Sub.textContent = s.subtitle || "";
    l3Sub.style.display = s.subtitle ? "block" : "none";

    var tkBadge = document.getElementById("tkBadge");
    var showBadge = !!s.tickerShowBadge && !!(s.headline && s.headline.trim());
    tkBadge.textContent = s.headline || "";
    tkBadge.style.display = showBadge ? "flex" : "none";

    tkSpeedPx = calcTickerPx(s.speed);
    var tText = (s.subtitle || "").replace(/\r?\n/g, "  ");
    var tSep = s.tickerSep || "  \u2022  ";
    var tMode = s.tickerMode ? 1 : 0;
    var tDir = s.tickerDir ? 1 : 0;
    var sig = [tText, tSep, tMode, tDir, s.subSize, s.fontCss, s.tickerShowBadge ? 1 : 0].join("||");
    buildTickerDom(tText, tSep, tMode, tDir, sig, false);

    document.getElementById("evHead").textContent = s.headline || "";
    document.getElementById("evSub").textContent = s.subtitle || "";

    var plHead = document.getElementById("plHead");
    plHead.textContent = s.headline || "";
    plHead.style.display = s.headline ? "block" : "none";
    document.getElementById("plSub").textContent = s.subtitle || "";

    var vis = !!s.visible;
    var seqChanged = (s.animSeq !== curAnimSeq);
    var tplChanged = (tpl !== curTpl);

    if (tplChanged && curTpl >= 0 && curTpl < 4) {
      hideAnimated(curTpl, Math.min(200, outDur));
    }

    if (vis) {
      var restart = tplChanged || !curVisible || (seqChanged && !!s.replay);
      showAnimated(tpl, restart);
      if (tpl === 1) {
        measureAndFillTicker(false);
        startTicker();
      } else {
        stopTicker();
      }
    } else {
      hideAnimated(tpl, outDur);
    }

    curTpl = tpl;
    curVisible = vis;
    curAnimSeq = s.animSeq;
  };

  function pollState() {
    var sc = document.createElement("script");
    sc.src = "state.js?t=" + Date.now();
    sc.onload = function() { sc.remove(); };
    sc.onerror = function() { sc.remove(); };
    document.body.appendChild(sc);
  }
  pollState();
  setInterval(pollState, 140);
</script>
</body>
</html>
)HTML";

std::map<std::string, TitleConfig> g_titles;
bool g_loaded = false;
QPointer<QDialog> g_editor_dialog;

TitleDesign make_default_design(int template_id, int accent_id = 0)
{
	TitleDesign d;
	const AccentSpec &acc = ACCENTS[static_cast<size_t>(std::clamp(accent_id, 0, ACCENT_COUNT - 1))];
	d.accent_hex = QString::fromUtf8(acc.primary);
	d.head_hex = "#ffffff";
	d.font_family = (template_id == 2) ? "Georgia" : "Segoe UI";
	d.uppercase_head = (template_id == 1 || template_id == 3);
	d.bg_hex = "#0f172a";
	d.bg_opacity = 93;
	d.bold_head = true;
	d.text_shadow = true;
	d.pad_pct = 100;
	d.pos_x = 0;
	d.pos_y = 0;
	d.scale_pct = 100;
	d.ease_type = 0;
	d.in_dur_ms = 450;
	d.out_dur_ms = 350;
	d.auto_hide_sec = 0;

	if (template_id == 1) {
		d.sub_hex = "#f8fafc";
		d.head_size = 26;
		d.sub_size = 28;
		d.radius = 0;
		d.anim_type = 1;
	} else if (template_id == 2) {
		d.accent_hex = "#d97706";
		d.sub_hex = "#e2e8f0";
		d.head_size = 54;
		d.sub_size = 24;
		d.radius = 10;
		d.anim_type = 1;
	} else if (template_id == 3) {
		d.sub_hex = "#f8fafc";
		d.head_size = 30;
		d.sub_size = 26;
		d.radius = 36;
		d.anim_type = 0;
	} else {
		d.sub_hex = QString::fromUtf8(acc.glow);
		d.head_size = 42;
		d.sub_size = 24;
		d.radius = 8;
		d.anim_type = 0;
	}
	return d;
}

void apply_design_theme(TitleDesign &d, int theme_id)
{
	switch (theme_id) {
	case 0: // Broadcast Dark Blue
		d.accent_hex = "#2563eb";
		d.bg_hex = "#0f172a";
		d.bg_opacity = 93;
		d.head_hex = "#ffffff";
		d.sub_hex = "#93c5fd";
		d.text_shadow = true;
		break;
	case 1: // Breaking News Red
		d.accent_hex = "#dc2626";
		d.bg_hex = "#111827";
		d.bg_opacity = 95;
		d.head_hex = "#ffffff";
		d.sub_hex = "#fecaca";
		d.uppercase_head = true;
		d.text_shadow = true;
		break;
	case 2: // Studio Green
		d.accent_hex = "#16a34a";
		d.bg_hex = "#0c1f17";
		d.bg_opacity = 93;
		d.head_hex = "#ffffff";
		d.sub_hex = "#86efac";
		d.text_shadow = true;
		break;
	case 3: // Wedding Gold Elegant
		d.accent_hex = "#d97706";
		d.bg_hex = "#14110b";
		d.bg_opacity = 92;
		d.head_hex = "#fff7ed";
		d.sub_hex = "#fde68a";
		d.font_family = "Georgia";
		d.text_shadow = true;
		break;
	case 4: // Clean Light
		d.accent_hex = "#2563eb";
		d.bg_hex = "#f8fafc";
		d.bg_opacity = 96;
		d.head_hex = "#0f172a";
		d.sub_hex = "#334155";
		d.text_shadow = false;
		break;
	case 5: // Transparent Minimal
		d.bg_opacity = 0;
		d.head_hex = "#ffffff";
		d.sub_hex = "#e2e8f0";
		d.text_shadow = true;
		break;
	default:
		break;
	}
}

QJsonObject design_to_json(const TitleDesign &d)
{
	QJsonObject o;
	o["accent_hex"] = d.accent_hex;
	o["bg_hex"] = d.bg_hex;
	o["bg_opacity"] = d.bg_opacity;
	o["head_hex"] = d.head_hex;
	o["sub_hex"] = d.sub_hex;
	o["font_family"] = d.font_family;
	o["head_size"] = d.head_size;
	o["sub_size"] = d.sub_size;
	o["bold_head"] = d.bold_head;
	o["uppercase_head"] = d.uppercase_head;
	o["text_shadow"] = d.text_shadow;
	o["radius"] = d.radius;
	o["pad_pct"] = d.pad_pct;
	o["pos_x"] = d.pos_x;
	o["pos_y"] = d.pos_y;
	o["scale_pct"] = d.scale_pct;
	o["anim_type"] = d.anim_type;
	o["ease_type"] = d.ease_type;
	o["in_dur_ms"] = d.in_dur_ms;
	o["out_dur_ms"] = d.out_dur_ms;
	o["auto_hide_sec"] = d.auto_hide_sec;
	return o;
}

TitleDesign design_from_json(const QJsonObject &o, const TitleDesign &fallback)
{
	TitleDesign d = fallback;
	if (o.contains("accent_hex"))
		d.accent_hex = o.value("accent_hex").toString(d.accent_hex);
	if (o.contains("bg_hex"))
		d.bg_hex = o.value("bg_hex").toString(d.bg_hex);
	d.bg_opacity = std::clamp(o.value("bg_opacity").toInt(d.bg_opacity), 0, 100);
	if (o.contains("head_hex"))
		d.head_hex = o.value("head_hex").toString(d.head_hex);
	if (o.contains("sub_hex"))
		d.sub_hex = o.value("sub_hex").toString(d.sub_hex);
	if (o.contains("font_family"))
		d.font_family = o.value("font_family").toString(d.font_family);
	d.head_size = std::clamp(o.value("head_size").toInt(d.head_size), 16, 96);
	d.sub_size = std::clamp(o.value("sub_size").toInt(d.sub_size), 12, 72);
	d.bold_head = o.value("bold_head").toBool(d.bold_head);
	d.uppercase_head = o.value("uppercase_head").toBool(d.uppercase_head);
	d.text_shadow = o.value("text_shadow").toBool(d.text_shadow);
	d.radius = std::clamp(o.value("radius").toInt(d.radius), 0, 40);
	d.pad_pct = std::clamp(o.value("pad_pct").toInt(d.pad_pct), 60, 160);
	d.pos_x = std::clamp(o.value("pos_x").toInt(d.pos_x), -600, 600);
	d.pos_y = std::clamp(o.value("pos_y").toInt(d.pos_y), -450, 450);
	d.scale_pct = std::clamp(o.value("scale_pct").toInt(d.scale_pct), 50, 150);
	d.anim_type = std::clamp(o.value("anim_type").toInt(d.anim_type), 0, ANIM_COUNT - 1);
	d.ease_type = std::clamp(o.value("ease_type").toInt(d.ease_type), 0, EASE_COUNT - 1);
	d.in_dur_ms = std::clamp(o.value("in_dur_ms").toInt(d.in_dur_ms), 150, 1500);
	d.out_dur_ms = std::clamp(o.value("out_dur_ms").toInt(d.out_dur_ms), 150, 1500);
	d.auto_hide_sec = std::clamp(o.value("auto_hide_sec").toInt(d.auto_hide_sec), 0, 60);
	return d;
}

QString sanitize_font_css(const QString &family)
{
	QString clean = family;
	clean.remove('"');
	clean.remove('\'');
	clean.remove(';');
	clean.remove('\\');
	clean = clean.trimmed();
	if (clean.isEmpty())
		clean = "Segoe UI";
	return QString("\"%1\", \"Segoe UI\", Arial, sans-serif").arg(clean);
}

QString contrast_fg_for(const QString &hex)
{
	QColor c(hex);
	if (!c.isValid())
		return "#ffffff";
	double lum = (0.299 * c.red()) + (0.587 * c.green()) + (0.114 * c.blue());
	return (lum > 175.0) ? "#0f172a" : "#ffffff";
}

QString glow_hex_for(const QString &hex)
{
	QColor c(hex);
	if (!c.isValid())
		return "#60a5fa";
	return c.lighter(135).name(QColor::HexRgb);
}

QString rgba_css_for(const QString &hex, int opacity_pct)
{
	QColor c(hex);
	if (!c.isValid())
		c = QColor("#0f172a");
	double a = std::clamp(opacity_pct, 0, 100) / 100.0;
	return QString("rgba(%1, %2, %3, %4)").arg(c.red()).arg(c.green()).arg(c.blue()).arg(a, 0, 'f', 2);
}

QString get_titles_root_dir()
{
	QString base = QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation);
	if (base.isEmpty()) {
		base = QDir::homePath();
	}
	QString dir = base + "/obs-vmix-studio/titles";
	QDir().mkpath(dir);
	return dir;
}

QString make_folder_id(const std::string &scene_name)
{
	uint64_t hash = 14695981039346656037ULL;
	for (unsigned char c : scene_name) {
		hash ^= static_cast<uint64_t>(c);
		hash *= 1099511628211ULL;
	}
	QString safe;
	for (unsigned char c : scene_name) {
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
			safe.append(QChar(c).toLower());
		} else if (c == ' ' || c == '-' || c == '_') {
			safe.append('_');
		}
		if (safe.size() >= 18)
			break;
	}
	if (safe.isEmpty())
		safe = "title";
	return QString("%1_%2").arg(safe).arg(hash, 8, 16, QChar('0'));
}

void write_bytes_atomic(const QString &path, const QByteArray &data)
{
	QSaveFile sf(path);
	if (sf.open(QIODevice::WriteOnly | QIODevice::Text)) {
		sf.write(data);
		if (sf.commit())
			return;
	}
	QFile f(path);
	if (f.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
		f.write(data);
		f.close();
	}
}

bool refresh_browser_item_cb(obs_scene_t *scene, obs_sceneitem_t *item, void *param)
{
	(void)scene;
	(void)param;
	obs_source_t *src = obs_sceneitem_get_source(item);
	if (!src)
		return true;
	const char *id = obs_source_get_id(src);
	if (id && std::strcmp(id, "browser_source") == 0) {
		if (proc_handler_t *ph = obs_source_get_proc_handler(src)) {
			calldata_t cd;
			calldata_init(&cd);
			proc_handler_call(ph, "refresh", &cd);
			calldata_free(&cd);
		}
	}
	return true;
}

void refresh_title_browser_sources(const std::string &scene_name)
{
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return;
	if (obs_scene_t *scene = obs_scene_from_source(src)) {
		obs_scene_enum_items(scene, refresh_browser_item_cb, nullptr);
	}
	obs_source_release(src);
}

bool html_needs_upgrade(const QString &html_path)
{
	QFile f(html_path);
	if (!f.exists() || !f.open(QIODevice::ReadOnly | QIODevice::Text))
		return true;
	QByteArray head = f.read(512);
	f.close();
	return !head.contains(ENGINE_MARKER);
}

void load_all_titles()
{
	if (g_loaded)
		return;
	g_loaded = true;

	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	QByteArray raw = settings.value("vmix_titles_json").toByteArray();
	if (raw.isEmpty())
		return;

	QJsonDocument doc = QJsonDocument::fromJson(raw);
	if (!doc.isArray())
		return;

	for (const QJsonValue &val : doc.array()) {
		if (!val.isObject())
			continue;
		QJsonObject obj = val.toObject();
		QString sname = obj.value("scene_name").toString();
		if (sname.isEmpty())
			continue;

		TitleConfig cfg;
		cfg.scene_name = sname.toUtf8().constData();
		cfg.folder_id = obj.value("folder_id").toString();
		if (cfg.folder_id.isEmpty()) {
			cfg.folder_id = make_folder_id(cfg.scene_name);
		}
		cfg.template_id = std::clamp(obj.value("template_id").toInt(0), 0, TEMPLATE_COUNT - 1);
		cfg.accent_id = std::clamp(obj.value("accent_id").toInt(0), 0, ACCENT_COUNT - 1);
		cfg.headline = obj.value("headline").toString("NAMA PEMBICARA");
		cfg.subtitle = obj.value("subtitle").toString("Jabatan / Keterangan Acara");
		cfg.ticker_speed = std::clamp(obj.value("ticker_speed").toInt(5), 1, 10);
		cfg.ticker_mode = std::clamp(obj.value("ticker_mode").toInt(0), 0, 1);
		cfg.ticker_dir = std::clamp(obj.value("ticker_dir").toInt(0), 0, 1);
		cfg.ticker_sep = obj.value("ticker_sep").toString(QString::fromUtf8("  \xE2\x80\xA2  "));
		cfg.ticker_show_badge = obj.value("ticker_show_badge").toBool(true);
		cfg.visible = obj.value("visible").toBool(true);
		cfg.anim_seq = static_cast<uint64_t>(std::max<qint64>(1, obj.value("anim_seq").toInteger(1)));
		cfg.revision = static_cast<uint64_t>(std::max<qint64>(1, obj.value("revision").toInteger(1)));

		TitleDesign base_design = make_default_design(cfg.template_id, cfg.accent_id);
		if (obj.contains("design") && obj.value("design").isObject()) {
			cfg.design = design_from_json(obj.value("design").toObject(), base_design);
		} else {
			cfg.design = base_design;
		}

		QJsonArray parr = obj.value("presets").toArray();
		for (const QJsonValue &pv : parr) {
			if (!pv.isObject())
				continue;
			QJsonObject po = pv.toObject();
			TitlePreset p;
			p.label = po.value("label").toString();
			p.headline = po.value("headline").toString();
			p.subtitle = po.value("subtitle").toString();
			p.template_id = std::clamp(po.value("template_id").toInt(cfg.template_id), 0,
						   TEMPLATE_COUNT - 1);
			p.accent_id = std::clamp(po.value("accent_id").toInt(cfg.accent_id), 0, ACCENT_COUNT - 1);
			if (po.contains("design") && po.value("design").isObject()) {
				p.has_design = true;
				p.design = design_from_json(po.value("design").toObject(),
							    make_default_design(p.template_id, p.accent_id));
			}
			if (!p.label.isEmpty() || !p.headline.isEmpty()) {
				if (p.label.isEmpty())
					p.label = p.headline;
				cfg.presets.push_back(p);
			}
		}

		g_titles[cfg.scene_name] = std::move(cfg);
	}
}

void save_all_titles()
{
	QJsonArray arr;
	for (const auto &kv : g_titles) {
		const TitleConfig &cfg = kv.second;
		QJsonObject obj;
		obj["scene_name"] = QString::fromUtf8(cfg.scene_name.c_str());
		obj["folder_id"] = cfg.folder_id;
		obj["template_id"] = cfg.template_id;
		obj["accent_id"] = cfg.accent_id;
		obj["headline"] = cfg.headline;
		obj["subtitle"] = cfg.subtitle;
		obj["ticker_speed"] = cfg.ticker_speed;
		obj["ticker_mode"] = cfg.ticker_mode;
		obj["ticker_dir"] = cfg.ticker_dir;
		obj["ticker_sep"] = cfg.ticker_sep;
		obj["ticker_show_badge"] = cfg.ticker_show_badge;
		obj["visible"] = cfg.visible;
		obj["anim_seq"] = static_cast<qint64>(cfg.anim_seq);
		obj["revision"] = static_cast<qint64>(cfg.revision);
		obj["design"] = design_to_json(cfg.design);

		QJsonArray parr;
		for (const auto &p : cfg.presets) {
			QJsonObject po;
			po["label"] = p.label;
			po["headline"] = p.headline;
			po["subtitle"] = p.subtitle;
			po["template_id"] = p.template_id;
			po["accent_id"] = p.accent_id;
			if (p.has_design) {
				po["design"] = design_to_json(p.design);
			}
			parr.append(po);
		}
		obj["presets"] = parr;
		arr.append(obj);
	}

	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	settings.setValue("vmix_titles_json", QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString write_title_files(TitleConfig &cfg, bool force_html, bool *did_upgrade_html = nullptr)
{
	QString dir_path = get_titles_root_dir() + "/" + cfg.folder_id;
	QDir().mkpath(dir_path);

	QString html_path = dir_path + "/index.html";
	bool upgraded = false;
	if (force_html || html_needs_upgrade(html_path)) {
		QByteArray html;
		html += HTML_PART_1;
		html += HTML_PART_2;
		html += HTML_PART_3;
		html += HTML_PART_4;
		html += HTML_PART_5;
		write_bytes_atomic(html_path, html);
		upgraded = true;
	}
	if (did_upgrade_html)
		*did_upgrade_html = upgraded;

	++cfg.revision;
	const TitleDesign &d = cfg.design;

	QJsonObject state;
	state["rev"] = static_cast<qint64>(cfg.revision);
	state["template"] = cfg.template_id;
	state["headline"] = cfg.headline;
	state["subtitle"] = cfg.subtitle;
	state["accent"] = d.accent_hex;
	state["glow"] = glow_hex_for(d.accent_hex);
	state["fg"] = contrast_fg_for(d.accent_hex);
	state["cardBg"] = rgba_css_for(d.bg_hex, d.bg_opacity);
	state["cardBorder"] = (d.bg_opacity <= 5) ? "transparent" : "rgba(148, 163, 184, 0.24)";
	state["headColor"] = d.head_hex;
	state["subColor"] = d.sub_hex;
	state["fontCss"] = sanitize_font_css(d.font_family);
	state["headSize"] = d.head_size;
	state["subSize"] = d.sub_size;
	state["boldHead"] = d.bold_head;
	state["uppercaseHead"] = d.uppercase_head;
	state["textShadow"] = d.text_shadow;
	state["radius"] = d.radius;
	state["padPct"] = d.pad_pct;
	state["posX"] = d.pos_x;
	state["posY"] = d.pos_y;
	state["scalePct"] = d.scale_pct;
	state["animType"] = d.anim_type;
	state["easeType"] = d.ease_type;
	state["inDur"] = d.in_dur_ms;
	state["outDur"] = d.out_dur_ms;
	state["speed"] = cfg.ticker_speed;
	state["tickerMode"] = cfg.ticker_mode;
	state["tickerDir"] = cfg.ticker_dir;
	state["tickerSep"] = cfg.ticker_sep;
	state["tickerShowBadge"] = cfg.ticker_show_badge;
	state["visible"] = cfg.visible;
	state["replay"] = cfg.replay_flag;
	state["animSeq"] = static_cast<qint64>(cfg.anim_seq);

	cfg.replay_flag = false;

	QByteArray payload = "window.__vmixApplyState(";
	payload += QJsonDocument(state).toJson(QJsonDocument::Compact);
	payload += ");\n";
	write_bytes_atomic(dir_path + "/state.js", payload);

	if (upgraded && !force_html) {
		refresh_title_browser_sources(cfg.scene_name);
	}
	return html_path;
}

std::string make_unique_name(const std::string &base)
{
	for (int idx = 1; idx < 1000; ++idx) {
		std::string candidate = base + " " + std::to_string(idx);
		if (obs_source_t *existing = obs_get_source_by_name(candidate.c_str())) {
			obs_source_release(existing);
		} else {
			return candidate;
		}
	}
	return base + " New";
}

bool create_obs_title_scene(const std::string &scene_name, int template_id)
{
	load_all_titles();

	if (obs_source_t *exists = obs_get_source_by_name(scene_name.c_str())) {
		obs_source_release(exists);
		return false;
	}

	TitleConfig cfg;
	cfg.scene_name = scene_name;
	cfg.folder_id = make_folder_id(scene_name);
	cfg.template_id = std::clamp(template_id, 0, TEMPLATE_COUNT - 1);
	cfg.accent_id = (cfg.template_id == 2) ? 3 : 0;
	cfg.visible = true;
	cfg.design = make_default_design(cfg.template_id, cfg.accent_id);

	if (cfg.template_id == 0) {
		cfg.headline = "NAMA PEMBICARA";
		cfg.subtitle = "Jabatan / Narasumber";
	} else if (cfg.template_id == 1) {
		cfg.headline = "LIVE INFO";
		cfg.subtitle = "Selamat datang di siaran langsung kami • Ikuti informasi terbaru di layar Anda";
		cfg.ticker_speed = 5;
		cfg.ticker_mode = 0;
	} else if (cfg.template_id == 2) {
		cfg.headline = "THE WEDDING OF";
		cfg.subtitle = "NAMA MEMPELAI • TANGGAL ACARA";
	} else {
		cfg.headline = "TOPIK";
		cfg.subtitle = "Segmen Talkshow & Diskusi Langsung";
	}

	cfg.presets.push_back({"Default", cfg.headline, cfg.subtitle, cfg.template_id, cfg.accent_id, true, cfg.design});
	QString html_path = write_title_files(cfg, true);

	obs_scene_t *scene = obs_scene_create(scene_name.c_str());
	if (!scene)
		return false;

	obs_data_t *settings = obs_data_create();
	obs_data_set_bool(settings, "is_local_file", true);
	obs_data_set_string(settings, "local_file", html_path.toUtf8().constData());
	obs_data_set_int(settings, "width", 1920);
	obs_data_set_int(settings, "height", 1080);
	obs_data_set_bool(settings, "fps_custom", true);
	obs_data_set_int(settings, "fps", 60);
	obs_data_set_bool(settings, "shutdown", false);
	obs_data_set_bool(settings, "restart_when_active", false);

	std::string src_name = make_unique_name(scene_name + " GT");
	obs_source_t *browser = obs_source_create("browser_source", src_name.c_str(), settings, nullptr);
	obs_data_release(settings);

	if (browser) {
		obs_sceneitem_t *item = obs_scene_add(scene, browser);
		if (item) {
			struct obs_video_info ovi = {};
			if (obs_get_video_info(&ovi) && ovi.base_width > 0 && ovi.base_height > 0) {
				struct vec2 bounds = {static_cast<float>(ovi.base_width),
						      static_cast<float>(ovi.base_height)};
				obs_sceneitem_set_bounds_type(item, OBS_BOUNDS_SCALE_INNER);
				obs_sceneitem_set_bounds(item, &bounds);
			}
		}
		obs_source_release(browser);
	}

	obs_scene_release(scene);
	g_titles[scene_name] = std::move(cfg);
	save_all_titles();
	return true;
}

std::vector<std::string> get_existing_title_scenes()
{
	load_all_titles();
	std::vector<std::string> result;

	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	for (size_t i = 0; i < scenes.sources.num; ++i) {
		const char *raw = obs_source_get_name(scenes.sources.array[i]);
		if (raw && g_titles.find(std::string(raw)) != g_titles.end()) {
			result.emplace_back(raw);
		}
	}
	obs_frontend_source_list_free(&scenes);
	return result;
}

QString to_title_case(const QString &input)
{
	QString out = input.toLower();
	bool cap_next = true;
	for (int i = 0; i < out.size(); ++i) {
		if (out[i].isLetter()) {
			if (cap_next)
				out[i] = out[i].toUpper();
			cap_next = false;
		} else {
			cap_next = (out[i].isSpace() || out[i] == '-' || out[i] == '/');
		}
	}
	return out;
}

class VmixTitleEditorDialog : public QDialog {
public:
	explicit VmixTitleEditorDialog(QWidget *parent = nullptr) : QDialog(parent)
	{
		setWindowTitle("vMix Title Editor v2");
		setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
		resize(860, 560);
		setMinimumSize(760, 500);
		const char *dlg_css =
			"QDialog { background-color: #131820; color: #f1f5f9; }"
			"QLabel { color: #cbd5e1; font-size: 11px; font-weight: 600; }"
			"QLineEdit, QPlainTextEdit, QComboBox, QSpinBox {"
			" background-color: #0b0f14; color: #f8fafc;"
			" border: 1px solid #334155; border-radius: 3px; padding: 4px 7px; font-size: 12px; }"
			"QComboBox QAbstractItemView { background-color: #161b22; color: #f8fafc;"
			" selection-background-color: #2563eb; border: 1px solid #334155; }"
			"QTabWidget::pane { background-color: #161b22; border: 1px solid #2b3544; border-radius: 4px; }"
			"QTabBar::tab { background-color: #1e2631; color: #94a3b8; border: 1px solid #2b3544;"
			" padding: 6px 16px; margin-right: 3px; border-top-left-radius: 4px;"
			" border-top-right-radius: 4px; font-weight: 700; font-size: 11px; }"
			"QTabBar::tab:selected { background-color: #2563eb; color: #ffffff; border-color: #60a5fa; }"
			"QListWidget { background-color: #0b0f14; color: #e2e8f0;"
			" border: 1px solid #334155; border-radius: 3px; font-size: 12px; }"
			"QListWidget::item { padding: 6px 8px; border-bottom: 1px solid #1e293b; }"
			"QListWidget::item:selected { background-color: #2563eb; color: #ffffff; }"
			"QCheckBox { color: #cbd5e1; font-size: 11px; }"
			"QSlider::groove:horizontal { background: #090c10; height: 6px; border-radius: 3px; }"
			"QSlider::sub-page:horizontal { background: #2563eb; border-radius: 3px; }"
			"QSlider::handle:horizontal { background: #e2e8f0; border: 1px solid #475569;"
			" width: 14px; margin: -4px 0; border-radius: 7px; }";
		setStyleSheet(dlg_css);

		auto_hide_timer_ = new QTimer(this);
		auto_hide_timer_->setSingleShot(true);
		QObject::connect(auto_hide_timer_, &QTimer::timeout, [this]() { set_title_visible(false, false); });

		auto *root = new QVBoxLayout(this);
		root->setContentsMargins(10, 8, 10, 10);
		root->setSpacing(8);

		// Top Menu / Input Bar
		auto *top_row = new QHBoxLayout();
		top_row->setSpacing(6);

		const char *menu_btn_css =
			"QPushButton { background-color: #1e2631; color: #f1f5f9; border: 1px solid #354254;"
			" border-radius: 3px; padding: 5px 11px; font-size: 11px; font-weight: 700; }"
			"QPushButton:hover { background-color: #334155; }";

		auto *btn_edit_menu = new QPushButton("Edit \xE2\x96\xBE", this);
		btn_edit_menu->setStyleSheet(menu_btn_css);
		QObject::connect(btn_edit_menu, &QPushButton::clicked, [this, btn_edit_menu]() {
			open_edit_menu(btn_edit_menu->mapToGlobal(QPoint(0, btn_edit_menu->height())));
		});

		auto *btn_design_menu = new QPushButton("Desain \xE2\x96\xBE", this);
		btn_design_menu->setStyleSheet(menu_btn_css);
		QObject::connect(btn_design_menu, &QPushButton::clicked, [this, btn_design_menu]() {
			open_design_menu(btn_design_menu->mapToGlobal(QPoint(0, btn_design_menu->height())));
		});

		auto *sc_lbl = new QLabel("Title Input:", this);
		scene_combo_ = new QComboBox(this);
		scene_combo_->setMinimumWidth(200);

		auto *btn_new = new QPushButton("+ New Title", this);
		btn_new->setStyleSheet("QPushButton { background-color: #2563eb; color: #ffffff;"
				       " border: 1px solid #60a5fa; border-radius: 3px;"
				       " padding: 5px 12px; font-weight: 700; }"
				       "QPushButton:hover { background-color: #1d4ed8; }");

		top_row->addWidget(btn_edit_menu);
		top_row->addWidget(btn_design_menu);
		top_row->addSpacing(8);
		top_row->addWidget(sc_lbl);
		top_row->addWidget(scene_combo_, 1);
		top_row->addWidget(btn_new);
		root->addLayout(top_row);

		auto *body = new QHBoxLayout();
		body->setSpacing(10);

		// Left Container: Tabs + Live Controls
		auto *left_col = new QVBoxLayout();
		left_col->setSpacing(8);

		tabs_ = new QTabWidget(this);
		tabs_->addTab(build_edit_tab(), "Edit");
		tabs_->addTab(build_design_tab(), "Desain");
		tabs_->addTab(build_anim_tab(), "Animasi");
		left_col->addWidget(tabs_, 1);

		auto *btn_apply = new QPushButton("UPDATE LIVE (Terapkan Teks & Desain)", this);
		btn_apply->setFixedHeight(33);
		btn_apply->setStyleSheet("QPushButton { background-color: #2563eb; color: #ffffff;"
					 " border: 1px solid #60a5fa; border-radius: 3px;"
					 " font-weight: 700; font-size: 12px; }"
					 "QPushButton:hover { background-color: #1d4ed8; }");
		left_col->addWidget(btn_apply);

		auto *anim_row = new QHBoxLayout();
		anim_row->setSpacing(6);
		btn_show_ = new QPushButton("ANIMATE IN (SHOW)", this);
		btn_show_->setFixedHeight(34);
		btn_replay_ = new QPushButton("REPLAY IN", this);
		btn_replay_->setFixedHeight(34);
		btn_replay_->setMaximumWidth(96);
		btn_replay_->setStyleSheet("QPushButton { background-color: #1e3a5f; color: #ffffff;"
					   " border: 1px solid #3b82f6; border-radius: 3px; font-weight: 700; }"
					   "QPushButton:hover { background-color: #1d4ed8; }");
		btn_hide_ = new QPushButton("ANIMATE OUT (HIDE)", this);
		btn_hide_->setFixedHeight(34);

		anim_row->addWidget(btn_show_, 1);
		anim_row->addWidget(btn_replay_, 0);
		anim_row->addWidget(btn_hide_, 1);
		left_col->addLayout(anim_row);

		// Right Panel: Presets
		auto *right_frame = new QFrame(this);
		right_frame->setStyleSheet("QFrame { background-color: #161b22; border: 1px solid #2b3544;"
					   " border-radius: 4px; }");
		auto *right = new QVBoxLayout(right_frame);
		right->setContentsMargins(10, 10, 10, 10);
		right->setSpacing(6);

		right->addWidget(new QLabel("Preset Cepat (Klik=Apply, 2x Klik=Show):", right_frame));
		preset_list_ = new QListWidget(right_frame);
		right->addWidget(preset_list_, 1);

		const char *pbtn_css =
			"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
			" border-radius: 3px; padding: 5px 6px; font-size: 11px; font-weight: 700; }"
			"QPushButton:hover { background-color: #334155; }";

		auto *pr_row1 = new QHBoxLayout();
		pr_row1->setSpacing(4);
		auto *btn_add_p = new QPushButton("+ Simpan", right_frame);
		btn_add_p->setStyleSheet(pbtn_css);
		auto *btn_upd_p = new QPushButton("Update", right_frame);
		btn_upd_p->setStyleSheet(pbtn_css);
		auto *btn_dup_p = new QPushButton("Duplikat", right_frame);
		btn_dup_p->setStyleSheet(pbtn_css);
		pr_row1->addWidget(btn_add_p);
		pr_row1->addWidget(btn_upd_p);
		pr_row1->addWidget(btn_dup_p);
		right->addLayout(pr_row1);

		auto *pr_row2 = new QHBoxLayout();
		pr_row2->setSpacing(4);
		auto *btn_up_p = new QPushButton("\xE2\x86\x91 Naik", right_frame);
		btn_up_p->setStyleSheet(pbtn_css);
		auto *btn_dn_p = new QPushButton("\xE2\x86\x93 Turun", right_frame);
		btn_dn_p->setStyleSheet(pbtn_css);
		auto *btn_del_p = new QPushButton("Hapus", right_frame);
		btn_del_p->setStyleSheet("QPushButton { background-color: #7f1d1d; color: #fecaca;"
					 " border: 1px solid #dc2626; border-radius: 3px;"
					 " padding: 5px 8px; font-size: 11px; font-weight: 700; }"
					 "QPushButton:hover { background-color: #991b1b; }");
		pr_row2->addWidget(btn_up_p);
		pr_row2->addWidget(btn_dn_p);
		pr_row2->addWidget(btn_del_p);
		right->addLayout(pr_row2);

		body->addLayout(left_col, 3);
		body->addWidget(right_frame, 2);
		root->addLayout(body, 1);

		// Connections
		QObject::connect(btn_new, &QPushButton::clicked, [this]() {
			create_title_input_dialog();
			refresh_scene_list(current_scene_);
		});
		QObject::connect(scene_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int idx) {
			if (loading_ui_ || idx < 0)
				return;
			std::string sname = scene_combo_->itemData(idx).toString().toUtf8().constData();
			load_scene_into_ui(sname);
		});
		QObject::connect(btn_apply, &QPushButton::clicked, [this]() { apply_current_to_live(); });
		QObject::connect(btn_show_, &QPushButton::clicked, [this]() { set_title_visible(true, false); });
		QObject::connect(btn_replay_, &QPushButton::clicked, [this]() { set_title_visible(true, true); });
		QObject::connect(btn_hide_, &QPushButton::clicked, [this]() { set_title_visible(false, false); });

		QObject::connect(preset_list_, &QListWidget::itemClicked, [this](QListWidgetItem *item) {
			if (item)
				apply_preset_index(preset_list_->row(item), false);
		});
		QObject::connect(preset_list_, &QListWidget::itemDoubleClicked, [this](QListWidgetItem *item) {
			if (item)
				apply_preset_index(preset_list_->row(item), true);
		});
		QObject::connect(btn_add_p, &QPushButton::clicked, [this]() { add_preset(); });
		QObject::connect(btn_upd_p, &QPushButton::clicked, [this]() { update_selected_preset(); });
		QObject::connect(btn_dup_p, &QPushButton::clicked, [this]() { duplicate_selected_preset(); });
		QObject::connect(btn_up_p, &QPushButton::clicked, [this]() { move_selected_preset(-1); });
		QObject::connect(btn_dn_p, &QPushButton::clicked, [this]() { move_selected_preset(1); });
		QObject::connect(btn_del_p, &QPushButton::clicked, [this]() { delete_selected_preset(); });
	}

	void refresh_scene_list(const std::string &prefer_scene = "")
	{
		loading_ui_ = true;
		scene_combo_->clear();

		std::vector<std::string> scenes = get_existing_title_scenes();
		int target_idx = -1;
		for (size_t i = 0; i < scenes.size(); ++i) {
			QString qn = QString::fromUtf8(scenes[i].c_str());
			scene_combo_->addItem(qn, qn);
			if (!prefer_scene.empty() && scenes[i] == prefer_scene) {
				target_idx = static_cast<int>(i);
			}
		}

		if (target_idx < 0 && !scenes.empty())
			target_idx = 0;
		if (target_idx >= 0)
			scene_combo_->setCurrentIndex(target_idx);
		loading_ui_ = false;

		if (target_idx >= 0) {
			load_scene_into_ui(scenes[static_cast<size_t>(target_idx)]);
		} else {
			current_scene_.clear();
			preset_list_->clear();
			headline_edit_->clear();
			subtitle_edit_->clear();
		}
	}

private:
	QWidget *build_edit_tab()
	{
		auto *page = new QWidget(this);
		auto *lay = new QVBoxLayout(page);
		lay->setContentsMargins(12, 10, 12, 10);
		lay->setSpacing(7);

		lay->addWidget(new QLabel("Template Gaya:", page));
		tpl_combo_ = new QComboBox(page);
		tpl_combo_->addItem("Lower Third Modern (Nama + Jabatan)");
		tpl_combo_->addItem("Running Text / Ticker (Teks Berjalan)");
		tpl_combo_->addItem("Event / Wedding Title (Tengah Bawah)");
		tpl_combo_->addItem("Broadcast Pill / Glass Bar (Kiri Bawah)");
		lay->addWidget(tpl_combo_);

		lay->addWidget(new QLabel("Warna Aksen Cepat:", page));
		auto *acc_row = new QHBoxLayout();
		acc_row->setSpacing(6);
		for (int i = 0; i < ACCENT_COUNT; ++i) {
			auto *abtn = new QPushButton(page);
			abtn->setFixedHeight(24);
			abtn->setToolTip(QString::fromUtf8(ACCENTS[static_cast<size_t>(i)].name));
			QObject::connect(abtn, &QPushButton::clicked, [this, i]() {
				select_accent_preset(i);
				apply_current_to_live();
			});
			acc_row->addWidget(abtn);
			accent_btns_[static_cast<size_t>(i)] = abtn;
		}
		lay->addLayout(acc_row);

		headline_lbl_ = new QLabel("Headline / Nama:", page);
		lay->addWidget(headline_lbl_);
		headline_edit_ = new QLineEdit(page);
		lay->addWidget(headline_edit_);

		subtitle_lbl_ = new QLabel("Sub-title / Jabatan:", page);
		lay->addWidget(subtitle_lbl_);
		subtitle_edit_ = new QPlainTextEdit(page);
		subtitle_edit_->setFixedHeight(68);
		lay->addWidget(subtitle_edit_);

		// Ticker Controls Container
		ticker_group_ = new QFrame(page);
		ticker_group_->setStyleSheet("QFrame { background-color: #11161d; border: 1px solid #2b3544;"
					     " border-radius: 3px; }");
		auto *tlay = new QGridLayout(ticker_group_);
		tlay->setContentsMargins(8, 7, 8, 7);
		tlay->setSpacing(6);

		speed_lbl_ = new QLabel("Kecepatan (5 / ~183 px/s):", ticker_group_);
		speed_slider_ = new QSlider(Qt::Horizontal, ticker_group_);
		speed_slider_->setRange(1, 10);
		speed_slider_->setValue(5);
		tlay->addWidget(speed_lbl_, 0, 0);
		tlay->addWidget(speed_slider_, 0, 1);

		tk_mode_combo_ = new QComboBox(ticker_group_);
		tk_mode_combo_->addItem("Seamless Loop (Tanpa Kosong)");
		tk_mode_combo_->addItem("Ulang dari Ujung Kanan");
		tlay->addWidget(new QLabel("Mode Loop:", ticker_group_), 1, 0);
		tlay->addWidget(tk_mode_combo_, 1, 1);

		tk_dir_combo_ = new QComboBox(ticker_group_);
		tk_dir_combo_->addItem("Kanan \xE2\x86\x92 Kiri");
		tk_dir_combo_->addItem("Kiri \xE2\x86\x92 Kanan");
		tlay->addWidget(new QLabel("Arah Jalan:", ticker_group_), 2, 0);
		tlay->addWidget(tk_dir_combo_, 2, 1);

		auto *sep_row = new QHBoxLayout();
		tk_sep_edit_ = new QLineEdit(ticker_group_);
		tk_sep_edit_->setMaximumWidth(86);
		tk_badge_chk_ = new QCheckBox("Tampilkan Badge Kiri", ticker_group_);
		tk_badge_chk_->setChecked(true);
		sep_row->addWidget(tk_sep_edit_);
		sep_row->addSpacing(8);
		sep_row->addWidget(tk_badge_chk_);
		sep_row->addStretch();
		tlay->addWidget(new QLabel("Pemisah Loop:", ticker_group_), 3, 0);
		tlay->addLayout(sep_row, 3, 1);

		lay->addWidget(ticker_group_);

		live_typing_chk_ = new QCheckBox("Auto-update langsung saat mengetik", page);
		live_typing_chk_->setChecked(false);
		lay->addWidget(live_typing_chk_);
		lay->addStretch(1);

		QObject::connect(tpl_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (loading_ui_)
				return;
			update_field_labels();
			apply_current_to_live();
		});
		QObject::connect(headline_edit_, &QLineEdit::returnPressed, [this]() { apply_current_to_live(); });
		QObject::connect(headline_edit_, &QLineEdit::textEdited, [this]() {
			save_undo_once();
			if (live_typing_chk_->isChecked())
				apply_current_to_live();
		});
		QObject::connect(subtitle_edit_, &QPlainTextEdit::textChanged, [this]() {
			if (loading_ui_)
				return;
			save_undo_once();
			if (live_typing_chk_->isChecked())
				apply_current_to_live();
		});
		QObject::connect(speed_slider_, &QSlider::valueChanged, [this](int val) {
			update_speed_label(val);
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(tk_mode_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(tk_dir_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(tk_sep_edit_, &QLineEdit::textEdited, [this]() {
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(tk_badge_chk_, &QCheckBox::toggled, [this](bool) {
			if (!loading_ui_)
				apply_current_to_live();
		});

		return page;
	}

	QWidget *build_design_tab()
	{
		auto *page = new QWidget(this);
		auto *grid = new QGridLayout(page);
		grid->setContentsMargins(12, 10, 12, 10);
		grid->setHorizontalSpacing(10);
		grid->setVerticalSpacing(7);

		int r = 0;
		grid->addWidget(new QLabel("Font:", page), r, 0);
		font_combo_ = new QFontComboBox(page);
		grid->addWidget(font_combo_, r, 1, 1, 3);
		++r;

		grid->addWidget(new QLabel("Ukuran Headline:", page), r, 0);
		head_size_spin_ = new QSpinBox(page);
		head_size_spin_->setRange(16, 96);
		head_size_spin_->setSuffix(" px");
		grid->addWidget(head_size_spin_, r, 1);

		grid->addWidget(new QLabel("Ukuran Sub-title:", page), r, 2);
		sub_size_spin_ = new QSpinBox(page);
		sub_size_spin_->setRange(12, 72);
		sub_size_spin_->setSuffix(" px");
		grid->addWidget(sub_size_spin_, r, 3);
		++r;

		auto *chk_row = new QHBoxLayout();
		bold_chk_ = new QCheckBox("Tebal (Bold)", page);
		upper_chk_ = new QCheckBox("HURUF BESAR", page);
		shadow_chk_ = new QCheckBox("Shadow Teks", page);
		chk_row->addWidget(bold_chk_);
		chk_row->addWidget(upper_chk_);
		chk_row->addWidget(shadow_chk_);
		chk_row->addStretch();
		grid->addLayout(chk_row, r, 0, 1, 4);
		++r;

		auto make_col_btn = [&](const char *title, int slot) {
			auto *btn = new QPushButton(title, page);
			btn->setFixedHeight(26);
			QObject::connect(btn, &QPushButton::clicked, [this, slot]() { pick_custom_color(slot); });
			return btn;
		};
		grid->addWidget(new QLabel("Warna Kustom:", page), r, 0);
		auto *col_row = new QHBoxLayout();
		col_accent_btn_ = make_col_btn("Aksen", 0);
		col_bg_btn_ = make_col_btn("Background", 1);
		col_head_btn_ = make_col_btn("Headline", 2);
		col_sub_btn_ = make_col_btn("Sub-title", 3);
		col_row->addWidget(col_accent_btn_);
		col_row->addWidget(col_bg_btn_);
		col_row->addWidget(col_head_btn_);
		col_row->addWidget(col_sub_btn_);
		grid->addLayout(col_row, r, 1, 1, 3);
		++r;

		bg_op_lbl_ = new QLabel("Opasitas BG (93%):", page);
		bg_op_slider_ = new QSlider(Qt::Horizontal, page);
		bg_op_slider_->setRange(0, 100);
		grid->addWidget(bg_op_lbl_, r, 0);
		grid->addWidget(bg_op_slider_, r, 1, 1, 3);
		++r;

		radius_lbl_ = new QLabel("Sudut Bulat (8 px):", page);
		radius_slider_ = new QSlider(Qt::Horizontal, page);
		radius_slider_->setRange(0, 40);
		grid->addWidget(radius_lbl_, r, 0);
		grid->addWidget(radius_slider_, r, 1);

		pad_lbl_ = new QLabel("Padding (100%):", page);
		pad_slider_ = new QSlider(Qt::Horizontal, page);
		pad_slider_->setRange(60, 160);
		grid->addWidget(pad_lbl_, r, 2);
		grid->addWidget(pad_slider_, r, 3);
		++r;

		grid->addWidget(new QLabel("Posisi X (Kiri/Kanan):", page), r, 0);
		pos_x_spin_ = new QSpinBox(page);
		pos_x_spin_->setRange(-600, 600);
		pos_x_spin_->setSingleStep(8);
		pos_x_spin_->setSuffix(" px");
		grid->addWidget(pos_x_spin_, r, 1);

		grid->addWidget(new QLabel("Posisi Y (Atas/Bawah):", page), r, 2);
		pos_y_spin_ = new QSpinBox(page);
		pos_y_spin_->setRange(-450, 450);
		pos_y_spin_->setSingleStep(8);
		pos_y_spin_->setSuffix(" px");
		grid->addWidget(pos_y_spin_, r, 3);
		++r;

		scale_lbl_ = new QLabel("Skala (100%):", page);
		scale_slider_ = new QSlider(Qt::Horizontal, page);
		scale_slider_->setRange(50, 150);
		grid->addWidget(scale_lbl_, r, 0);
		grid->addWidget(scale_slider_, r, 1, 1, 3);
		++r;

		auto *btn_reset_d = new QPushButton("Reset Desain ke Default Template", page);
		btn_reset_d->setStyleSheet("QPushButton { background-color: #232c38; color: #f1f5f9;"
					   " border: 1px solid #354254; border-radius: 3px; padding: 5px 10px;"
					   " font-size: 11px; font-weight: 700; }"
					   "QPushButton:hover { background-color: #334155; }");
		QObject::connect(btn_reset_d, &QPushButton::clicked, [this]() { reset_design_default(); });
		grid->addWidget(btn_reset_d, r, 0, 1, 4);
		++r;
		grid->setRowStretch(r, 1);

		auto live_cb = [this]() {
			if (!loading_ui_)
				apply_current_to_live();
		};
		QObject::connect(font_combo_, &QFontComboBox::currentFontChanged, [live_cb](const QFont &) { live_cb(); });
		QObject::connect(head_size_spin_, QOverload<int>::of(&QSpinBox::valueChanged),
				 [live_cb](int) { live_cb(); });
		QObject::connect(sub_size_spin_, QOverload<int>::of(&QSpinBox::valueChanged),
				 [live_cb](int) { live_cb(); });
		QObject::connect(bold_chk_, &QCheckBox::toggled, [live_cb](bool) { live_cb(); });
		QObject::connect(upper_chk_, &QCheckBox::toggled, [live_cb](bool) { live_cb(); });
		QObject::connect(shadow_chk_, &QCheckBox::toggled, [live_cb](bool) { live_cb(); });
		QObject::connect(bg_op_slider_, &QSlider::valueChanged, [this](int val) {
			bg_op_lbl_->setText(QString("Opasitas BG (%1%):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(radius_slider_, &QSlider::valueChanged, [this](int val) {
			radius_lbl_->setText(QString("Sudut Bulat (%1 px):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(pad_slider_, &QSlider::valueChanged, [this](int val) {
			pad_lbl_->setText(QString("Padding (%1%):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(pos_x_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [live_cb](int) { live_cb(); });
		QObject::connect(pos_y_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [live_cb](int) { live_cb(); });
		QObject::connect(scale_slider_, &QSlider::valueChanged, [this](int val) {
			scale_lbl_->setText(QString("Skala (%1%):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});

		return page;
	}

	QWidget *build_anim_tab()
	{
		auto *page = new QWidget(this);
		auto *grid = new QGridLayout(page);
		grid->setContentsMargins(12, 12, 12, 12);
		grid->setHorizontalSpacing(10);
		grid->setVerticalSpacing(9);

		grid->addWidget(new QLabel("Gaya Animasi In / Out:", page), 0, 0);
		anim_combo_ = new QComboBox(page);
		anim_combo_->addItem("Slide Kiri \xE2\x86\x92 Kanan");
		anim_combo_->addItem("Slide Bawah \xE2\x86\x92 Atas");
		anim_combo_->addItem("Slide Kanan \xE2\x86\x92 Kiri");
		anim_combo_->addItem("Fade Lembut");
		anim_combo_->addItem("Zoom / Pop Halus");
		anim_combo_->addItem("Reveal Wipe (Clip-Path)");
		grid->addWidget(anim_combo_, 0, 1);

		grid->addWidget(new QLabel("Kurva Easing:", page), 1, 0);
		ease_combo_ = new QComboBox(page);
		ease_combo_->addItem("Smooth Out (Broadcast)");
		ease_combo_->addItem("Snappy (Cepat)");
		ease_combo_->addItem("Gentle (Ease In-Out)");
		ease_combo_->addItem("Soft Bounce");
		grid->addWidget(ease_combo_, 1, 1);

		in_dur_lbl_ = new QLabel("Durasi Animasi In (450 ms):", page);
		in_dur_slider_ = new QSlider(Qt::Horizontal, page);
		in_dur_slider_->setRange(150, 1500);
		in_dur_slider_->setSingleStep(50);
		grid->addWidget(in_dur_lbl_, 2, 0);
		grid->addWidget(in_dur_slider_, 2, 1);

		out_dur_lbl_ = new QLabel("Durasi Animasi Out (350 ms):", page);
		out_dur_slider_ = new QSlider(Qt::Horizontal, page);
		out_dur_slider_->setRange(150, 1500);
		out_dur_slider_->setSingleStep(50);
		grid->addWidget(out_dur_lbl_, 3, 0);
		grid->addWidget(out_dur_slider_, 3, 1);

		grid->addWidget(new QLabel("Auto-Hide Otomatis (0 = Mati):", page), 4, 0);
		auto_hide_spin_ = new QSpinBox(page);
		auto_hide_spin_->setRange(0, 60);
		auto_hide_spin_->setSuffix(" detik");
		grid->addWidget(auto_hide_spin_, 4, 1);

		auto *test_row = new QHBoxLayout();
		auto *btn_tin = new QPushButton("Test Replay IN", page);
		btn_tin->setStyleSheet("QPushButton { background-color: #16a34a; color: #ffffff;"
				       " border-radius: 3px; padding: 6px 12px; font-weight: 700; }");
		auto *btn_tout = new QPushButton("Test Animate OUT", page);
		btn_tout->setStyleSheet("QPushButton { background-color: #dc2626; color: #ffffff;"
					" border-radius: 3px; padding: 6px 12px; font-weight: 700; }");
		QObject::connect(btn_tin, &QPushButton::clicked, [this]() { set_title_visible(true, true); });
		QObject::connect(btn_tout, &QPushButton::clicked, [this]() { set_title_visible(false, false); });
		test_row->addWidget(btn_tin);
		test_row->addWidget(btn_tout);
		grid->addLayout(test_row, 5, 0, 1, 2);

		auto *note = new QLabel(
			"Tips: Gunakan tombol ANIMATE IN / OUT di atas atau klik REPLAY IN untuk menguji ulang animasi.\n"
			"Jika Title dipasang di Overlay 1-4, pastikan Overlay dalam keadaan ON agar perubahan langsung terlihat.",
			page);
		note->setWordWrap(true);
		note->setStyleSheet("color: #94a3b8; font-size: 11px; font-weight: 400;");
		grid->addWidget(note, 6, 0, 1, 2);
		grid->setRowStretch(7, 1);

		QObject::connect(anim_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(ease_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(in_dur_slider_, &QSlider::valueChanged, [this](int val) {
			in_dur_lbl_->setText(QString("Durasi Animasi In (%1 ms):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(out_dur_slider_, &QSlider::valueChanged, [this](int val) {
			out_dur_lbl_->setText(QString("Durasi Animasi Out (%1 ms):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});
		QObject::connect(auto_hide_spin_, QOverload<int>::of(&QSpinBox::valueChanged), [this](int) {
			if (!loading_ui_)
				apply_current_to_live();
		});

		return page;
	}

	void open_edit_menu(const QPoint &global_pos)
	{
		QMenu menu(this);
		menu.setStyleSheet("QMenu { background-color: #161b22; color: #e5e7eb; border: 1px solid #354254; }"
				   "QMenu::item:selected { background-color: #2563eb; }");

		QAction *a_undo = menu.addAction("Undo Perubahan Teks Terakhir");
		a_undo->setEnabled(has_undo_);
		QObject::connect(a_undo, &QAction::triggered, [this]() { perform_undo(); });

		QAction *a_swap = menu.addAction("Tukar Headline \xE2\x86\x94 Sub-title");
		QObject::connect(a_swap, &QAction::triggered, [this]() {
			save_undo_once(true);
			QString h = headline_edit_->text();
			QString s = subtitle_edit_->toPlainText();
			loading_ui_ = true;
			headline_edit_->setText(s);
			subtitle_edit_->setPlainText(h);
			loading_ui_ = false;
			apply_current_to_live();
		});

		QAction *a_up = menu.addAction("Ubah ke HURUF BESAR");
		QObject::connect(a_up, &QAction::triggered, [this]() {
			save_undo_once(true);
			loading_ui_ = true;
			headline_edit_->setText(headline_edit_->text().toUpper());
			loading_ui_ = false;
			apply_current_to_live();
		});

		QAction *a_cap = menu.addAction("Ubah ke Kapital Awal Kata");
		QObject::connect(a_cap, &QAction::triggered, [this]() {
			save_undo_once(true);
			loading_ui_ = true;
			headline_edit_->setText(to_title_case(headline_edit_->text()));
			loading_ui_ = false;
			apply_current_to_live();
		});

		QAction *a_ex = menu.addAction("Isi Contoh Teks (Sesuai Template)");
		QObject::connect(a_ex, &QAction::triggered, [this]() { fill_example_text(); });

		QAction *a_clr = menu.addAction("Kosongkan Kolom Teks");
		QObject::connect(a_clr, &QAction::triggered, [this]() {
			save_undo_once(true);
			loading_ui_ = true;
			headline_edit_->clear();
			subtitle_edit_->clear();
			loading_ui_ = false;
			apply_current_to_live();
		});

		menu.addSeparator();

		QAction *a_rel = menu.addAction("Reload HTML (Refresh Browser Source)");
		QObject::connect(a_rel, &QAction::triggered, [this]() {
			if (TitleConfig *cfg = active_config()) {
				write_title_files(*cfg, true);
				refresh_title_browser_sources(cfg->scene_name);
			}
		});

		menu.addSeparator();

		QAction *a_exp = menu.addAction("Export Presets ke JSON...");
		QObject::connect(a_exp, &QAction::triggered, [this]() { export_presets_json(); });

		QAction *a_imp = menu.addAction("Import Presets dari JSON...");
		QObject::connect(a_imp, &QAction::triggered, [this]() { import_presets_json(); });

		menu.exec(global_pos);
	}

	void open_design_menu(const QPoint &global_pos)
	{
		QMenu menu(this);
		menu.setStyleSheet("QMenu { background-color: #161b22; color: #e5e7eb; border: 1px solid #354254; }"
				   "QMenu::item:selected { background-color: #2563eb; }");

		const char *themes[6] = {
			"Tema: Broadcast Dark Blue",
			"Tema: Breaking News Red",
			"Tema: Studio Green",
			"Tema: Wedding Gold Elegant",
			"Tema: Clean Light (Putih)",
			"Tema: Transparent Minimal (Tanpa Kotak)",
		};
		for (int t = 0; t < 6; ++t) {
			QAction *act = menu.addAction(themes[t]);
			QObject::connect(act, &QAction::triggered, [this, t]() {
				TitleConfig *cfg = active_config();
				if (!cfg)
					return;
				apply_design_theme(cfg->design, t);
				sync_design_ui_from_config(*cfg);
				apply_current_to_live();
			});
		}

		menu.addSeparator();

		QAction *a_all = menu.addAction("Terapkan Desain Ini ke Semua Preset");
		QObject::connect(a_all, &QAction::triggered, [this]() {
			TitleConfig *cfg = active_config();
			if (!cfg)
				return;
			for (auto &p : cfg->presets) {
				p.has_design = true;
				p.design = cfg->design;
			}
			save_all_titles();
			QMessageBox::information(this, "Selesai", "Desain saat ini sudah diterapkan ke semua preset.");
		});

		QAction *a_rst = menu.addAction("Reset Desain ke Default Template");
		QObject::connect(a_rst, &QAction::triggered, [this]() { reset_design_default(); });

		menu.exec(global_pos);
	}

	TitleConfig *active_config()
	{
		auto it = g_titles.find(current_scene_);
		return (it != g_titles.end()) ? &it->second : nullptr;
	}

	void save_undo_once(bool force = false)
	{
		if (loading_ui_)
			return;
		if (!has_undo_ || force) {
			if (TitleConfig *cfg = active_config()) {
				undo_head_ = cfg->headline;
				undo_sub_ = cfg->subtitle;
				has_undo_ = true;
			}
		}
	}

	void perform_undo()
	{
		if (!has_undo_)
			return;
		loading_ui_ = true;
		headline_edit_->setText(undo_head_);
		subtitle_edit_->setPlainText(undo_sub_);
		loading_ui_ = false;
		has_undo_ = false;
		apply_current_to_live();
	}

	void fill_example_text()
	{
		save_undo_once(true);
		int tpl = tpl_combo_->currentIndex();
		loading_ui_ = true;
		if (tpl == 1) {
			headline_edit_->setText("BREAKING INFO");
			subtitle_edit_->setPlainText(
				"Selamat datang di siaran langsung kami • Jangan lupa subscribe & bagikan link acara "
				"kepada rekan Anda • Hubungi tim produksi untuk info lebih lanjut");
		} else if (tpl == 2) {
			headline_edit_->setText("THE WEDDING OF");
			subtitle_edit_->setPlainText("ANDI & SITI • SABTU, 12 DESEMBER 2026 • SURABAYA");
		} else if (tpl == 3) {
			headline_edit_->setText("LIVE");
			subtitle_edit_->setPlainText("Bincang Santai: Tips Streaming Multi-Kamera");
		} else {
			headline_edit_->setText("Dr. Budi Santoso");
			subtitle_edit_->setPlainText("Narasumber Utama • Keynote Speaker");
		}
		loading_ui_ = false;
		apply_current_to_live();
	}

	void update_speed_label(int val)
	{
		double px = 30.0 + (val * 24.0) + (val * val * 1.3);
		speed_lbl_->setText(QString("Kecepatan (%1 / ~%2 px/s):").arg(val).arg(static_cast<int>(std::round(px))));
	}

	void update_field_labels()
	{
		int tpl = tpl_combo_->currentIndex();
		ticker_group_->setVisible(tpl == 1);
		if (tpl == 1) {
			headline_lbl_->setText("Label Badge Kiri (mis. LIVE INFO / BREAKING):");
			subtitle_lbl_->setText("Teks Berjalan (Running Text):");
		} else if (tpl == 2) {
			headline_lbl_->setText("Judul Acara / Nama Mempelai:");
			subtitle_lbl_->setText("Sub-Judul / Tanggal / Lokasi:");
		} else if (tpl == 3) {
			headline_lbl_->setText("Label Pill (mis. LIVE / TOPIK):");
			subtitle_lbl_->setText("Teks Samping:");
		} else {
			headline_lbl_->setText("Headline / Nama Pembicara:");
			subtitle_lbl_->setText("Sub-title / Jabatan / Keterangan:");
		}
	}

	void select_accent_preset(int accent_id)
	{
		selected_accent_ = std::clamp(accent_id, 0, ACCENT_COUNT - 1);
		const AccentSpec &acc = ACCENTS[static_cast<size_t>(selected_accent_)];
		if (TitleConfig *cfg = active_config()) {
			cfg->design.accent_hex = QString::fromUtf8(acc.primary);
			if (cfg->template_id == 0) {
				cfg->design.sub_hex = QString::fromUtf8(acc.glow);
			}
			update_color_swatches(cfg->design);
		}
		refresh_accent_borders();
	}

	void refresh_accent_borders()
	{
		for (int i = 0; i < ACCENT_COUNT; ++i) {
			QPushButton *btn = accent_btns_[static_cast<size_t>(i)];
			if (!btn)
				continue;
			const char *col = ACCENTS[static_cast<size_t>(i)].primary;
			QString border = (i == selected_accent_) ? "2px solid #ffffff" : "1px solid #334155";
			btn->setStyleSheet(QString("QPushButton { background-color: %1; border: %2;"
						   " border-radius: 3px; }")
						   .arg(col)
						   .arg(border));
		}
	}

	void update_color_swatches(const TitleDesign &d)
	{
		auto set_sw = [](QPushButton *b, const QString &hex) {
			if (!b)
				return;
			QString fg = contrast_fg_for(hex);
			b->setStyleSheet(QString("QPushButton { background-color: %1; color: %2;"
						 " border: 1px solid #64748b; border-radius: 3px;"
						 " font-size: 11px; font-weight: 700; }")
						 .arg(hex)
						 .arg(fg));
		};
		set_sw(col_accent_btn_, d.accent_hex);
		set_sw(col_bg_btn_, d.bg_hex);
		set_sw(col_head_btn_, d.head_hex);
		set_sw(col_sub_btn_, d.sub_hex);
	}

	void pick_custom_color(int slot)
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		QString *target = &cfg->design.accent_hex;
		const char *title = "Pilih Warna Aksen";
		if (slot == 1) {
			target = &cfg->design.bg_hex;
			title = "Pilih Warna Background";
		} else if (slot == 2) {
			target = &cfg->design.head_hex;
			title = "Pilih Warna Teks Utama (Headline)";
		} else if (slot == 3) {
			target = &cfg->design.sub_hex;
			title = "Pilih Warna Teks Sub-title / Ticker";
		}
		QColor chosen = QColorDialog::getColor(QColor(*target), this, title);
		if (!chosen.isValid())
			return;
		*target = chosen.name(QColor::HexRgb);
		update_color_swatches(cfg->design);
		apply_current_to_live();
	}

	void reset_design_default()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		cfg->design = make_default_design(tpl_combo_->currentIndex(), selected_accent_);
		sync_design_ui_from_config(*cfg);
		apply_current_to_live();
	}

	void update_visibility_buttons(bool visible)
	{
		const char *in_on = "QPushButton { background-color: #16a34a; color: #ffffff;"
				    " border: 2px solid #86efac; border-radius: 3px; font-weight: 700; }";
		const char *in_off = "QPushButton { background-color: #1e2631; color: #cbd5e1;"
				     " border: 1px solid #334155; border-radius: 3px; font-weight: 700; }"
				     "QPushButton:hover { background-color: #15803d; color: #ffffff; }";
		const char *out_on = "QPushButton { background-color: #dc2626; color: #ffffff;"
				     " border: 2px solid #fca5a5; border-radius: 3px; font-weight: 700; }";
		const char *out_off = "QPushButton { background-color: #1e2631; color: #cbd5e1;"
				      " border: 1px solid #334155; border-radius: 3px; font-weight: 700; }"
				      "QPushButton:hover { background-color: #b91c1c; color: #ffffff; }";
		btn_show_->setStyleSheet(visible ? in_on : in_off);
		btn_hide_->setStyleSheet(!visible ? out_on : out_off);
	}

	void sync_design_ui_from_config(const TitleConfig &cfg)
	{
		bool prev = loading_ui_;
		loading_ui_ = true;
		const TitleDesign &d = cfg.design;
		font_combo_->setCurrentFont(QFont(d.font_family));
		head_size_spin_->setValue(d.head_size);
		sub_size_spin_->setValue(d.sub_size);
		bold_chk_->setChecked(d.bold_head);
		upper_chk_->setChecked(d.uppercase_head);
		shadow_chk_->setChecked(d.text_shadow);
		bg_op_slider_->setValue(d.bg_opacity);
		bg_op_lbl_->setText(QString("Opasitas BG (%1%):").arg(d.bg_opacity));
		radius_slider_->setValue(d.radius);
		radius_lbl_->setText(QString("Sudut Bulat (%1 px):").arg(d.radius));
		pad_slider_->setValue(d.pad_pct);
		pad_lbl_->setText(QString("Padding (%1%):").arg(d.pad_pct));
		pos_x_spin_->setValue(d.pos_x);
		pos_y_spin_->setValue(d.pos_y);
		scale_slider_->setValue(d.scale_pct);
		scale_lbl_->setText(QString("Skala (%1%):").arg(d.scale_pct));
		anim_combo_->setCurrentIndex(std::clamp(d.anim_type, 0, ANIM_COUNT - 1));
		ease_combo_->setCurrentIndex(std::clamp(d.ease_type, 0, EASE_COUNT - 1));
		in_dur_slider_->setValue(d.in_dur_ms);
		in_dur_lbl_->setText(QString("Durasi Animasi In (%1 ms):").arg(d.in_dur_ms));
		out_dur_slider_->setValue(d.out_dur_ms);
		out_dur_lbl_->setText(QString("Durasi Animasi Out (%1 ms):").arg(d.out_dur_ms));
		auto_hide_spin_->setValue(d.auto_hide_sec);
		update_color_swatches(d);
		loading_ui_ = prev;
	}

	void load_scene_into_ui(const std::string &scene_name)
	{
		current_scene_ = scene_name;
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;

		// Pastikan index.html lama otomatis naik ke Engine V2
		bool upgraded = false;
		write_title_files(*cfg, false, &upgraded);
		Q_UNUSED(upgraded);

		loading_ui_ = true;
		selected_accent_ = std::clamp(cfg->accent_id, 0, ACCENT_COUNT - 1);
		refresh_accent_borders();
		tpl_combo_->setCurrentIndex(std::clamp(cfg->template_id, 0, TEMPLATE_COUNT - 1));
		headline_edit_->setText(cfg->headline);
		subtitle_edit_->setPlainText(cfg->subtitle);
		speed_slider_->setValue(std::clamp(cfg->ticker_speed, 1, 10));
		update_speed_label(cfg->ticker_speed);
		tk_mode_combo_->setCurrentIndex(std::clamp(cfg->ticker_mode, 0, 1));
		tk_dir_combo_->setCurrentIndex(std::clamp(cfg->ticker_dir, 0, 1));
		tk_sep_edit_->setText(cfg->ticker_sep);
		tk_badge_chk_->setChecked(cfg->ticker_show_badge);
		update_field_labels();
		update_visibility_buttons(cfg->visible);
		sync_design_ui_from_config(*cfg);
		has_undo_ = false;

		preset_list_->clear();
		static const char *tpl_tags[TEMPLATE_COUNT] = {"[L3]", "[TK]", "[EV]", "[PL]"};
		for (const auto &p : cfg->presets) {
			const char *tag = tpl_tags[std::clamp(p.template_id, 0, TEMPLATE_COUNT - 1)];
			QString item_txt = QString("%1 %2\n  %3").arg(tag).arg(p.headline).arg(p.subtitle);
			auto *item = new QListWidgetItem(item_txt, preset_list_);
			item->setToolTip(p.label);
		}
		loading_ui_ = false;
	}

	void pull_ui_into_config(TitleConfig &cfg)
	{
		cfg.template_id = std::clamp(tpl_combo_->currentIndex(), 0, TEMPLATE_COUNT - 1);
		cfg.accent_id = selected_accent_;
		cfg.headline = headline_edit_->text();
		cfg.subtitle = subtitle_edit_->toPlainText();
		cfg.ticker_speed = speed_slider_->value();
		cfg.ticker_mode = std::clamp(tk_mode_combo_->currentIndex(), 0, 1);
		cfg.ticker_dir = std::clamp(tk_dir_combo_->currentIndex(), 0, 1);
		cfg.ticker_sep = tk_sep_edit_->text();
		cfg.ticker_show_badge = tk_badge_chk_->isChecked();

		TitleDesign &d = cfg.design;
		d.font_family = font_combo_->currentFont().family();
		d.head_size = head_size_spin_->value();
		d.sub_size = sub_size_spin_->value();
		d.bold_head = bold_chk_->isChecked();
		d.uppercase_head = upper_chk_->isChecked();
		d.text_shadow = shadow_chk_->isChecked();
		d.bg_opacity = bg_op_slider_->value();
		d.radius = radius_slider_->value();
		d.pad_pct = pad_slider_->value();
		d.pos_x = pos_x_spin_->value();
		d.pos_y = pos_y_spin_->value();
		d.scale_pct = scale_slider_->value();
		d.anim_type = std::clamp(anim_combo_->currentIndex(), 0, ANIM_COUNT - 1);
		d.ease_type = std::clamp(ease_combo_->currentIndex(), 0, EASE_COUNT - 1);
		d.in_dur_ms = in_dur_slider_->value();
		d.out_dur_ms = out_dur_slider_->value();
		d.auto_hide_sec = auto_hide_spin_->value();
	}

	void apply_current_to_live()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		pull_ui_into_config(*cfg);
		write_title_files(*cfg, false);
		save_all_titles();
	}

	void set_title_visible(bool visible, bool replay)
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		pull_ui_into_config(*cfg);
		cfg->visible = visible;
		cfg->replay_flag = replay || (visible && !cfg->visible);
		++cfg->anim_seq;
		update_visibility_buttons(visible);

		auto_hide_timer_->stop();
		if (visible && cfg->design.auto_hide_sec > 0) {
			auto_hide_timer_->start(cfg->design.auto_hide_sec * 1000);
		}
		write_title_files(*cfg, false);
		save_all_titles();
	}

	void apply_preset_index(int row, bool show_after)
	{
		TitleConfig *cfg = active_config();
		if (!cfg || row < 0 || static_cast<size_t>(row) >= cfg->presets.size())
			return;

		const TitlePreset &p = cfg->presets[static_cast<size_t>(row)];
		loading_ui_ = true;
		tpl_combo_->setCurrentIndex(std::clamp(p.template_id, 0, TEMPLATE_COUNT - 1));
		selected_accent_ = std::clamp(p.accent_id, 0, ACCENT_COUNT - 1);
		refresh_accent_borders();
		headline_edit_->setText(p.headline);
		subtitle_edit_->setPlainText(p.subtitle);
		if (p.has_design) {
			cfg->design = p.design;
			sync_design_ui_from_config(*cfg);
		} else {
			select_accent_preset(p.accent_id);
		}
		update_field_labels();
		loading_ui_ = false;

		if (show_after) {
			set_title_visible(true, true);
		} else {
			apply_current_to_live();
		}
	}

	void add_preset()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		pull_ui_into_config(*cfg);

		TitlePreset p;
		p.headline = cfg->headline.trimmed();
		p.subtitle = cfg->subtitle.trimmed();
		p.label = p.headline.isEmpty() ? "Preset Baru" : p.headline;
		p.template_id = cfg->template_id;
		p.accent_id = cfg->accent_id;
		p.has_design = true;
		p.design = cfg->design;

		cfg->presets.push_back(p);
		save_all_titles();
		load_scene_into_ui(current_scene_);
		preset_list_->setCurrentRow(static_cast<int>(cfg->presets.size()) - 1);
	}

	void update_selected_preset()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		int row = preset_list_->currentRow();
		if (row < 0 || static_cast<size_t>(row) >= cfg->presets.size()) {
			add_preset();
			return;
		}
		pull_ui_into_config(*cfg);
		TitlePreset &p = cfg->presets[static_cast<size_t>(row)];
		p.headline = cfg->headline.trimmed();
		p.subtitle = cfg->subtitle.trimmed();
		p.label = p.headline.isEmpty() ? "Preset" : p.headline;
		p.template_id = cfg->template_id;
		p.accent_id = cfg->accent_id;
		p.has_design = true;
		p.design = cfg->design;

		save_all_titles();
		load_scene_into_ui(current_scene_);
		preset_list_->setCurrentRow(row);
	}

	void duplicate_selected_preset()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		int row = preset_list_->currentRow();
		if (row < 0 || static_cast<size_t>(row) >= cfg->presets.size())
			return;
		TitlePreset copy = cfg->presets[static_cast<size_t>(row)];
		copy.label += " Copy";
		cfg->presets.insert(cfg->presets.begin() + row + 1, copy);
		save_all_titles();
		load_scene_into_ui(current_scene_);
		preset_list_->setCurrentRow(row + 1);
	}

	void move_selected_preset(int delta)
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		int row = preset_list_->currentRow();
		int next = row + delta;
		if (row < 0 || next < 0 || static_cast<size_t>(next) >= cfg->presets.size())
			return;
		std::swap(cfg->presets[static_cast<size_t>(row)], cfg->presets[static_cast<size_t>(next)]);
		save_all_titles();
		load_scene_into_ui(current_scene_);
		preset_list_->setCurrentRow(next);
	}

	void delete_selected_preset()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		int row = preset_list_->currentRow();
		if (row < 0 || static_cast<size_t>(row) >= cfg->presets.size())
			return;
		cfg->presets.erase(cfg->presets.begin() + row);
		save_all_titles();
		load_scene_into_ui(current_scene_);
	}

	void export_presets_json()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		QString path = QFileDialog::getSaveFileName(this, "Export Presets Title", "vmix-title-presets.json",
							    "JSON Files (*.json)");
		if (path.isEmpty())
			return;
		QJsonArray parr;
		for (const auto &p : cfg->presets) {
			QJsonObject po;
			po["label"] = p.label;
			po["headline"] = p.headline;
			po["subtitle"] = p.subtitle;
			po["template_id"] = p.template_id;
			po["accent_id"] = p.accent_id;
			if (p.has_design)
				po["design"] = design_to_json(p.design);
			parr.append(po);
		}
		write_bytes_atomic(path, QJsonDocument(parr).toJson(QJsonDocument::Indented));
	}

	void import_presets_json()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;
		QString path = QFileDialog::getOpenFileName(this, "Import Presets Title", QString(),
							    "JSON Files (*.json)");
		if (path.isEmpty())
			return;
		QFile f(path);
		if (!f.open(QIODevice::ReadOnly | QIODevice::Text))
			return;
		QJsonDocument doc = QJsonDocument::fromJson(f.readAll());
		f.close();
		if (!doc.isArray()) {
			QMessageBox::warning(this, "Format Tidak Valid", "File JSON harus berupa array preset.");
			return;
		}
		int added = 0;
		for (const QJsonValue &v : doc.array()) {
			if (!v.isObject())
				continue;
			QJsonObject po = v.toObject();
			TitlePreset p;
			p.headline = po.value("headline").toString();
			p.subtitle = po.value("subtitle").toString();
			p.label = po.value("label").toString(p.headline);
			p.template_id = std::clamp(po.value("template_id").toInt(0), 0, TEMPLATE_COUNT - 1);
			p.accent_id = std::clamp(po.value("accent_id").toInt(0), 0, ACCENT_COUNT - 1);
			if (po.contains("design") && po.value("design").isObject()) {
				p.has_design = true;
				p.design = design_from_json(po.value("design").toObject(),
							    make_default_design(p.template_id, p.accent_id));
			}
			cfg->presets.push_back(p);
			++added;
		}
		if (added > 0) {
			save_all_titles();
			load_scene_into_ui(current_scene_);
		}
	}

	std::string current_scene_;
	bool loading_ui_ = false;
	bool has_undo_ = false;
	QString undo_head_;
	QString undo_sub_;
	int selected_accent_ = 0;

	QTabWidget *tabs_ = nullptr;
	QTimer *auto_hide_timer_ = nullptr;
	QComboBox *scene_combo_ = nullptr;
	QComboBox *tpl_combo_ = nullptr;
	std::array<QPushButton *, ACCENT_COUNT> accent_btns_ = {};
	QLabel *headline_lbl_ = nullptr;
	QLineEdit *headline_edit_ = nullptr;
	QLabel *subtitle_lbl_ = nullptr;
	QPlainTextEdit *subtitle_edit_ = nullptr;
	QFrame *ticker_group_ = nullptr;
	QLabel *speed_lbl_ = nullptr;
	QSlider *speed_slider_ = nullptr;
	QComboBox *tk_mode_combo_ = nullptr;
	QComboBox *tk_dir_combo_ = nullptr;
	QLineEdit *tk_sep_edit_ = nullptr;
	QCheckBox *tk_badge_chk_ = nullptr;
	QCheckBox *live_typing_chk_ = nullptr;

	QFontComboBox *font_combo_ = nullptr;
	QSpinBox *head_size_spin_ = nullptr;
	QSpinBox *sub_size_spin_ = nullptr;
	QCheckBox *bold_chk_ = nullptr;
	QCheckBox *upper_chk_ = nullptr;
	QCheckBox *shadow_chk_ = nullptr;
	QPushButton *col_accent_btn_ = nullptr;
	QPushButton *col_bg_btn_ = nullptr;
	QPushButton *col_head_btn_ = nullptr;
	QPushButton *col_sub_btn_ = nullptr;
	QLabel *bg_op_lbl_ = nullptr;
	QSlider *bg_op_slider_ = nullptr;
	QLabel *radius_lbl_ = nullptr;
	QSlider *radius_slider_ = nullptr;
	QLabel *pad_lbl_ = nullptr;
	QSlider *pad_slider_ = nullptr;
	QSpinBox *pos_x_spin_ = nullptr;
	QSpinBox *pos_y_spin_ = nullptr;
	QLabel *scale_lbl_ = nullptr;
	QSlider *scale_slider_ = nullptr;

	QComboBox *anim_combo_ = nullptr;
	QComboBox *ease_combo_ = nullptr;
	QLabel *in_dur_lbl_ = nullptr;
	QSlider *in_dur_slider_ = nullptr;
	QLabel *out_dur_lbl_ = nullptr;
	QSlider *out_dur_slider_ = nullptr;
	QSpinBox *auto_hide_spin_ = nullptr;

	QPushButton *btn_show_ = nullptr;
	QPushButton *btn_replay_ = nullptr;
	QPushButton *btn_hide_ = nullptr;
	QListWidget *preset_list_ = nullptr;
};

} // namespace

bool is_title_scene(const std::string &scene_name)
{
	load_all_titles();
	return g_titles.find(scene_name) != g_titles.end();
}

void create_title_input_dialog()
{
	load_all_titles();
	auto *main_win = static_cast<QWidget *>(obs_frontend_get_main_window());

	QStringList templates = {
		"Lower Third Modern (Nama + Jabatan)",
		"Running Text / Ticker (Teks Berjalan)",
		"Event / Wedding Title (Tengah Bawah)",
		"Broadcast Pill / Glass Bar (Kiri Bawah)",
	};

	bool ok_tpl = false;
	QString chosen = QInputDialog::getItem(main_win, "Buat vMix Title Baru", "Pilih Template Title:", templates, 0,
					       false, &ok_tpl);
	if (!ok_tpl)
		return;

	int tpl_id = std::max(0, static_cast<int>(templates.indexOf(chosen)));
	const char *prefix = (tpl_id == 1) ? "TICKER" : (tpl_id == 2 ? "EVENT TITLE" : (tpl_id == 3 ? "PILL" : "TITLE"));
	std::string default_name = make_unique_name(prefix);

	bool ok_name = false;
	QString qname = QInputDialog::getText(main_win, "Nama Kartu Title", "Nama Scene di vMix Inputs:",
					      QLineEdit::Normal, QString::fromUtf8(default_name.c_str()), &ok_name);
	qname = qname.trimmed();
	if (!ok_name || qname.isEmpty())
		return;

	std::string scene_name = qname.toUtf8().constData();
	if (!create_obs_title_scene(scene_name, tpl_id)) {
		QMessageBox::warning(main_win, "Nama Sudah Dipakai",
				     "Scene atau Source dengan nama tersebut sudah ada di OBS.");
		return;
	}

	open_title_editor(scene_name);
}

void open_title_editor(const std::string &scene_name)
{
	load_all_titles();
	std::vector<std::string> existing = get_existing_title_scenes();
	if (existing.empty() && scene_name.empty()) {
		create_title_input_dialog();
		return;
	}

	if (!g_editor_dialog) {
		auto *main_win = static_cast<QWidget *>(obs_frontend_get_main_window());
		g_editor_dialog = new VmixTitleEditorDialog(main_win);
	}

	auto *dlg = static_cast<VmixTitleEditorDialog *>(g_editor_dialog.data());
	dlg->refresh_scene_list(scene_name);
	dlg->show();
	dlg->raise();
	dlg->activateWindow();
}

void handle_scene_renamed(const std::string &old_name, const std::string &new_name)
{
	load_all_titles();
	auto it = g_titles.find(old_name);
	if (it == g_titles.end())
		return;

	TitleConfig cfg = std::move(it->second);
	g_titles.erase(it);
	cfg.scene_name = new_name;
	g_titles[new_name] = std::move(cfg);
	save_all_titles();

	if (g_editor_dialog && g_editor_dialog->isVisible()) {
		static_cast<VmixTitleEditorDialog *>(g_editor_dialog.data())->refresh_scene_list(new_name);
	}
}

void handle_scene_deleted(const std::string &scene_name)
{
	load_all_titles();
	if (g_titles.erase(scene_name) > 0) {
		save_all_titles();
		if (g_editor_dialog && g_editor_dialog->isVisible()) {
			static_cast<VmixTitleEditorDialog *>(g_editor_dialog.data())->refresh_scene_list();
		}
	}
}

void cleanup_title_editor()
{
	if (g_editor_dialog) {
		g_editor_dialog->close();
		delete g_editor_dialog;
		g_editor_dialog = nullptr;
	}
}

} // namespace vmix_title
