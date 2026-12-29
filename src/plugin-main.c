/*
OBS vMix Studio UI
Copyright (C) 2026 Multimaxx Production

This program is free software; you can redistribute it and/or modify
it under the terms of the GNU General Public License as published by
the Free Software Foundation; either version 2 of the License, or
(at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program. If not, see <https://www.gnu.org/licenses/>
*/

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <plugin-support.h>

#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QMetaObject>
#include <QPointer>
#include <QPushButton>
#include <QScrollArea>
#include <QString>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <cstring>
#include <string>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

namespace {

QPointer<QWidget> g_grid_content;
QPointer<QGridLayout> g_grid_layout;

void select_transition_by_id(const char *transition_id)
{
	obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);

	for (size_t i = 0; i < transitions.sources.num; ++i) {
		obs_source_t *src = transitions.sources.array[i];
		const char *id = obs_source_get_id(src);
		if (id && std::strcmp(id, transition_id) == 0) {
			obs_frontend_set_current_transition(src);
			break;
		}
	}

	obs_frontend_source_list_free(&transitions);
}

void trigger_obs_transition(const char *transition_id)
{
	if (!obs_frontend_preview_program_mode_active()) {
		obs_frontend_set_preview_program_mode(true);
	}
	select_transition_by_id(transition_id);
	obs_frontend_preview_program_trigger_transition();
}

void send_scene_to_preview(const std::string &scene_name)
{
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return;

	if (!obs_frontend_preview_program_mode_active()) {
		obs_frontend_set_preview_program_mode(true);
	}
	obs_frontend_set_current_preview_scene(src);
	obs_source_release(src);
}

void send_scene_to_program(const std::string &scene_name, const char *transition_id)
{
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return;

	select_transition_by_id(transition_id);
	obs_frontend_set_current_scene(src);
	obs_source_release(src);
}

void open_scene_filters(const std::string &scene_name)
{
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return;

	obs_frontend_open_source_filters(src);
	obs_source_release(src);
}

