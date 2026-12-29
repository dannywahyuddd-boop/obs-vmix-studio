/*
OBS vMix Studio UI - Title Editor Module
Copyright (C) 2026 Multimaxx Production

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.
*/

#include "title-editor.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>

#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFrame>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QPointer>
#include <QPushButton>
#include <QSettings>
#include <QSlider>
#include <QStandardPaths>
#include <QString>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cstdint>
#include <map>
#include <vector>

namespace vmix_title {

namespace {

constexpr int TEMPLATE_COUNT = 3;
constexpr int ACCENT_COUNT = 5;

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

struct TitlePreset {
	QString label;
	QString headline;
	QString subtitle;
	int template_id = 0;
	int accent_id = 0;
};

struct TitleConfig {
	std::string scene_name;
	QString folder_id;
	int template_id = 0;
	int accent_id = 0;
	QString headline = "NAMA PEMBICARA";
	QString subtitle = "Jabatan / Keterangan Acara";
	int ticker_speed = 5;
	bool visible = true;
	uint64_t revision = 1;
	std::vector<TitlePreset> presets;
};

const char *HTML_PART_1 = R"HTML(<!DOCTYPE html>
<html lang="id">
<head>
<meta charset="utf-8">
<style>
  * { box-sizing: border-box; margin: 0; padding: 0; }
  html, body {
    width: 1920px;
    height: 1080px;
    overflow: hidden;
    background: transparent;
    font-family: "Segoe UI", Arial, sans-serif;
    -webkit-font-smoothing: antialiased;
  }
  .tpl {
    position: absolute;
    inset: 0;
    pointer-events: none;
    display: none;
  }
  .tpl.active { display: block; }