void rebuild_input_grid()
{
	if (!g_grid_layout || !g_grid_content)
		return;

	while (QLayoutItem *item = g_grid_layout->takeAt(0)) {
		if (QWidget *w = item->widget()) {
			w->deleteLater();
		}
		delete item;
	}

	std::string program_name;
	if (obs_source_t *prog = obs_frontend_get_current_scene()) {
		const char *n = obs_source_get_name(prog);
		if (n)
			program_name = n;
		obs_source_release(prog);
	}

	std::string preview_name;
	if (obs_frontend_preview_program_mode_active()) {
		if (obs_source_t *prev = obs_frontend_get_current_preview_scene()) {
			const char *n = obs_source_get_name(prev);
			if (n)
				preview_name = n;
			obs_source_release(prev);
		}
	}

	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);

	const int cols = 4;
	for (size_t i = 0; i < scenes.sources.num; ++i) {
		obs_source_t *scene = scenes.sources.array[i];
		const char *raw_name = obs_source_get_name(scene);
		if (!raw_name)
			continue;

		std::string scene_name(raw_name);
		bool is_program = (scene_name == program_name);
		bool is_preview = (!is_program && scene_name == preview_name);

		QString header_color = "#1e3a5f";
		QString status_text = "STANDBY";
		if (is_program) {
			header_color = "#16a34a";
			status_text = "LIVE (PROGRAM)";
		} else if (is_preview) {
			header_color = "#d97706";
			status_text = "PREVIEW";
		}

		auto *card = new QFrame(g_grid_content);
		card->setFrameShape(QFrame::StyledPanel);
		card->setMinimumSize(175, 130);
		card->setStyleSheet(
			"QFrame { background-color: #161b22; border: 1px solid #2b3544; border-radius: 3px; }");

		auto *card_layout = new QVBoxLayout(card);
		card_layout->setContentsMargins(0, 0, 0, 4);
		card_layout->setSpacing(4);

		auto *header = new QLabel(
			QString(" %1  %2").arg(static_cast<int>(i) + 1).arg(QString::fromUtf8(raw_name)),
			card);
		header->setStyleSheet(
			QString("background-color: %1; color: #ffffff; font-weight: 700; padding: 4px 6px; border: none;")
				.arg(header_color));
		card_layout->addWidget(header);

		auto *preview_btn = new QPushButton(status_text, card);
		preview_btn->setMinimumHeight(64);
		preview_btn->setStyleSheet(
			"QPushButton { background-color: #0b0f14; color: #94a3b8; border: none; font-weight: 600; }"
			"QPushButton:hover { background-color: #111827; color: #ffffff; }");
		QObject::connect(preview_btn, &QPushButton::clicked, [scene_name]() {
			send_scene_to_preview(scene_name);
		});
		card_layout->addWidget(preview_btn);

		auto *btn_row = new QHBoxLayout();
		btn_row->setContentsMargins(4, 0, 4, 0);
		btn_row->setSpacing(3);

		const char *mini_btn_style =
			"QPushButton { background-color: #232c38; color: #e5e7eb; border: 1px solid #354254;"
			" border-radius: 2px; padding: 3px 5px; font-size: 11px; font-weight: 600; }"
			"QPushButton:hover { background-color: #334155; }";

		auto *btn_fade = new QPushButton("Quick Play", card);
		btn_fade->setStyleSheet(mini_btn_style);
		QObject::connect(btn_fade, &QPushButton::clicked, [scene_name]() {
			send_scene_to_program(scene_name, "fade_transition");
		});

		auto *btn_cut = new QPushButton("Cut", card);
		btn_cut->setStyleSheet(mini_btn_style);
		QObject::connect(btn_cut, &QPushButton::clicked, [scene_name]() {
			send_scene_to_program(scene_name, "cut_transition");
		});

		auto *btn_gear = new QPushButton(QString::fromUtf8("\xE2\x9A\x99"), card);
		btn_gear->setToolTip("Buka Filters OBS untuk Scene ini");
		btn_gear->setMaximumWidth(28);
		btn_gear->setStyleSheet(mini_btn_style);
		QObject::connect(btn_gear, &QPushButton::clicked, [scene_name]() {
			open_scene_filters(scene_name);
		});

		btn_row->addWidget(btn_fade);
		btn_row->addWidget(btn_cut);
		btn_row->addWidget(btn_gear);
		card_layout->addLayout(btn_row);

		int row = static_cast<int>(i) / cols;
		int col = static_cast<int>(i) % cols;
		g_grid_layout->addWidget(card, row, col);
	}

	obs_frontend_source_list_free(&scenes);
}

QWidget *create_transition_dock()
{
	auto *container = new QWidget();
	container->setObjectName("vmixTransitionDock");
	container->setMinimumWidth(104);
	container->setStyleSheet("QWidget#vmixTransitionDock { background-color: #131820; }");

	auto *layout = new QVBoxLayout(container);
	layout->setContentsMargins(6, 6, 6, 6);
	layout->setSpacing(6);

	const char *btn_style =
		"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
		" border-radius: 3px; padding: 7px 4px; font-weight: 700; }"
		"QPushButton:hover { background-color: #334155; }"
		"QPushButton:pressed { background-color: #2563eb; }";

	auto add_btn = [&](const char *label) {
		auto *btn = new QPushButton(label, container);
		btn->setStyleSheet(btn_style);
		layout->addWidget(btn);
		return btn;
	};

	QPushButton *btn_quick = add_btn("Quick Play");
	QPushButton *btn_cut = add_btn("Cut");
	QPushButton *btn_fade = add_btn("Fade");
	QPushButton *btn_studio = add_btn("Studio Mode");

	QObject::connect(btn_quick, &QPushButton::clicked, []() {
		trigger_obs_transition("fade_transition");
	});
	QObject::connect(btn_cut, &QPushButton::clicked, []() {
		trigger_obs_transition("cut_transition");
	});
	QObject::connect(btn_fade, &QPushButton::clicked, []() {
		trigger_obs_transition("fade_transition");
	});
	QObject::connect(btn_studio, &QPushButton::clicked, []() {
		bool active = obs_frontend_preview_program_mode_active();
		obs_frontend_set_preview_program_mode(!active);
	});

	auto *clock_lbl = new QLabel(QTime::currentTime().toString("HH:mm:ss"), container);
	clock_lbl->setAlignment(Qt::AlignCenter);
	clock_lbl->setStyleSheet(
		"background-color: #090c10; color: #22c55e; border: 1px solid #2b3544;"
		" border-radius: 3px; font-family: Consolas, monospace; font-size: 14px;"
		" font-weight: 700; padding: 6px;");
	layout->addWidget(clock_lbl);

	auto *live_badge = new QLabel("OFF AIR", container);
	live_badge->setAlignment(Qt::AlignCenter);
	live_badge->setStyleSheet(
		"background-color: #1e293b; color: #94a3b8; border-radius: 3px; font-weight: 700; padding: 4px;");
	layout->addWidget(live_badge);

	auto *timer = new QTimer(container);
	QObject::connect(timer, &QTimer::timeout, [clock_lbl, live_badge]() {
		clock_lbl->setText(QTime::currentTime().toString("HH:mm:ss"));
		bool streaming = obs_frontend_streaming_active();
		bool recording = obs_frontend_recording_active();
		if (streaming && recording) {
			live_badge->setText("LIVE + REC");
			live_badge->setStyleSheet(
				"background-color: #dc2626; color: #ffffff; border-radius: 3px; font-weight: 700; padding: 4px;");
		} else if (streaming) {
			live_badge->setText("LIVE");
			live_badge->setStyleSheet(
				"background-color: #dc2626; color: #ffffff; border-radius: 3px; font-weight: 700; padding: 4px;");
		} else if (recording) {
			live_badge->setText("REC");
			live_badge->setStyleSheet(
				"background-color: #d97706; color: #ffffff; border-radius: 3px; font-weight: 700; padding: 4px;");
		} else {
			live_badge->setText("OFF AIR");
			live_badge->setStyleSheet(
				"background-color: #1e293b; color: #94a3b8; border-radius: 3px; font-weight: 700; padding: 4px;");
		}
	});
	timer->start(500);

	layout->addStretch();
	return container;
}

QWidget *create_input_grid_dock()
{
	auto *scroll = new QScrollArea();
	scroll->setObjectName("vmixInputGridDock");
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setStyleSheet("QScrollArea { background-color: #0f1318; }");

	auto *content = new QWidget();
	content->setStyleSheet("background-color: #0f1318;");

	auto *grid = new QGridLayout(content);
	grid->setContentsMargins(6, 6, 6, 6);
	grid->setSpacing(6);
	grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);

	g_grid_content = content;
	g_grid_layout = grid;

	scroll->setWidget(content);
	return scroll;
}

void on_frontend_event(enum obs_frontend_event event, void *private_data)
{
	(void)private_data;

	switch (event) {
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
	case OBS_FRONTEND_EVENT_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_SCENE_LIST_CHANGED:
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
	case OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED:
	case OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED:
		if (g_grid_content) {
			QPointer<QWidget> target = g_grid_content;
			QMetaObject::invokeMethod(
				target,
				[]() { rebuild_input_grid(); },
				Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_EXIT:
		g_grid_content = nullptr;
		g_grid_layout = nullptr;
		break;
	default:
		break;
	}
}

} // namespace

bool obs_module_load(void)
{
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);

	obs_frontend_add_dock_by_id("vmix_transition_dock", "vMix Transitions", create_transition_dock());
	obs_frontend_add_dock_by_id("vmix_input_grid_dock", "vMix Inputs", create_input_grid_dock());
	obs_frontend_add_event_callback(on_frontend_event, nullptr);

	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(on_frontend_event, nullptr);
	obs_log(LOG_INFO, "plugin unloaded");
}