  /* Template 0: Lower Third Modern */
  .l3-wrap {
    position: absolute;
    left: 96px;
    bottom: 96px;
    display: flex;
    align-items: stretch;
    max-width: 1280px;
    opacity: 0;
    transform: translate3d(-72px, 0, 0);
    transition: transform 0.45s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.38s ease;
  }
  .l3-wrap.show {
    opacity: 1;
    transform: translate3d(0, 0, 0);
  }
  .l3-bar {
    width: 12px;
    background: var(--accent, #2563eb);
    border-radius: 4px 0 0 4px;
    box-shadow: 0 0 18px var(--accent-glow, #60a5fa);
  }
  .l3-card {
    background: linear-gradient(135deg, rgba(15, 23, 42, 0.95), rgba(30, 41, 59, 0.92));
    border: 1px solid rgba(148, 163, 184, 0.22);
    border-left: none;
    border-radius: 0 8px 8px 0;
    padding: 18px 34px 18px 26px;
    min-width: 440px;
  }
  .l3-head {
    color: #ffffff;
    font-size: 42px;
    font-weight: 800;
    letter-spacing: 0.3px;
    line-height: 1.15;
  }
  .l3-sub {
    margin-top: 6px;
    color: var(--accent-glow, #93c5fd);
    font-size: 24px;
    font-weight: 600;
    letter-spacing: 0.4px;
    line-height: 1.25;
  }
)HTML";

const char *HTML_PART_2 = R"HTML(
  /* Template 1: Running Text / Ticker */
  .tk-wrap {
    position: absolute;
    left: 0;
    right: 0;
    bottom: 42px;
    height: 66px;
    display: flex;
    align-items: stretch;
    background: rgba(11, 15, 20, 0.94);
    border-top: 3px solid var(--accent, #2563eb);
    opacity: 0;
    transform: translate3d(0, 120px, 0);
    transition: transform 0.42s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.32s ease;
  }
  .tk-wrap.show {
    opacity: 1;
    transform: translate3d(0, 0, 0);
  }
  .tk-badge {
    flex: 0 0 auto;
    display: flex;
    align-items: center;
    padding: 0 32px;
    background: var(--accent, #2563eb);
    color: var(--accent-fg, #ffffff);
    font-size: 26px;
    font-weight: 800;
    letter-spacing: 1px;
    text-transform: uppercase;
    z-index: 2;
  }
  .tk-track {
    flex: 1 1 auto;
    overflow: hidden;
    display: flex;
    align-items: center;
    position: relative;
  }
  .tk-text {
    display: inline-block;
    white-space: nowrap;
    padding-left: 100%;
    color: #f8fafc;
    font-size: 28px;
    font-weight: 600;
    letter-spacing: 0.4px;
    animation: vmixMarquee var(--tk-dur, 18s) linear infinite;
    animation-play-state: paused;
  }
  .tk-wrap.show .tk-text {
    animation-play-state: running;
  }
  @keyframes vmixMarquee {
    0% { transform: translate3d(0, 0, 0); }
    100% { transform: translate3d(-100%, 0, 0); }
  }
)HTML";

const char *HTML_PART_3 = R"HTML(
  /* Template 2: Event / Wedding Title */
  .ev-wrap {
    position: absolute;
    left: 50%;
    bottom: 108px;
    transform: translate3d(-50%, 56px, 0);
    opacity: 0;
    min-width: 720px;
    max-width: 1520px;
    padding: 26px 56px;
    text-align: center;
    background: linear-gradient(180deg, rgba(15, 23, 42, 0.93), rgba(9, 13, 22, 0.95));
    border: 1px solid rgba(255, 255, 255, 0.16);
    border-top: 4px solid var(--accent, #d97706);
    border-radius: 10px;
    transition: transform 0.5s cubic-bezier(0.22, 1, 0.36, 1), opacity 0.4s ease;
  }
  .ev-wrap.show {
    opacity: 1;
    transform: translate3d(-50%, 0, 0);
  }
  .ev-head {
    color: #ffffff;
    font-family: Georgia, "Times New Roman", serif;
    font-size: 54px;
    font-weight: 700;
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
    color: #e2e8f0;
    font-size: 24px;
    font-weight: 600;
    letter-spacing: 2.2px;
    text-transform: uppercase;
  }
</style>
</head>
<body>
  <div id="tpl0" class="tpl">
    <div id="l3Wrap" class="l3-wrap">
      <div class="l3-bar"></div>
      <div class="l3-card">
        <div id="l3Head" class="l3-head"></div>
        <div id="l3Sub" class="l3-sub"></div>
      </div>
    </div>
  </div>
  <div id="tpl1" class="tpl">
    <div id="tkWrap" class="tk-wrap">
      <div id="tkBadge" class="tk-badge"></div>
      <div class="tk-track"><div id="tkText" class="tk-text"></div></div>
    </div>
  </div>
  <div id="tpl2" class="tpl">
    <div id="evWrap" class="ev-wrap">
      <div id="evHead" class="ev-head"></div>
      <div class="ev-line"></div>
      <div id="evSub" class="ev-sub"></div>
    </div>
  </div>
)HTML";

const char *HTML_PART_4 = R"HTML(
<script>
  var lastRev = -1;
  var lastTicker = "";
  window.__vmixApplyState = function(s) {
    if (!s || s.rev === lastRev) return;
    lastRev = s.rev;

    var root = document.documentElement;
    root.style.setProperty("--accent", s.accent || "#2563eb");
    root.style.setProperty("--accent-glow", s.glow || "#60a5fa");
    root.style.setProperty("--accent-fg", s.fg || "#ffffff");

    var dur = Math.max(8, 34 - ((s.speed || 5) * 2.4));
    root.style.setProperty("--tk-dur", dur.toFixed(1) + "s");

    var tpl = s.template || 0;
    document.getElementById("tpl0").classList.toggle("active", tpl === 0);
    document.getElementById("tpl1").classList.toggle("active", tpl === 1);
    document.getElementById("tpl2").classList.toggle("active", tpl === 2);

    document.getElementById("l3Head").textContent = s.headline || "";
    var l3Sub = document.getElementById("l3Sub");
    l3Sub.textContent = s.subtitle || "";
    l3Sub.style.display = s.subtitle ? "block" : "none";

    var tkBadge = document.getElementById("tkBadge");
    tkBadge.textContent = s.headline || "INFO";
    tkBadge.style.display = s.headline ? "flex" : "none";
    var tkText = document.getElementById("tkText");
    var nextTicker = s.subtitle || "";
    if (nextTicker !== lastTicker) {
      lastTicker = nextTicker;
      tkText.textContent = nextTicker;
    }

    document.getElementById("evHead").textContent = s.headline || "";
    document.getElementById("evSub").textContent = s.subtitle || "";

    var show = !!s.visible;
    document.getElementById("l3Wrap").classList.toggle("show", show && tpl === 0);
    document.getElementById("tkWrap").classList.toggle("show", show && tpl === 1);
    document.getElementById("evWrap").classList.toggle("show", show && tpl === 2);
  };

  function pollState() {
    var sc = document.createElement("script");
    sc.src = "state.js?t=" + Date.now();
    sc.onload = function() { sc.remove(); };
    sc.onerror = function() { sc.remove(); };
    document.body.appendChild(sc);
  }
  pollState();
  setInterval(pollState, 250);
</script>
</body>
</html>
)HTML";

std::map<std::string, TitleConfig> g_titles;
bool g_loaded = false;
QPointer<QDialog> g_editor_dialog;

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
		cfg.visible = obj.value("visible").toBool(true);
		cfg.revision = static_cast<uint64_t>(std::max<qint64>(1, obj.value("revision").toInteger(1)));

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
			if (!p.label.isEmpty()) {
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
		obj["visible"] = cfg.visible;
		obj["revision"] = static_cast<qint64>(cfg.revision);

		QJsonArray parr;
		for (const auto &p : cfg.presets) {
			QJsonObject po;
			po["label"] = p.label;
			po["headline"] = p.headline;
			po["subtitle"] = p.subtitle;
			po["template_id"] = p.template_id;
			po["accent_id"] = p.accent_id;
			parr.append(po);
		}
		obj["presets"] = parr;
		arr.append(obj);
	}

	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	settings.setValue("vmix_titles_json", QJsonDocument(arr).toJson(QJsonDocument::Compact));
}

QString write_title_files(TitleConfig &cfg, bool write_html)
{
	QString dir_path = get_titles_root_dir() + "/" + cfg.folder_id;
	QDir().mkpath(dir_path);

	QString html_path = dir_path + "/index.html";
	if (write_html || !QFile::exists(html_path)) {
		QFile hf(html_path);
		if (hf.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
			hf.write(HTML_PART_1);
			hf.write(HTML_PART_2);
			hf.write(HTML_PART_3);
			hf.write(HTML_PART_4);
			hf.close();
		}
	}

	++cfg.revision;
	const AccentSpec &acc = ACCENTS[static_cast<size_t>(std::clamp(cfg.accent_id, 0, ACCENT_COUNT - 1))];

	QJsonObject state;
	state["rev"] = static_cast<qint64>(cfg.revision);
	state["template"] = cfg.template_id;
	state["headline"] = cfg.headline;
	state["subtitle"] = cfg.subtitle;
	state["accent"] = QString::fromUtf8(acc.primary);
	state["glow"] = QString::fromUtf8(acc.glow);
	state["fg"] = QString::fromUtf8(acc.text_on_primary);
	state["speed"] = cfg.ticker_speed;
	state["visible"] = cfg.visible;

	QByteArray payload = "window.__vmixApplyState(";
	payload += QJsonDocument(state).toJson(QJsonDocument::Compact);
	payload += ");\n";

	QFile sf(dir_path + "/state.js");
	if (sf.open(QIODevice::WriteOnly | QIODevice::Truncate | QIODevice::Text)) {
		sf.write(payload);
		sf.close();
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

	if (cfg.template_id == 0) {
		cfg.headline = "NAMA PEMBICARA";
		cfg.subtitle = "Jabatan / Narasumber";
	} else if (cfg.template_id == 1) {
		cfg.headline = "LIVE INFO";
		cfg.subtitle = "Selamat datang di siaran langsung kami • Ikuti informasi terbaru di layar Anda • ";
	} else {
		cfg.headline = "THE WEDDING OF";
		cfg.subtitle = "NAMA MEMPELAI • TANGGAL ACARA";
	}

	cfg.presets.push_back({"Default", cfg.headline, cfg.subtitle, cfg.template_id, cfg.accent_id});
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

class VmixTitleEditorDialog : public QDialog {
public:
	explicit VmixTitleEditorDialog(QWidget *parent = nullptr) : QDialog(parent)
	{
		setWindowTitle("vMix Title Editor");
		setWindowFlags(Qt::Window | Qt::WindowCloseButtonHint | Qt::WindowMinimizeButtonHint);
		resize(760, 460);
		setMinimumSize(660, 420);
		setStyleSheet(
			"QDialog { background-color: #131820; color: #f1f5f9; }"
			"QLabel { color: #cbd5e1; font-size: 11px; font-weight: 600; }"
			"QLineEdit, QComboBox { background-color: #0b0f14; color: #f8fafc;"
			" border: 1px solid #334155; border-radius: 3px; padding: 5px 8px; font-size: 12px; }"
			"QListWidget { background-color: #0b0f14; color: #e2e8f0;"
			" border: 1px solid #334155; border-radius: 3px; font-size: 12px; }"
			"QListWidget::item { padding: 6px 8px; border-bottom: 1px solid #1e293b; }"
			"QListWidget::item:selected { background-color: #2563eb; color: #ffffff; }"
			"QCheckBox { color: #cbd5e1; font-size: 11px; }");

		auto *root = new QVBoxLayout(this);
		root->setContentsMargins(10, 10, 10, 10);
		root->setSpacing(8);

		auto *top_row = new QHBoxLayout();
		top_row->setSpacing(6);

		auto *sc_lbl = new QLabel("Title Input:", this);
		scene_combo_ = new QComboBox(this);
		scene_combo_->setMinimumWidth(240);

		auto *btn_new = new QPushButton("+ New Title", this);
		btn_new->setStyleSheet(
			"QPushButton { background-color: #2563eb; color: #ffffff; border: 1px solid #60a5fa;"
			" border-radius: 3px; padding: 5px 12px; font-weight: 700; }"
			"QPushButton:hover { background-color: #1d4ed8; }");

		top_row->addWidget(sc_lbl);
		top_row->addWidget(scene_combo_, 1);
		top_row->addWidget(btn_new);
		root->addLayout(top_row);

		auto *body = new QHBoxLayout();
		body->setSpacing(12);

		// Left Panel: Live Editor
		auto *left_frame = new QFrame(this);
		left_frame->setStyleSheet(
			"QFrame { background-color: #161b22; border: 1px solid #2b3544; border-radius: 4px; }");
		auto *left = new QVBoxLayout(left_frame);
		left->setContentsMargins(10, 10, 10, 10);
		left->setSpacing(8);

		left->addWidget(new QLabel("Template Gaya:", left_frame));
		tpl_combo_ = new QComboBox(left_frame);
		tpl_combo_->addItem("Lower Third Modern (Nama + Jabatan)");
		tpl_combo_->addItem("Running Text / Ticker (Teks Berjalan)");
		tpl_combo_->addItem("Event / Wedding Title (Tengah Bawah)");
		left->addWidget(tpl_combo_);

		left->addWidget(new QLabel("Warna Aksen:", left_frame));
		auto *acc_row = new QHBoxLayout();
		acc_row->setSpacing(6);
		for (int i = 0; i < ACCENT_COUNT; ++i) {
			auto *abtn = new QPushButton(left_frame);
			abtn->setFixedHeight(26);
			abtn->setToolTip(QString::fromUtf8(ACCENTS[static_cast<size_t>(i)].name));
			QObject::connect(abtn, &QPushButton::clicked, [this, i]() {
				select_accent(i);
				apply_current_to_live();
			});
			acc_row->addWidget(abtn);
			accent_btns_[static_cast<size_t>(i)] = abtn;
		}
		left->addLayout(acc_row);

		headline_lbl_ = new QLabel("Headline / Nama:", left_frame);
		left->addWidget(headline_lbl_);
		headline_edit_ = new QLineEdit(left_frame);
		left->addWidget(headline_edit_);

		subtitle_lbl_ = new QLabel("Sub-title / Jabatan:", left_frame);
		left->addWidget(subtitle_lbl_);
		subtitle_edit_ = new QLineEdit(left_frame);
		left->addWidget(subtitle_edit_);

		auto *spd_row = new QHBoxLayout();
		speed_lbl_ = new QLabel("Kecepatan Ticker (5):", left_frame);
		speed_slider_ = new QSlider(Qt::Horizontal, left_frame);
		speed_slider_->setRange(1, 10);
		speed_slider_->setValue(5);
		spd_row->addWidget(speed_lbl_);
		spd_row->addWidget(speed_slider_, 1);
		left->addLayout(spd_row);

		live_typing_chk_ = new QCheckBox("Auto-update langsung saat mengetik", left_frame);
		live_typing_chk_->setChecked(false);
		left->addWidget(live_typing_chk_);

		left->addStretch(1);

		auto *btn_apply = new QPushButton("UPDATE LIVE (Enter)", left_frame);
		btn_apply->setFixedHeight(34);
		btn_apply->setStyleSheet(
			"QPushButton { background-color: #2563eb; color: #ffffff; border: 1px solid #60a5fa;"
			" border-radius: 3px; font-weight: 700; font-size: 12px; }"
			"QPushButton:hover { background-color: #1d4ed8; }");
		left->addWidget(btn_apply);

		auto *anim_row = new QHBoxLayout();
		anim_row->setSpacing(6);

		btn_show_ = new QPushButton("ANIMATE IN (SHOW)", left_frame);
		btn_show_->setFixedHeight(34);

		btn_hide_ = new QPushButton("ANIMATE OUT (HIDE)", left_frame);
		btn_hide_->setFixedHeight(34);

		anim_row->addWidget(btn_show_);
		anim_row->addWidget(btn_hide_);
		left->addLayout(anim_row);

		// Right Panel: Presets
		auto *right_frame = new QFrame(this);
		right_frame->setStyleSheet(
			"QFrame { background-color: #161b22; border: 1px solid #2b3544; border-radius: 4px; }");
		auto *right = new QVBoxLayout(right_frame);
		right->setContentsMargins(10, 10, 10, 10);
		right->setSpacing(6);

		right->addWidget(new QLabel("Daftar Preset Cepat (Klik 1x = Live):", right_frame));
		preset_list_ = new QListWidget(right_frame);
		right->addWidget(preset_list_, 1);

		auto *pr_btns = new QHBoxLayout();
		pr_btns->setSpacing(4);
		const char *pbtn_css =
			"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
			" border-radius: 3px; padding: 5px 8px; font-size: 11px; font-weight: 700; }"
			"QPushButton:hover { background-color: #334155; }";

		auto *btn_add_p = new QPushButton("+ Simpan", right_frame);
		btn_add_p->setStyleSheet(pbtn_css);
		auto *btn_upd_p = new QPushButton("Update", right_frame);
		btn_upd_p->setStyleSheet(pbtn_css);
		auto *btn_del_p = new QPushButton("Hapus", right_frame);
		btn_del_p->setStyleSheet(
			"QPushButton { background-color: #7f1d1d; color: #fecaca; border: 1px solid #dc2626;"
			" border-radius: 3px; padding: 5px 8px; font-size: 11px; font-weight: 700; }"
			"QPushButton:hover { background-color: #991b1b; }");

		pr_btns->addWidget(btn_add_p);
		pr_btns->addWidget(btn_upd_p);
		pr_btns->addWidget(btn_del_p);
		right->addLayout(pr_btns);

		body->addWidget(left_frame, 3);
		body->addWidget(right_frame, 2);
		root->addLayout(body, 1);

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

		QObject::connect(tpl_combo_, QOverload<int>::of(&QComboBox::currentIndexChanged), [this](int) {
			if (loading_ui_)
				return;
			update_field_labels();
			apply_current_to_live();
		});

		QObject::connect(headline_edit_, &QLineEdit::returnPressed, [this]() { apply_current_to_live(); });
		QObject::connect(subtitle_edit_, &QLineEdit::returnPressed, [this]() { apply_current_to_live(); });

		QObject::connect(headline_edit_, &QLineEdit::textEdited, [this]() {
			if (live_typing_chk_->isChecked())
				apply_current_to_live();
		});
		QObject::connect(subtitle_edit_, &QLineEdit::textEdited, [this]() {
			if (live_typing_chk_->isChecked())
				apply_current_to_live();
		});

		QObject::connect(speed_slider_, &QSlider::valueChanged, [this](int val) {
			speed_lbl_->setText(QString("Kecepatan Ticker (%1):").arg(val));
			if (!loading_ui_)
				apply_current_to_live();
		});

		QObject::connect(btn_apply, &QPushButton::clicked, [this]() { apply_current_to_live(); });

		QObject::connect(btn_show_, &QPushButton::clicked, [this]() { set_title_visible(true); });
		QObject::connect(btn_hide_, &QPushButton::clicked, [this]() { set_title_visible(false); });

		QObject::connect(preset_list_, &QListWidget::itemClicked, [this](QListWidgetItem *item) {
			if (!item)
				return;
			int row = preset_list_->row(item);
			apply_preset_index(row);
		});

		QObject::connect(btn_add_p, &QPushButton::clicked, [this]() { add_preset(); });
		QObject::connect(btn_upd_p, &QPushButton::clicked, [this]() { update_selected_preset(); });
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

		if (target_idx < 0 && !scenes.empty()) {
			target_idx = 0;
		}
		if (target_idx >= 0) {
			scene_combo_->setCurrentIndex(target_idx);
		}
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
	TitleConfig *active_config()
	{
		auto it = g_titles.find(current_scene_);
		return (it != g_titles.end()) ? &it->second : nullptr;
	}

	void update_field_labels()
	{
		int tpl = tpl_combo_->currentIndex();
		if (tpl == 1) {
			headline_lbl_->setText("Label Kiri Ticker (mis. LIVE INFO / BREAKING):");
			subtitle_lbl_->setText("Teks Berjalan (Running Text):");
			speed_lbl_->setVisible(true);
			speed_slider_->setVisible(true);
		} else if (tpl == 2) {
			headline_lbl_->setText("Judul Acara / Nama Mempelai:");
			subtitle_lbl_->setText("Sub-Judul / Tanggal / Lokasi:");
			speed_lbl_->setVisible(false);
			speed_slider_->setVisible(false);
		} else {
			headline_lbl_->setText("Headline / Nama Pembicara:");
			subtitle_lbl_->setText("Sub-title / Jabatan / Keterangan:");
			speed_lbl_->setVisible(false);
			speed_slider_->setVisible(false);
		}
	}

	void select_accent(int accent_id)
	{
		selected_accent_ = std::clamp(accent_id, 0, ACCENT_COUNT - 1);
		for (int i = 0; i < ACCENT_COUNT; ++i) {
			QPushButton *btn = accent_btns_[static_cast<size_t>(i)];
			if (!btn)
				continue;
			const char *col = ACCENTS[static_cast<size_t>(i)].primary;
			QString border = (i == selected_accent_) ? "2px solid #ffffff" : "1px solid #334155";
			btn->setStyleSheet(
				QString("QPushButton { background-color: %1; border: %2; border-radius: 3px; }")
					.arg(col)
					.arg(border));
		}
	}

	void update_visibility_buttons(bool visible)
	{
		btn_show_->setStyleSheet(
			visible ? "QPushButton { background-color: #16a34a; color: #ffffff; border: 2px solid #86efac;"
				  " border-radius: 3px; font-weight: 700; }"
				: "QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
				  " border-radius: 3px; font-weight: 700; }"
				  "QPushButton:hover { background-color: #15803d; color: #ffffff; }");
		btn_hide_->setStyleSheet(
			!visible ? "QPushButton { background-color: #dc2626; color: #ffffff; border: 2px solid #fca5a5;"
				   " border-radius: 3px; font-weight: 700; }"
				 : "QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
				   " border-radius: 3px; font-weight: 700; }"
				   "QPushButton:hover { background-color: #b91c1c; color: #ffffff; }");
	}

	void load_scene_into_ui(const std::string &scene_name)
	{
		current_scene_ = scene_name;
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;

		loading_ui_ = true;
		tpl_combo_->setCurrentIndex(std::clamp(cfg->template_id, 0, TEMPLATE_COUNT - 1));
		select_accent(cfg->accent_id);
		headline_edit_->setText(cfg->headline);
		subtitle_edit_->setText(cfg->subtitle);
		speed_slider_->setValue(std::clamp(cfg->ticker_speed, 1, 10));
		speed_lbl_->setText(QString("Kecepatan Ticker (%1):").arg(cfg->ticker_speed));
		update_field_labels();
		update_visibility_buttons(cfg->visible);

		preset_list_->clear();
		for (const auto &p : cfg->presets) {
			QString item_txt = QString("%1\n  %2").arg(p.headline).arg(p.subtitle);
			auto *item = new QListWidgetItem(item_txt, preset_list_);
			item->setToolTip(p.label);
		}
		loading_ui_ = false;
	}

	void apply_current_to_live()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;

		cfg->template_id = std::clamp(tpl_combo_->currentIndex(), 0, TEMPLATE_COUNT - 1);
		cfg->accent_id = selected_accent_;
		cfg->headline = headline_edit_->text();
		cfg->subtitle = subtitle_edit_->text();
		cfg->ticker_speed = speed_slider_->value();

		write_title_files(*cfg, false);
		save_all_titles();
	}

	void set_title_visible(bool visible)
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;

		cfg->visible = visible;
		update_visibility_buttons(visible);
		apply_current_to_live();
	}

	void apply_preset_index(int row)
	{
		TitleConfig *cfg = active_config();
		if (!cfg || row < 0 || static_cast<size_t>(row) >= cfg->presets.size())
			return;

		const TitlePreset &p = cfg->presets[static_cast<size_t>(row)];
		loading_ui_ = true;
		tpl_combo_->setCurrentIndex(std::clamp(p.template_id, 0, TEMPLATE_COUNT - 1));
		select_accent(p.accent_id);
		headline_edit_->setText(p.headline);
		subtitle_edit_->setText(p.subtitle);
		update_field_labels();
		loading_ui_ = false;

		apply_current_to_live();
	}

	void add_preset()
	{
		TitleConfig *cfg = active_config();
		if (!cfg)
			return;

		TitlePreset p;
		p.headline = headline_edit_->text().trimmed();
		p.subtitle = subtitle_edit_->text().trimmed();
		p.label = p.headline.isEmpty() ? "Preset Baru" : p.headline;
		p.template_id = tpl_combo_->currentIndex();
		p.accent_id = selected_accent_;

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

		TitlePreset &p = cfg->presets[static_cast<size_t>(row)];
		p.headline = headline_edit_->text().trimmed();
		p.subtitle = subtitle_edit_->text().trimmed();
		p.label = p.headline.isEmpty() ? "Preset" : p.headline;
		p.template_id = tpl_combo_->currentIndex();
		p.accent_id = selected_accent_;

		save_all_titles();
		load_scene_into_ui(current_scene_);
		preset_list_->setCurrentRow(row);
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

	std::string current_scene_;
	bool loading_ui_ = false;
	int selected_accent_ = 0;

	QComboBox *scene_combo_ = nullptr;
	QComboBox *tpl_combo_ = nullptr;
	std::array<QPushButton *, ACCENT_COUNT> accent_btns_ = {};
	QLabel *headline_lbl_ = nullptr;
	QLineEdit *headline_edit_ = nullptr;
	QLabel *subtitle_lbl_ = nullptr;
	QLineEdit *subtitle_edit_ = nullptr;
	QLabel *speed_lbl_ = nullptr;
	QSlider *speed_slider_ = nullptr;
	QCheckBox *live_typing_chk_ = nullptr;
	QPushButton *btn_show_ = nullptr;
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
	};

	bool ok_tpl = false;
	QString chosen = QInputDialog::getItem(main_win, "Buat vMix Title Baru", "Pilih Template Title:", templates, 0,
					       false, &ok_tpl);
	if (!ok_tpl)
		return;

	int tpl_id = std::max(0, static_cast<int>(templates.indexOf(chosen)));
	const char *prefix = (tpl_id == 1) ? "TICKER" : (tpl_id == 2 ? "EVENT TITLE" : "TITLE");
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
