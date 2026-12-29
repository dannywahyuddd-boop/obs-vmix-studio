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

#include "title-editor.hpp"

#include <obs-module.h>
#include <obs-frontend-api.h>
#include <graphics/graphics.h>
#include <plugin-support.h>

#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QCursor>
#include <QDockWidget>
#include <QDrag>
#include <QDragEnterEvent>
#include <QDragLeaveEvent>
#include <QDropEvent>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QInputDialog>
#include <QLabel>
#include <QLayout>
#include <QLineEdit>
#include <QList>
#include <QMainWindow>
#include <QMenu>
#include <QMessageBox>
#include <QMetaObject>
#include <QMimeData>
#include <QMouseEvent>
#include <QPaintEngine>
#include <QPoint>
#include <QPointer>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSettings>
#include <QShowEvent>
#include <QSlider>
#include <QString>
#include <QStringList>
#include <QTime>
#include <QTimer>
#include <QVBoxLayout>
#include <QWidget>

#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <functional>
#include <set>
#include <string>
#include <vector>

OBS_DECLARE_MODULE()
OBS_MODULE_USE_DEFAULT_LOCALE(PLUGIN_NAME, "en-US")

namespace {

constexpr uint32_t OVERLAY_CHANNELS[4] = {20, 21, 22, 23};
constexpr uint32_t FTB_CHANNEL = 25;
constexpr int CARD_WIDTHS[3] = {168, 208, 256};
constexpr int PREVIEW_HEIGHTS[3] = {94, 117, 144};
constexpr int MIN_STACK_PER_COL[3] = {5, 6, 7};
constexpr int DURATION_PRESETS[3] = {300, 500, 1000};

constexpr size_t BASE_HOTKEY_COUNT = 8;
constexpr size_t MAX_INPUT_HOTKEYS = 12;

struct HotkeySpec {
	const char *id;
	const char *label;
};

constexpr std::array<HotkeySpec, BASE_HOTKEY_COUNT + (MAX_INPUT_HOTKEYS * 2)> HOTKEY_SPECS = {{
	{"vmix_ui_ftb", "vMix: FTB (Fade to Black)"},
	{"vmix_ui_cut", "vMix: Cut (Preview -> Program)"},
	{"vmix_ui_fade", "vMix: Fade (Preview -> Program)"},
	{"vmix_ui_wipe", "vMix: Merge (Preview -> Program)"},
	{"vmix_ui_overlay_1", "vMix: Overlay 1 (Preview On / Off)"},
	{"vmix_ui_overlay_2", "vMix: Overlay 2 (Preview On / Off)"},
	{"vmix_ui_overlay_3", "vMix: Overlay 3 (Preview On / Off)"},
	{"vmix_ui_overlay_4", "vMix: Overlay 4 (Preview On / Off)"},
	{"vmix_ui_input_cut_1", "vMix: Input 1 -> Program (Cut)"},
	{"vmix_ui_input_cut_2", "vMix: Input 2 -> Program (Cut)"},
	{"vmix_ui_input_cut_3", "vMix: Input 3 -> Program (Cut)"},
	{"vmix_ui_input_cut_4", "vMix: Input 4 -> Program (Cut)"},
	{"vmix_ui_input_cut_5", "vMix: Input 5 -> Program (Cut)"},
	{"vmix_ui_input_cut_6", "vMix: Input 6 -> Program (Cut)"},
	{"vmix_ui_input_cut_7", "vMix: Input 7 -> Program (Cut)"},
	{"vmix_ui_input_cut_8", "vMix: Input 8 -> Program (Cut)"},
	{"vmix_ui_input_cut_9", "vMix: Input 9 -> Program (Cut)"},
	{"vmix_ui_input_cut_10", "vMix: Input 10 -> Program (Cut)"},
	{"vmix_ui_input_cut_11", "vMix: Input 11 -> Program (Cut)"},
	{"vmix_ui_input_cut_12", "vMix: Input 12 -> Program (Cut)"},
	{"vmix_ui_input_fade_1", "vMix: Input 1 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_2", "vMix: Input 2 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_3", "vMix: Input 3 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_4", "vMix: Input 4 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_5", "vMix: Input 5 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_6", "vMix: Input 6 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_7", "vMix: Input 7 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_8", "vMix: Input 8 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_9", "vMix: Input 9 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_10", "vMix: Input 10 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_11", "vMix: Input 11 -> Program (Quick Play)"},
	{"vmix_ui_input_fade_12", "vMix: Input 12 -> Program (Quick Play)"},
}};

class VmixHeaderButton : public QPushButton {
public:
	VmixHeaderButton(const QString &text, std::string scene_name, QWidget *parent = nullptr)
		: QPushButton(text, parent),
		  scene_name_(std::move(scene_name))
	{
	}

protected:
	void mousePressEvent(QMouseEvent *event) override
	{
		if (event->button() == Qt::LeftButton) {
			drag_start_pos_ = event->pos();
			dragging_ = false;
		}
		QPushButton::mousePressEvent(event);
	}

	void mouseMoveEvent(QMouseEvent *event) override
	{
		if ((event->buttons() & Qt::LeftButton) && !dragging_) {
			int dist = (event->pos() - drag_start_pos_).manhattanLength();
			if (dist >= QApplication::startDragDistance()) {
				dragging_ = true;
				setDown(false);
				auto *drag = new QDrag(this);
				auto *mime = new QMimeData();
				mime->setData("application/x-obs-vmix-scene", QByteArray(scene_name_.c_str()));
				drag->setMimeData(mime);
				drag->exec(Qt::MoveAction);
				dragging_ = false;
				return;
			}
		}
		QPushButton::mouseMoveEvent(event);
	}

	void mouseReleaseEvent(QMouseEvent *event) override
	{
		if (dragging_) {
			dragging_ = false;
			setDown(false);
			event->accept();
			return;
		}
		QPushButton::mouseReleaseEvent(event);
	}

private:
	std::string scene_name_;
	QPoint drag_start_pos_;
	bool dragging_ = false;
};

class VmixCardFrame : public QFrame {
public:
	using DropCallback = std::function<void(const std::string &, const std::string &)>;

	VmixCardFrame(std::string scene_name, DropCallback on_drop, QWidget *parent = nullptr)
		: QFrame(parent),
		  scene_name_(std::move(scene_name)),
		  on_drop_(std::move(on_drop))
	{
		setObjectName("vmixCardFrame");
		setFrameShape(QFrame::StyledPanel);
		setAcceptDrops(true);
		set_normal_style();
	}

	void set_normal_style()
	{
		setStyleSheet("QFrame#vmixCardFrame { background-color: #161b22; border: 1px solid #2b3544;"
			      " border-radius: 3px; }");
	}

protected:
	void dragEnterEvent(QDragEnterEvent *event) override
	{
		if (event->mimeData() && event->mimeData()->hasFormat("application/x-obs-vmix-scene")) {
			std::string src_name = event->mimeData()->data("application/x-obs-vmix-scene").toStdString();
			if (!src_name.empty() && src_name != scene_name_) {
				const char *drag_css =
					"QFrame#vmixCardFrame { background-color: #161b22; border: 2px solid #3b82f6;"
					" border-radius: 3px; }";
				setStyleSheet(drag_css);
				event->acceptProposedAction();
				return;
			}
		}
		QFrame::dragEnterEvent(event);
	}

	void dragLeaveEvent(QDragLeaveEvent *event) override
	{
		set_normal_style();
		QFrame::dragLeaveEvent(event);
	}

	void dropEvent(QDropEvent *event) override
	{
		set_normal_style();
		if (event->mimeData() && event->mimeData()->hasFormat("application/x-obs-vmix-scene")) {
			std::string src_name = event->mimeData()->data("application/x-obs-vmix-scene").toStdString();
			if (!src_name.empty() && src_name != scene_name_ && on_drop_) {
				event->acceptProposedAction();
				on_drop_(src_name, scene_name_);
				return;
			}
		}
		QFrame::dropEvent(event);
	}

private:
	std::string scene_name_;
	DropCallback on_drop_;
};

class VmixPreviewWidget : public QWidget {
public:
	VmixPreviewWidget(const std::string &scene_name, int initial_height, std::function<void()> on_click,
			  QWidget *parent = nullptr)
		: QWidget(parent),
		  on_click_(std::move(on_click))
	{
		setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		setFixedHeight(initial_height);
		setCursor(Qt::PointingHandCursor);

#ifdef _WIN32
		setAttribute(Qt::WA_PaintOnScreen);
		setAttribute(Qt::WA_StaticContents);
		setAttribute(Qt::WA_NoSystemBackground);
		setAttribute(Qt::WA_OpaquePaintEvent);
		setAttribute(Qt::WA_DontCreateNativeAncestors);
		setAttribute(Qt::WA_NativeWindow);
#endif

		if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
			weak_source_ = obs_source_get_weak_source(src);
			obs_source_inc_showing(src);
			obs_source_release(src);
		}
	}

	~VmixPreviewWidget() override
	{
		destroy_display();
		if (weak_source_) {
			if (obs_source_t *src = obs_weak_source_get_source(weak_source_)) {
				obs_source_dec_showing(src);
				obs_source_release(src);
			}
			obs_weak_source_release(weak_source_);
			weak_source_ = nullptr;
		}
	}

	void destroy_display()
	{
		if (display_) {
			obs_display_remove_draw_callback(display_, draw_callback, this);
			obs_display_destroy(display_);
			display_ = nullptr;
		}
	}

#ifdef _WIN32
	QPaintEngine *paintEngine() const override { return nullptr; }
#endif

protected:
	void paintEvent(QPaintEvent *event) override
	{
#ifdef _WIN32
		(void)event;
		if (!display_)
			create_display();
#else
		QWidget::paintEvent(event);
#endif
	}

	void showEvent(QShowEvent *event) override
	{
		QWidget::showEvent(event);
		create_display();
	}

	void resizeEvent(QResizeEvent *event) override
	{
		QWidget::resizeEvent(event);
		if (display_) {
			qreal dpr = devicePixelRatioF();
			uint32_t cx = static_cast<uint32_t>(std::max(1, static_cast<int>(width() * dpr)));
			uint32_t cy = static_cast<uint32_t>(std::max(1, static_cast<int>(height() * dpr)));
			obs_display_resize(display_, cx, cy);
		} else {
			create_display();
		}
	}

	void mousePressEvent(QMouseEvent *event) override
	{
		if (event->button() == Qt::LeftButton && on_click_) {
			on_click_();
		}
		QWidget::mousePressEvent(event);
	}

private:
	void create_display()
	{
		if (display_ || !isVisible() || width() <= 0 || height() <= 0)
			return;
#ifdef _WIN32
		gs_init_data info = {};
		qreal dpr = devicePixelRatioF();
		info.cx = static_cast<uint32_t>(std::max(1, static_cast<int>(width() * dpr)));
		info.cy = static_cast<uint32_t>(std::max(1, static_cast<int>(height() * dpr)));
		info.format = GS_BGRA;
		info.zsformat = GS_ZS_NONE;
		info.window.hwnd = reinterpret_cast<void *>(winId());

		display_ = obs_display_create(&info, 0xFF0B0F14);
		if (display_) {
			obs_display_add_draw_callback(display_, draw_callback, this);
		}
#endif
	}

	static void draw_callback(void *data, uint32_t cx, uint32_t cy)
	{
		auto *self = static_cast<VmixPreviewWidget *>(data);
		if (!self->weak_source_ || cx == 0 || cy == 0)
			return;

		obs_source_t *src = obs_weak_source_get_source(self->weak_source_);
		if (!src)
			return;

		uint32_t src_cx = obs_source_get_width(src);
		uint32_t src_cy = obs_source_get_height(src);
		struct obs_video_info ovi = {};
		if ((src_cx == 0 || src_cy == 0) && obs_get_video_info(&ovi)) {
			src_cx = ovi.base_width;
			src_cy = ovi.base_height;
		}
		if (src_cx == 0)
			src_cx = 1920;
		if (src_cy == 0)
			src_cy = 1080;

		float target_aspect = static_cast<float>(src_cx) / static_cast<float>(src_cy);
		float widget_aspect = static_cast<float>(cx) / static_cast<float>(cy);

		int new_cx = static_cast<int>(cx);
		int new_cy = static_cast<int>(cy);
		if (widget_aspect > target_aspect) {
			new_cx = static_cast<int>(static_cast<float>(cy) * target_aspect);
		} else {
			new_cy = static_cast<int>(static_cast<float>(cx) / target_aspect);
		}
		int x = (static_cast<int>(cx) - new_cx) / 2;
		int y = (static_cast<int>(cy) - new_cy) / 2;

		gs_viewport_push();
		gs_projection_push();
		gs_ortho(0.0f, static_cast<float>(src_cx), 0.0f, static_cast<float>(src_cy), -100.0f, 100.0f);
		gs_set_viewport(x, y, new_cx, new_cy);

		obs_source_video_render(src);

		gs_projection_pop();
		gs_viewport_pop();
		obs_source_release(src);
	}

	obs_weak_source_t *weak_source_ = nullptr;
	obs_display_t *display_ = nullptr;
	std::function<void()> on_click_;
};

class VmixGridScrollArea : public QScrollArea {
public:
	explicit VmixGridScrollArea(std::function<void()> on_resize, QWidget *parent = nullptr)
		: QScrollArea(parent),
		  on_resize_(std::move(on_resize))
	{
	}

protected:
	void resizeEvent(QResizeEvent *event) override
	{
		QScrollArea::resizeEvent(event);
		if (on_resize_)
			on_resize_();
	}

private:
	std::function<void()> on_resize_;
};

struct CardEntry {
	int card_index = 0;
	std::string scene_name;
	bool minimized = false;
	QPointer<VmixCardFrame> card_frame;
	QPointer<QVBoxLayout> card_layout;
	QPointer<QFrame> header_bar;
	QPointer<QPushButton> header_btn;
	QPointer<QPushButton> min_btn;
	QPointer<VmixPreviewWidget> preview_widget;
	QPointer<QWidget> controls_widget;
	QPointer<QPushButton> audio_btn;
	std::array<QPointer<QPushButton>, 4> ov_btns;
};

struct AudioScanData {
	bool has_audio = false;
	bool any_unmuted = false;
};

struct SceneItemInfo {
	std::string name;
	bool visible = true;
};

QPointer<QWidget> g_inputs_wrapper;
QPointer<QDockWidget> g_inputs_dock;
QPointer<VmixGridScrollArea> g_grid_scroll;
QPointer<QWidget> g_grid_content;
QPointer<QGridLayout> g_grid_layout;
QPointer<QLineEdit> g_search_box;
QPointer<QPushButton> g_filter_all_btn;
QPointer<QPushButton> g_filter_ov_btn;
QPointer<QPushButton> g_studio_btn;
std::array<QPointer<QPushButton>, 3> g_size_btns;
std::array<QPointer<QPushButton>, 3> g_dur_btns;

QPointer<QWidget> g_center_transition_panel;
QPointer<QComboBox> g_transition_combo;
QPointer<QPushButton> g_ftb_btn;
QPointer<QPushButton> g_stream_btn;
QPointer<QPushButton> g_record_btn;
QPointer<QLabel> g_clock_lbl;
QPointer<QLabel> g_live_badge;
std::array<QPointer<QPushButton>, 4> g_ov_status_btns;
std::vector<QPointer<QWidget>> g_hidden_native_widgets;
std::vector<QPointer<QWidget>> g_stack_containers;
std::vector<CardEntry> g_cards;
std::set<std::string> g_minimized_scenes;
std::vector<std::string> g_custom_scene_order;

std::array<obs_source_t *, 4> g_overlay_transitions = {nullptr, nullptr, nullptr, nullptr};
std::array<std::string, 4> g_overlay_scenes;
std::vector<obs_hotkey_id> g_hotkeys;

obs_source_t *g_ftb_transition = nullptr;
obs_source_t *g_ftb_black = nullptr;
bool g_ftb_active = false;
bool g_shutting_down = false;
bool g_filter_overlays_only = false;
bool g_layout_proportioned = false;
int g_size_mode = 1;
int g_last_cols = 0;

void update_card_states();
void rebuild_input_grid();
void reflow_input_grid(bool force = false);
void toggle_overlay_slot(size_t slot, const std::string &scene_name);
void toggle_ftb();
void trigger_obs_transition(const char *transition_id, const char *fallback_id = nullptr);
void trigger_merge_transition();
void refresh_transition_combo();
bool select_transition_by_name(const std::string &name);
void open_add_transition_menu();
std::string make_unique_source_name(const std::string &base);

void save_minimized_scenes()
{
	QStringList list;
	for (const auto &name : g_minimized_scenes) {
		list.append(QString::fromUtf8(name.c_str()));
	}
	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	settings.setValue("minimized_scenes", list);
}

void save_scene_order()
{
	QStringList list;
	for (const auto &name : g_custom_scene_order) {
		list.append(QString::fromUtf8(name.c_str()));
	}
	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	settings.setValue("scene_order", list);
}

void reorder_scene_card(const std::string &src_name, const std::string &dst_name)
{
	if (g_shutting_down || src_name == dst_name)
		return;

	size_t src_idx = g_cards.size();
	size_t dst_idx = g_cards.size();
	for (size_t i = 0; i < g_cards.size(); ++i) {
		if (g_cards[i].scene_name == src_name)
			src_idx = i;
		if (g_cards[i].scene_name == dst_name)
			dst_idx = i;
	}
	if (src_idx >= g_cards.size() || dst_idx >= g_cards.size() || src_idx == dst_idx)
		return;

	if (src_idx < dst_idx) {
		std::rotate(g_cards.begin() + static_cast<ptrdiff_t>(src_idx),
			    g_cards.begin() + static_cast<ptrdiff_t>(src_idx + 1),
			    g_cards.begin() + static_cast<ptrdiff_t>(dst_idx + 1));
	} else {
		std::rotate(g_cards.begin() + static_cast<ptrdiff_t>(dst_idx),
			    g_cards.begin() + static_cast<ptrdiff_t>(src_idx),
			    g_cards.begin() + static_cast<ptrdiff_t>(src_idx + 1));
	}

	g_custom_scene_order.clear();
	for (size_t i = 0; i < g_cards.size(); ++i) {
		g_cards[i].card_index = static_cast<int>(i) + 1;
		g_custom_scene_order.push_back(g_cards[i].scene_name);
	}
	save_scene_order();

	reflow_input_grid(true);
	update_card_states();
}

void ensure_inputs_dock_movable()
{
	if (g_shutting_down || !g_inputs_wrapper)
		return;

	QDockWidget *inputs_dock = nullptr;
	for (QWidget *p = g_inputs_wrapper->parentWidget(); p; p = p->parentWidget()) {
		if (auto *dw = qobject_cast<QDockWidget *>(p)) {
			inputs_dock = dw;
			break;
		}
	}
	if (!inputs_dock)
		return;

	if (g_inputs_dock != inputs_dock) {
		g_inputs_dock = inputs_dock;
		QObject::connect(inputs_dock, &QDockWidget::featuresChanged, [](QDockWidget::DockWidgetFeatures) {
			QPointer<QWidget> target = g_inputs_wrapper;
			if (!target || g_shutting_down)
				return;
			auto fn = []() { ensure_inputs_dock_movable(); };
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		});
	}

	const auto required = QDockWidget::DockWidgetMovable | QDockWidget::DockWidgetFloatable;
	if ((inputs_dock->features() & required) != required) {
		inputs_dock->setFeatures(inputs_dock->features() | required);
	}
	if (QWidget *tb = inputs_dock->titleBarWidget(); tb && tb->isHidden()) {
		tb->show();
	}
}

void apply_card_minimized_visual(CardEntry &card)
{
	if (card.preview_widget && card.minimized) {
		card.preview_widget->destroy_display();
		card.preview_widget->hide();
	}
	if (card.controls_widget) {
		card.controls_widget->setVisible(!card.minimized);
	}
	if (card.card_layout) {
		card.card_layout->setContentsMargins(0, 0, 0, card.minimized ? 0 : 4);
		card.card_layout->setSpacing(card.minimized ? 0 : 3);
	}
	if (card.min_btn) {
		card.min_btn->setText(card.minimized ? "+" : QString::fromUtf8("\xE2\x88\x92"));
		card.min_btn->setToolTip(card.minimized ? "Tampilkan preview & tombol kartu"
							: "Minimize ke title saja (hemat ruang)");
	}
	if (card.card_frame) {
		card.card_frame->adjustSize();
	}
}

void toggle_card_minimized(const std::string &scene_name)
{
	if (g_shutting_down)
		return;

	bool now_min = false;
	auto it = g_minimized_scenes.find(scene_name);
	if (it == g_minimized_scenes.end()) {
		g_minimized_scenes.insert(scene_name);
		now_min = true;
	} else {
		g_minimized_scenes.erase(it);
		now_min = false;
	}
	save_minimized_scenes();

	for (auto &card : g_cards) {
		if (card.scene_name == scene_name) {
			card.minimized = now_min;
			apply_card_minimized_visual(card);
			break;
		}
	}

	reflow_input_grid(true);
	update_card_states();
}

void set_all_cards_minimized(bool minimized)
{
	if (g_shutting_down)
		return;

	if (!minimized) {
		g_minimized_scenes.clear();
	}
	for (auto &card : g_cards) {
		card.minimized = minimized;
		if (minimized) {
			g_minimized_scenes.insert(card.scene_name);
		}
		apply_card_minimized_visual(card);
	}
	save_minimized_scenes();
	reflow_input_grid(true);
	update_card_states();
}

bool layout_contains_widget(QLayout *layout, QWidget *target)
{
	if (!layout || !target)
		return false;

	for (int i = 0; i < layout->count(); ++i) {
		QLayoutItem *item = layout->itemAt(i);
		if (!item)
			continue;
		if (QWidget *w = item->widget()) {
			if (w == target || w->isAncestorOf(target))
				return true;
		} else if (QLayout *sub = item->layout()) {
			if (layout_contains_widget(sub, target))
				return true;
		}
	}
	return false;
}

void hide_widgets_in_layout(QLayout *layout)
{
	if (!layout)
		return;

	for (int i = 0; i < layout->count(); ++i) {
		QLayoutItem *item = layout->itemAt(i);
		if (!item)
			continue;
		if (QWidget *w = item->widget()) {
			if (w != g_center_transition_panel) {
				w->hide();
				g_hidden_native_widgets.push_back(w);
			}
		} else if (QLayout *sub = item->layout()) {
			hide_widgets_in_layout(sub);
		}
	}
}

void update_duration_buttons()
{
	int current_ms = obs_frontend_get_transition_duration();
	const char *sel_css =
		"QPushButton { background-color: #2563eb; color: #ffffff; border: 1px solid #60a5fa;"
		" border-radius: 2px; padding: 2px 0px; font-size: 9px; font-weight: 700; }";
	const char *def_css =
		"QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
		" border-radius: 2px; padding: 2px 0px; font-size: 9px; font-weight: 700; }"
		"QPushButton:hover { background-color: #334155; }";

	for (size_t i = 0; i < 3; ++i) {
		if (!g_dur_btns[i])
			continue;
		bool selected = (current_ms == DURATION_PRESETS[i]);
		g_dur_btns[i]->setStyleSheet(selected ? sel_css : def_css);
	}
}

void refresh_transition_combo()
{
	if (!g_transition_combo || g_shutting_down)
		return;

	std::string current_name;
	if (obs_source_t *cur = obs_frontend_get_current_transition()) {
		if (const char *n = obs_source_get_name(cur)) {
			current_name = n;
		}
		obs_source_release(cur);
	}

	obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);

	g_transition_combo->blockSignals(true);
	g_transition_combo->clear();

	int active_idx = -1;
	for (size_t i = 0; i < transitions.sources.num; ++i) {
		obs_source_t *src = transitions.sources.array[i];
		const char *n = obs_source_get_name(src);
		if (!n || n[0] == '\0')
			continue;
		QString qname = QString::fromUtf8(n);
		g_transition_combo->addItem(qname, qname);
		if (current_name == n) {
			active_idx = g_transition_combo->count() - 1;
		}
	}

	if (active_idx >= 0) {
		g_transition_combo->setCurrentIndex(active_idx);
		const QString qcur = QString::fromUtf8(current_name.c_str());
		g_transition_combo->setToolTip("Transisi aktif: " + qcur + " (T-Bar & dropdown)");
	} else {
		g_transition_combo->setToolTip("Pilih transisi aktif OBS");
	}

	g_transition_combo->blockSignals(false);
	obs_frontend_source_list_free(&transitions);
}

void open_add_transition_menu()
{
	auto *main_win = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	if (!main_win)
		return;

	auto *add_btn = main_win->findChild<QAbstractButton *>("transitionAdd");
	if (add_btn && add_btn->isEnabled()) {
		add_btn->click();
		return;
	}

	QDockWidget *tr_dock = main_win->findChild<QDockWidget *>("transitionsDock");
	if (!tr_dock) {
		const QList<QDockWidget *> docks = main_win->findChildren<QDockWidget *>();
		for (QDockWidget *dw : docks) {
			if (dw && dw->windowTitle().contains("Transition", Qt::CaseInsensitive) &&
			    dw->objectName() != "vmix_transition_dock") {
				tr_dock = dw;
				break;
			}
		}
	}
	if (tr_dock) {
		tr_dock->show();
		tr_dock->raise();
		return;
	}

	const QString info = "Buka Docks -> Scene Transitions di OBS untuk menambah transisi baru (mis. Move).";
	QMessageBox::information(main_win, "Tambah Transisi", info);
}

QWidget *create_center_transition_panel(QWidget *parent)
{
	auto *container = new QWidget(parent);
	container->setObjectName("vmixCenterTransitionPanel");
	container->setFixedWidth(156);
	container->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	container->setStyleSheet("QWidget#vmixCenterTransitionPanel { background-color: #131820;"
				 " border-left: 1px solid #2b3544; border-right: 1px solid #2b3544; }");

	auto *outer = new QVBoxLayout(container);
	outer->setContentsMargins(6, 6, 6, 6);
	outer->setSpacing(5);

	auto *mid_row = new QHBoxLayout();
	mid_row->setContentsMargins(0, 0, 0, 0);
	mid_row->setSpacing(6);

	auto *btn_col = new QVBoxLayout();
	btn_col->setContentsMargins(0, 0, 0, 0);
	btn_col->setSpacing(4);

	const char *btn_style = "QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
				" border-radius: 3px; padding: 5px 4px; font-size: 11px; font-weight: 700; }"
				"QPushButton:hover { background-color: #334155; }"
				"QPushButton:pressed { background-color: #2563eb; }";

	auto add_btn = [&](const char *label) {
		auto *btn = new QPushButton(label, container);
		btn->setFixedHeight(27);
		btn->setStyleSheet(btn_style);
		btn_col->addWidget(btn);
		return btn;
	};

	QPushButton *btn_quick = add_btn("Quick Play");
	QPushButton *btn_cut = add_btn("Cut");
	QPushButton *btn_fade = add_btn("Fade");
	QPushButton *btn_merge = add_btn("Merge");
	btn_merge->setToolTip("Merge via Move Transition (otomatis fallback ke Fade bila belum ada)");
	QPushButton *btn_ftb = add_btn("FTB");
	g_ftb_btn = btn_ftb;

	QObject::connect(btn_quick, &QPushButton::clicked, []() { trigger_obs_transition("fade_transition"); });
	QObject::connect(btn_cut, &QPushButton::clicked, []() { trigger_obs_transition("cut_transition"); });
	QObject::connect(btn_fade, &QPushButton::clicked, []() { trigger_obs_transition("fade_transition"); });
	QObject::connect(btn_merge, &QPushButton::clicked, []() { trigger_merge_transition(); });
	QObject::connect(btn_ftb, &QPushButton::clicked, []() { toggle_ftb(); });

	auto *tbar_col = new QVBoxLayout();
	tbar_col->setContentsMargins(0, 0, 0, 0);
	tbar_col->setSpacing(3);

	auto *tbar_lbl = new QLabel("T-BAR", container);
	tbar_lbl->setObjectName("vmix_tbar_label");
	tbar_lbl->setAlignment(Qt::AlignCenter);
	tbar_lbl->setStyleSheet("color: #94a3b8; font-size: 9px; font-weight: 700;");
	tbar_col->addWidget(tbar_lbl);

	auto *tbar = new QSlider(Qt::Vertical, container);
	tbar->setRange(0, 1023);
	tbar->setValue(0);
	tbar->setInvertedAppearance(true);
	tbar->setMinimumHeight(110);
	tbar->setFixedWidth(36);
	tbar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
	tbar->setToolTip("Tarik ke bawah untuk transisi manual");
	const char *tbar_css = "QSlider { background: transparent; }"
			       "QSlider::groove:vertical { background: #090c10; border: 1px solid #334155;"
			       " width: 8px; border-radius: 4px; }"
			       "QSlider::sub-page:vertical { background: #1e293b; border-radius: 4px; }"
			       "QSlider::add-page:vertical { background: #090c10; border-radius: 4px; }"
			       "QSlider::handle:vertical { background: #cbd5e1; border: 2px solid #475569;"
			       " height: 16px; width: 30px; margin: 0 -12px; border-radius: 3px; }"
			       "QSlider::handle:vertical:hover { background: #f8fafc; }"
			       "QSlider::handle:vertical:pressed { background: #94a3b8; border-color: #e2e8f0; }";
	tbar->setStyleSheet(tbar_css);

	QObject::connect(tbar, &QSlider::sliderPressed, []() {
		if (!obs_frontend_preview_program_mode_active()) {
			obs_frontend_set_preview_program_mode(true);
		}
	});
	QObject::connect(tbar, &QSlider::sliderMoved, [](int val) { obs_frontend_set_tbar_position(val); });
	QObject::connect(tbar, &QSlider::sliderReleased, [tbar]() {
		obs_frontend_release_tbar();
		tbar->blockSignals(true);
		tbar->setValue(0);
		tbar->blockSignals(false);
	});
	tbar_col->addWidget(tbar, 1, Qt::AlignHCenter);

	mid_row->addLayout(btn_col, 1);
	mid_row->addLayout(tbar_col, 0);
	outer->addLayout(mid_row);

	auto *tr_row = new QHBoxLayout();
	tr_row->setContentsMargins(0, 0, 0, 0);
	tr_row->setSpacing(3);

	auto *tr_combo = new QComboBox(container);
	tr_combo->setObjectName("vmix_transition_combo");
	tr_combo->setFixedHeight(24);
	tr_combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
	tr_combo->setMinimumContentsLength(6);
	const char *combo_css = "QComboBox { background-color: #090c10; color: #f1f5f9; border: 1px solid #354254;"
				" border-radius: 3px; padding: 2px 6px; font-size: 10px; font-weight: 600; }"
				"QComboBox:hover { border-color: #60a5fa; }"
				"QComboBox::drop-down { border: none; width: 16px; }"
				"QComboBox QAbstractItemView { background-color: #161b22; color: #f1f5f9;"
				" border: 1px solid #354254; selection-background-color: #2563eb; }";
	tr_combo->setStyleSheet(combo_css);
	QObject::connect(tr_combo, &QComboBox::activated, [tr_combo](int idx) {
		if (idx < 0 || g_shutting_down)
			return;
		std::string selected_name = tr_combo->itemData(idx).toString().toUtf8().constData();
		if (!selected_name.empty()) {
			select_transition_by_name(selected_name);
		}
	});
	g_transition_combo = tr_combo;

	auto *btn_add_tr = new QPushButton("+", container);
	btn_add_tr->setObjectName("vmix_add_transition_btn");
	btn_add_tr->setFixedSize(24, 24);
	btn_add_tr->setCursor(Qt::PointingHandCursor);
	btn_add_tr->setToolTip("Tambah transisi baru (Move, Stinger, Luma Wipe, dll.)");
	const char *add_css = "QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
			      " border-radius: 3px; font-size: 13px; font-weight: 700; padding: 0px; }"
			      "QPushButton:hover { background-color: #2563eb; border-color: #60a5fa; }"
			      "QPushButton:pressed { background-color: #1d4ed8; }";
	btn_add_tr->setStyleSheet(add_css);
	QObject::connect(btn_add_tr, &QPushButton::clicked, []() { open_add_transition_menu(); });

	tr_row->addWidget(tr_combo, 1);
	tr_row->addWidget(btn_add_tr, 0);
	outer->addLayout(tr_row);

	auto *dur_row = new QHBoxLayout();
	dur_row->setSpacing(3);
	const char *dur_labels[3] = {"300ms", "500ms", "1s"};
	for (size_t i = 0; i < 3; ++i) {
		auto *btn = new QPushButton(dur_labels[i], container);
		btn->setFixedHeight(22);
		int ms = DURATION_PRESETS[i];
		btn->setToolTip(QString("Atur durasi transisi OBS ke %1 ms").arg(ms));
		QObject::connect(btn, &QPushButton::clicked, [ms]() {
			obs_frontend_set_transition_duration(ms);
			update_duration_buttons();
		});
		dur_row->addWidget(btn);
		g_dur_btns[i] = btn;
	}
	outer->addLayout(dur_row);

	auto *ov_lbl = new QLabel("OVERLAY", container);
	ov_lbl->setObjectName("vmix_ov_label");
	ov_lbl->setAlignment(Qt::AlignCenter);
	ov_lbl->setStyleSheet("color: #64748b; font-size: 9px; font-weight: 700;");
	outer->addWidget(ov_lbl);

	auto *ov_row = new QHBoxLayout();
	ov_row->setSpacing(3);
	for (size_t s = 0; s < 4; ++s) {
		auto *btn = new QPushButton(QString::number(static_cast<int>(s) + 1), container);
		btn->setFixedHeight(22);
		btn->setToolTip(QString("Klik untuk mematikan Overlay %1").arg(static_cast<int>(s) + 1));
		QObject::connect(btn, &QPushButton::clicked, [s]() { toggle_overlay_slot(s, ""); });
		ov_row->addWidget(btn);
		g_ov_status_btns[s] = btn;
	}
	outer->addLayout(ov_row);

	outer->addStretch(1);

	auto *clock_lbl = new QLabel(QTime::currentTime().toString("HH:mm:ss"), container);
	clock_lbl->setObjectName("vmix_clock_label");
	clock_lbl->setAlignment(Qt::AlignCenter);
	clock_lbl->setStyleSheet("background-color: #090c10; color: #22c55e; border: 1px solid #2b3544;"
				 " border-radius: 3px; font-family: Consolas, monospace; font-size: 13px;"
				 " font-weight: 700; padding: 4px;");
	outer->addWidget(clock_lbl);
	g_clock_lbl = clock_lbl;

	auto *live_badge = new QLabel("OFF AIR", container);
	live_badge->setObjectName("vmix_live_badge");
	live_badge->setAlignment(Qt::AlignCenter);
	live_badge->setStyleSheet("background-color: #1e293b; color: #94a3b8; border-radius: 3px;"
				  " font-size: 11px; font-weight: 700; padding: 3px;");
	outer->addWidget(live_badge);
	g_live_badge = live_badge;

	update_duration_buttons();
	refresh_transition_combo();
	return container;
}

void install_center_transition_panel()
{
	if (g_shutting_down)
		return;

	if (!obs_frontend_preview_program_mode_active()) {
		if (g_center_transition_panel) {
			g_center_transition_panel->hide();
		}
		return;
	}

	auto *main_win = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	if (!main_win)
		return;

	QLabel *preview_lbl = nullptr;
	QLabel *program_lbl = nullptr;

	const QList<QLabel *> labels = main_win->findChildren<QLabel *>();
	for (QLabel *lbl : labels) {
		if (!lbl || lbl->objectName().startsWith("vmix_"))
			continue;

		const QString txt = lbl->text().trimmed();
		if (txt == "Preview" || txt.startsWith("Preview:", Qt::CaseInsensitive)) {
			preview_lbl = lbl;
			lbl->setStyleSheet("QLabel { background-color: #d97706; color: #ffffff; font-weight: 700;"
					   " font-size: 12px; padding: 2px 8px; border-radius: 2px; }");
		} else if (txt == "Program" || txt.startsWith("Program:", Qt::CaseInsensitive)) {
			program_lbl = lbl;
			lbl->setStyleSheet("QLabel { background-color: #16a34a; color: #ffffff; font-weight: 700;"
					   " font-size: 12px; padding: 2px 8px; border-radius: 2px; }");
		}
	}

	if (!preview_lbl || !program_lbl)
		return;

	QHBoxLayout *studio_hbox = nullptr;
	int preview_idx = -1;
	int program_idx = -1;

	const QList<QHBoxLayout *> hboxes = main_win->findChildren<QHBoxLayout *>();
	for (QHBoxLayout *hb : hboxes) {
		if (!hb)
			continue;
		int p_idx = -1;
		int g_idx = -1;
		for (int i = 0; i < hb->count(); ++i) {
			QLayoutItem *item = hb->itemAt(i);
			if (!item)
				continue;
			bool has_prev = false;
			bool has_prog = false;
			if (QWidget *w = item->widget()) {
				has_prev = (w == preview_lbl || w->isAncestorOf(preview_lbl));
				has_prog = (w == program_lbl || w->isAncestorOf(program_lbl));
			} else if (QLayout *sub = item->layout()) {
				has_prev = layout_contains_widget(sub, preview_lbl);
				has_prog = layout_contains_widget(sub, program_lbl);
			}
			if (has_prev)
				p_idx = i;
			if (has_prog)
				g_idx = i;
		}
		if (p_idx != -1 && g_idx != -1 && p_idx != g_idx) {
			studio_hbox = hb;
			preview_idx = p_idx;
			program_idx = g_idx;
			break;
		}
	}

	if (!studio_hbox)
		return;

	int left_idx = std::min(preview_idx, program_idx);
	int right_idx = std::max(preview_idx, program_idx);

	for (int i = left_idx + 1; i < right_idx; ++i) {
		QLayoutItem *item = studio_hbox->itemAt(i);
		if (!item)
			continue;
		if (QWidget *w = item->widget()) {
			if (w != g_center_transition_panel) {
				w->hide();
				g_hidden_native_widgets.push_back(w);
				studio_hbox->setStretch(i, 0);
			}
		} else if (QLayout *sub = item->layout()) {
			hide_widgets_in_layout(sub);
			studio_hbox->setStretch(i, 0);
		}
	}

	if (!g_center_transition_panel) {
		g_center_transition_panel = create_center_transition_panel(studio_hbox->parentWidget());
	}

	int cur_idx = studio_hbox->indexOf(g_center_transition_panel);
	if (cur_idx == -1) {
		studio_hbox->insertWidget(right_idx, g_center_transition_panel);
	}
	g_center_transition_panel->show();

	for (int i = 0; i < studio_hbox->count(); ++i) {
		QLayoutItem *item = studio_hbox->itemAt(i);
		if (!item)
			continue;
		QWidget *w = item->widget();
		if (w == g_center_transition_panel) {
			studio_hbox->setStretch(i, 0);
		} else if ((w && (w == preview_lbl || w->isAncestorOf(preview_lbl) || w == program_lbl ||
				  w->isAncestorOf(program_lbl))) ||
			   (item->layout() && (layout_contains_widget(item->layout(), preview_lbl) ||
					       layout_contains_widget(item->layout(), program_lbl)))) {
			studio_hbox->setStretch(i, 1);
		} else {
			studio_hbox->setStretch(i, 0);
		}
	}
}

void apply_proportional_dock_size()
{
	if (g_shutting_down || g_layout_proportioned || !g_inputs_wrapper)
		return;

	auto *main_win = static_cast<QMainWindow *>(obs_frontend_get_main_window());
	if (!main_win || main_win->height() < 500)
		return;

	QDockWidget *inputs_dock = nullptr;
	for (QWidget *p = g_inputs_wrapper->parentWidget(); p; p = p->parentWidget()) {
		if (auto *dw = qobject_cast<QDockWidget *>(p)) {
			inputs_dock = dw;
			break;
		}
	}

	if (inputs_dock && !inputs_dock->isFloating()) {
		int target_h = std::clamp(static_cast<int>(main_win->height() * 0.42), 250, 420);
		main_win->resizeDocks({inputs_dock}, {target_h}, Qt::Vertical);
		g_layout_proportioned = true;
	}
}

void update_toolbar_buttons()
{
	auto set_tab_style = [](QPushButton *btn, bool active) {
		if (!btn)
			return;
		const char *act_css =
			"QPushButton { background-color: #2563eb; color: #ffffff; border: 1px solid #60a5fa;"
			" border-radius: 2px; padding: 3px 8px; font-size: 11px; font-weight: 700; }";
		const char *idle_css =
			"QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
			" border-radius: 2px; padding: 3px 8px; font-size: 11px; font-weight: 600; }"
			"QPushButton:hover { background-color: #334155; }";
		btn->setStyleSheet(active ? act_css : idle_css);
	};

	set_tab_style(g_filter_all_btn, !g_filter_overlays_only);
	set_tab_style(g_filter_ov_btn, g_filter_overlays_only);

	for (size_t i = 0; i < 3; ++i) {
		set_tab_style(g_size_btns[i], static_cast<int>(i) == g_size_mode);
	}
}

bool scan_scene_audio_cb(obs_scene_t *scene, obs_sceneitem_t *item, void *param)
{
	(void)scene;
	auto *data = static_cast<AudioScanData *>(param);
	obs_source_t *src = obs_sceneitem_get_source(item);
	if (src && (obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO)) {
		data->has_audio = true;
		if (!obs_source_muted(src)) {
			data->any_unmuted = true;
		}
	}
	return true;
}

bool set_scene_audio_mute_cb(obs_scene_t *scene, obs_sceneitem_t *item, void *param)
{
	(void)scene;
	bool mute = *static_cast<bool *>(param);
	obs_source_t *src = obs_sceneitem_get_source(item);
	if (src && (obs_source_get_output_flags(src) & OBS_SOURCE_AUDIO)) {
		obs_source_set_muted(src, mute);
	}
	return true;
}

bool collect_scene_items_cb(obs_scene_t *scene, obs_sceneitem_t *item, void *param)
{
	(void)scene;
	auto *list = static_cast<std::vector<SceneItemInfo> *>(param);
	obs_source_t *src = obs_sceneitem_get_source(item);
	if (src) {
		const char *n = obs_source_get_name(src);
		if (n) {
			list->push_back({std::string(n), obs_sceneitem_visible(item)});
		}
	}
	return true;
}

AudioScanData get_scene_audio_state(const std::string &scene_name)
{
	AudioScanData data;
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return data;

	if (obs_scene_t *scene = obs_scene_from_source(src)) {
		obs_scene_enum_items(scene, scan_scene_audio_cb, &data);
	}
	obs_source_release(src);
	return data;
}

void toggle_scene_audio(const std::string &scene_name)
{
	AudioScanData state = get_scene_audio_state(scene_name);
	if (!state.has_audio)
		return;

	bool should_mute = state.any_unmuted;
	obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
	if (!src)
		return;

	if (obs_scene_t *scene = obs_scene_from_source(src)) {
		obs_scene_enum_items(scene, set_scene_audio_mute_cb, &should_mute);
	}
	obs_source_release(src);
	update_card_states();
}

void toggle_overlay_slot(size_t slot, const std::string &scene_name)
{
	if (slot >= 4 || g_shutting_down)
		return;

	if (!g_overlay_transitions[slot]) {
		std::string tr_name = "vmix_overlay_tr_" + std::to_string(slot + 1);
		g_overlay_transitions[slot] = obs_source_create_private("fade_transition", tr_name.c_str(), nullptr);
		if (g_overlay_transitions[slot]) {
			obs_set_output_source(OVERLAY_CHANNELS[slot], g_overlay_transitions[slot]);
		}
	}

	if (!g_overlay_transitions[slot])
		return;

	if (scene_name.empty() || g_overlay_scenes[slot] == scene_name) {
		obs_transition_start(g_overlay_transitions[slot], OBS_TRANSITION_MODE_AUTO, 250, nullptr);
		g_overlay_scenes[slot].clear();
	} else {
		obs_source_t *src = obs_get_source_by_name(scene_name.c_str());
		if (src) {
			obs_transition_start(g_overlay_transitions[slot], OBS_TRANSITION_MODE_AUTO, 250, src);
			g_overlay_scenes[slot] = scene_name;
			obs_source_release(src);
		}
	}

	update_card_states();
	if (g_filter_overlays_only) {
		reflow_input_grid(true);
	}
}

void toggle_overlay_slot_from_preview(size_t slot)
{
	if (slot >= 4 || g_shutting_down)
		return;

	if (!g_overlay_scenes[slot].empty()) {
		toggle_overlay_slot(slot, "");
		return;
	}

	std::string target_name;
	if (obs_frontend_preview_program_mode_active()) {
		if (obs_source_t *prev = obs_frontend_get_current_preview_scene()) {
			const char *n = obs_source_get_name(prev);
			if (n)
				target_name = n;
			obs_source_release(prev);
		}
	}
	if (target_name.empty()) {
		if (obs_source_t *prog = obs_frontend_get_current_scene()) {
			const char *n = obs_source_get_name(prog);
			if (n)
				target_name = n;
			obs_source_release(prog);
		}
	}
	if (!target_name.empty()) {
		toggle_overlay_slot(slot, target_name);
	}
}

void toggle_ftb()
{
	if (g_shutting_down)
		return;

	if (!g_ftb_black) {
		struct obs_video_info ovi = {};
		uint32_t w = 1920;
		uint32_t h = 1080;
		if (obs_get_video_info(&ovi) && ovi.base_width > 0 && ovi.base_height > 0) {
			w = ovi.base_width;
			h = ovi.base_height;
		}
		obs_data_t *settings = obs_data_create();
		obs_data_set_int(settings, "color", 0xFF000000);
		obs_data_set_int(settings, "width", static_cast<long long>(w));
		obs_data_set_int(settings, "height", static_cast<long long>(h));

		g_ftb_black = obs_source_create_private("color_source_v3", "vmix_ftb_black", settings);
		if (!g_ftb_black) {
			g_ftb_black = obs_source_create_private("color_source", "vmix_ftb_black", settings);
		}
		obs_data_release(settings);
	}

	if (!g_ftb_transition) {
		g_ftb_transition = obs_source_create_private("fade_transition", "vmix_ftb_tr", nullptr);
		if (g_ftb_transition) {
			obs_set_output_source(FTB_CHANNEL, g_ftb_transition);
		}
	}

	if (!g_ftb_transition || !g_ftb_black)
		return;

	g_ftb_active = !g_ftb_active;
	if (g_ftb_active) {
		obs_transition_start(g_ftb_transition, OBS_TRANSITION_MODE_AUTO, 400, g_ftb_black);
	} else {
		obs_transition_start(g_ftb_transition, OBS_TRANSITION_MODE_AUTO, 400, nullptr);
	}

	update_card_states();
}

void cleanup_overlays_and_ftb()
{
	for (size_t i = 0; i < 4; ++i) {
		obs_set_output_source(OVERLAY_CHANNELS[i], nullptr);
		if (g_overlay_transitions[i]) {
			obs_source_release(g_overlay_transitions[i]);
			g_overlay_transitions[i] = nullptr;
		}
		g_overlay_scenes[i].clear();
	}

	obs_set_output_source(FTB_CHANNEL, nullptr);
	if (g_ftb_transition) {
		obs_source_release(g_ftb_transition);
		g_ftb_transition = nullptr;
	}
	if (g_ftb_black) {
		obs_source_release(g_ftb_black);
		g_ftb_black = nullptr;
	}
	g_ftb_active = false;
}

bool select_transition_by_id(const char *transition_id)
{
	bool found = false;
	obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);

	for (size_t i = 0; i < transitions.sources.num; ++i) {
		obs_source_t *src = transitions.sources.array[i];
		const char *id = obs_source_get_id(src);
		if (id && std::strcmp(id, transition_id) == 0) {
			obs_frontend_set_current_transition(src);
			found = true;
			break;
		}
	}

	obs_frontend_source_list_free(&transitions);
	return found;
}

bool select_transition_by_name(const std::string &name)
{
	bool found = false;
	obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);

	for (size_t i = 0; i < transitions.sources.num; ++i) {
		obs_source_t *src = transitions.sources.array[i];
		const char *n = obs_source_get_name(src);
		if (n && name == n) {
			obs_frontend_set_current_transition(src);
			found = true;
			break;
		}
	}

	obs_frontend_source_list_free(&transitions);
	return found;
}

bool select_merge_transition()
{
	obs_frontend_source_list transitions = {};
	obs_frontend_get_transitions(&transitions);

	obs_source_t *move_match = nullptr;
	obs_source_t *name_match = nullptr;
	obs_source_t *fade_match = nullptr;

	for (size_t i = 0; i < transitions.sources.num; ++i) {
		obs_source_t *src = transitions.sources.array[i];
		const char *id = obs_source_get_id(src);
		const char *name = obs_source_get_name(src);

		if (!move_match && id && std::strcmp(id, "move_transition") == 0) {
			move_match = src;
		}
		if (!name_match && name) {
			QString qname = QString::fromUtf8(name);
			if (qname.contains("merge", Qt::CaseInsensitive) ||
			    qname.contains("move", Qt::CaseInsensitive)) {
				name_match = src;
			}
		}
		if (!fade_match && id && std::strcmp(id, "fade_transition") == 0) {
			fade_match = src;
		}
	}

	obs_source_t *chosen = move_match ? move_match : (name_match ? name_match : fade_match);
	bool found = (chosen != nullptr);
	if (chosen) {
		obs_frontend_set_current_transition(chosen);
	}

	obs_frontend_source_list_free(&transitions);
	return found;
}

void trigger_obs_transition(const char *transition_id, const char *fallback_id)
{
	if (!obs_frontend_preview_program_mode_active()) {
		obs_frontend_set_preview_program_mode(true);
	}
	if (!select_transition_by_id(transition_id) && fallback_id) {
		select_transition_by_id(fallback_id);
	}
	obs_frontend_preview_program_trigger_transition();
	refresh_transition_combo();
}

void trigger_merge_transition()
{
	if (!obs_frontend_preview_program_mode_active()) {
		obs_frontend_set_preview_program_mode(true);
	}
	select_merge_transition();
	obs_frontend_preview_program_trigger_transition();
	refresh_transition_combo();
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

void send_card_index_to_program(size_t index, const char *transition_id)
{
	if (g_shutting_down)
		return;

	if (index < g_cards.size()) {
		send_scene_to_program(g_cards[index].scene_name, transition_id);
		return;
	}

	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	if (index < scenes.sources.num) {
		const char *raw_name = obs_source_get_name(scenes.sources.array[index]);
		if (raw_name) {
			send_scene_to_program(std::string(raw_name), transition_id);
		}
	}
	obs_frontend_source_list_free(&scenes);
}

std::string make_unique_source_name(const std::string &base)
{
	for (int idx = 1; idx < 1000; ++idx) {
		std::string candidate = base + " " + std::to_string(idx);
		obs_source_t *existing = obs_get_source_by_name(candidate.c_str());
		if (!existing)
			return candidate;
		obs_source_release(existing);
	}
	return base + " New";
}

void create_quick_input(const std::string &scene_prefix, const char *source_id, const char *fallback_id = nullptr)
{
	if (g_shutting_down)
		return;

	std::string scene_name = make_unique_source_name(scene_prefix);
	obs_scene_t *scene = obs_scene_create(scene_name.c_str());
	if (!scene)
		return;

	if (source_id && source_id[0] != '\0') {
		std::string src_name = make_unique_source_name(scene_prefix + " SRC");
		obs_source_t *src = obs_source_create(source_id, src_name.c_str(), nullptr, nullptr);
		if (!src && fallback_id) {
			src = obs_source_create(fallback_id, src_name.c_str(), nullptr, nullptr);
		}
		if (src) {
			obs_scene_add(scene, src);
			obs_frontend_open_source_properties(src);
			obs_source_release(src);
		}
	}

	obs_scene_release(scene);
}

void open_add_input_menu()
{
	QMenu menu;
	menu.setStyleSheet("QMenu { background-color: #161b22; color: #e5e7eb; border: 1px solid #354254; }"
			   "QMenu::item:selected { background-color: #2563eb; }");

	QAction *act_vmix_title = menu.addAction("vMix Title (GT Style)...");
	QObject::connect(act_vmix_title, &QAction::triggered, []() { vmix_title::create_title_input_dialog(); });

	menu.addSeparator();

	QAction *act_cam = menu.addAction("Camera / Capture Card (HDMI)");
	QObject::connect(act_cam, &QAction::triggered, []() { create_quick_input("KAMERA", "dshow_input"); });

	QAction *act_media = menu.addAction("Video / Media File");
	QObject::connect(act_media, &QAction::triggered, []() { create_quick_input("MEDIA", "ffmpeg_source"); });

	QAction *act_img = menu.addAction("Image / Logo / PNG");
	QObject::connect(act_img, &QAction::triggered, []() { create_quick_input("LOGO", "image_source"); });

	QAction *act_text = menu.addAction("Text / Lower Third (OBS Biasa)");
	QObject::connect(act_text, &QAction::triggered, []() {
		create_quick_input("TITLE", "text_gdiplus_v3", "text_gdiplus_v2");
	});

	QAction *act_browser = menu.addAction("Browser / Web Overlay");
	QObject::connect(act_browser, &QAction::triggered, []() { create_quick_input("WEB", "browser_source"); });

	QAction *act_screen = menu.addAction("Display Capture (Layar PC)");
	QObject::connect(act_screen, &QAction::triggered, []() { create_quick_input("LAYAR", "monitor_capture"); });

	menu.addSeparator();

	QAction *act_empty = menu.addAction("Blank Scene (Kosong)");
	QObject::connect(act_empty, &QAction::triggered, []() { create_quick_input("INPUT", nullptr); });

	menu.exec(QCursor::pos());
}

void rename_scene_dialog(const std::string &scene_name)
{
	auto *main_win = static_cast<QWidget *>(obs_frontend_get_main_window());
	bool ok = false;
	const QString cur_name = QString::fromUtf8(scene_name.c_str());
	const QString label = "Nama baru untuk Scene:";
	QString new_qname = QInputDialog::getText(main_win, "Rename Scene", label, QLineEdit::Normal, cur_name, &ok);
	new_qname = new_qname.trimmed();
	if (!ok || new_qname.isEmpty())
		return;

	std::string new_name = new_qname.toUtf8().constData();
	if (new_name == scene_name)
		return;

	if (obs_source_t *exists = obs_get_source_by_name(new_name.c_str())) {
		obs_source_release(exists);
		const QString warn = "Scene atau Source dengan nama tersebut sudah ada.";
		QMessageBox::warning(main_win, "Nama Sudah Dipakai", warn);
		return;
	}

	if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
		obs_source_set_name(src, new_name.c_str());
		obs_source_release(src);
		for (size_t s = 0; s < 4; ++s) {
			if (g_overlay_scenes[s] == scene_name) {
				g_overlay_scenes[s] = new_name;
			}
		}
		if (g_minimized_scenes.erase(scene_name) > 0) {
			g_minimized_scenes.insert(new_name);
			save_minimized_scenes();
		}
		for (auto &ord : g_custom_scene_order) {
			if (ord == scene_name) {
				ord = new_name;
				save_scene_order();
				break;
			}
		}
		vmix_title::handle_scene_renamed(scene_name, new_name);
		rebuild_input_grid();
	}
}

void duplicate_scene_action(const std::string &scene_name)
{
	if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
		if (obs_scene_t *sc = obs_scene_from_source(src)) {
			std::string dup_name = make_unique_source_name(scene_name + " Copy");
			if (obs_scene_t *dup = obs_scene_duplicate(sc, dup_name.c_str(), OBS_SCENE_DUP_REFS)) {
				obs_scene_release(dup);
			}
		}
		obs_source_release(src);
	}
}

void delete_scene_dialog(const std::string &scene_name)
{
	auto *main_win = static_cast<QWidget *>(obs_frontend_get_main_window());

	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);
	size_t count = scenes.sources.num;
	obs_frontend_source_list_free(&scenes);

	if (count <= 1) {
		const QString warn = "OBS membutuhkan minimal 1 Scene yang tersisa.";
		QMessageBox::warning(main_win, "Tidak Bisa Dihapus", warn);
		return;
	}

	const QString prompt = QString("Hapus Scene \"%1\" dari OBS?").arg(QString::fromUtf8(scene_name.c_str()));
	auto reply = QMessageBox::question(main_win, "Hapus Scene", prompt, QMessageBox::Yes | QMessageBox::No);
	if (reply != QMessageBox::Yes)
		return;

	for (size_t s = 0; s < 4; ++s) {
		if (g_overlay_scenes[s] == scene_name) {
			toggle_overlay_slot(s, "");
		}
	}

	if (g_minimized_scenes.erase(scene_name) > 0) {
		save_minimized_scenes();
	}

	auto ord_it = std::remove(g_custom_scene_order.begin(), g_custom_scene_order.end(), scene_name);
	if (ord_it != g_custom_scene_order.end()) {
		g_custom_scene_order.erase(ord_it, g_custom_scene_order.end());
		save_scene_order();
	}

	vmix_title::handle_scene_deleted(scene_name);

	if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
		obs_source_remove(src);
		obs_source_release(src);
	}
}

void open_card_settings_menu(const std::string &scene_name)
{
	QMenu menu;
	menu.setStyleSheet("QMenu { background-color: #161b22; color: #e5e7eb; border: 1px solid #354254; }"
			   "QMenu::item:selected { background-color: #2563eb; }");

	if (vmix_title::is_title_scene(scene_name)) {
		QAction *act_edit_title = menu.addAction("Edit Title (vMix Title Editor)...");
		QObject::connect(act_edit_title, &QAction::triggered, [scene_name]() {
			vmix_title::open_title_editor(scene_name);
		});
		menu.addSeparator();
	}

	QAction *act_qp = menu.addAction("Quick Play -> Program (Fade)");
	QObject::connect(act_qp, &QAction::triggered, [scene_name]() {
		send_scene_to_program(scene_name, "fade_transition");
	});

	QAction *act_cut = menu.addAction("Cut -> Program");
	QObject::connect(act_cut, &QAction::triggered, [scene_name]() {
		send_scene_to_program(scene_name, "cut_transition");
	});

	AudioScanData audio = get_scene_audio_state(scene_name);
	if (audio.has_audio) {
		QAction *act_audio = menu.addAction(audio.any_unmuted ? "Mute Audio Scene" : "Unmute Audio Scene");
		QObject::connect(act_audio, &QAction::triggered, [scene_name]() { toggle_scene_audio(scene_name); });
	}

	QMenu *ov_menu = menu.addMenu("Overlay (1 - 4)");
	for (size_t s = 0; s < 4; ++s) {
		bool active = (g_overlay_scenes[s] == scene_name);
		QAction *ov_act = ov_menu->addAction(
			QString("%1 Overlay %2").arg(active ? "[ON]" : "[OFF]").arg(static_cast<int>(s) + 1));
		QObject::connect(ov_act, &QAction::triggered, [s, scene_name]() {
			toggle_overlay_slot(s, scene_name);
		});
	}

	menu.addSeparator();

	QAction *act_filters = menu.addAction("Scene Filters (OBS)...");
	QObject::connect(act_filters, &QAction::triggered, [scene_name]() {
		if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
			obs_frontend_open_source_filters(src);
			obs_source_release(src);
		}
	});

	QAction *act_rename = menu.addAction("Rename Scene...");
	QObject::connect(act_rename, &QAction::triggered, [scene_name]() { rename_scene_dialog(scene_name); });

	QAction *act_dup = menu.addAction("Duplicate Scene");
	QObject::connect(act_dup, &QAction::triggered, [scene_name]() { duplicate_scene_action(scene_name); });

	QAction *act_del = menu.addAction("Hapus Scene...");
	QObject::connect(act_del, &QAction::triggered, [scene_name]() { delete_scene_dialog(scene_name); });

	menu.addSeparator();

	std::vector<SceneItemInfo> items;
	if (obs_source_t *src = obs_get_source_by_name(scene_name.c_str())) {
		if (obs_scene_t *scene = obs_scene_from_source(src)) {
			obs_scene_enum_items(scene, collect_scene_items_cb, &items);
		}
		obs_source_release(src);
	}

	if (items.empty()) {
		QAction *empty_act = menu.addAction("(Belum ada Source di Scene ini)");
		empty_act->setEnabled(false);
	} else {
		for (const auto &it : items) {
			QString title = QString("%1 %2")
						.arg(it.visible ? "[ON]" : "[OFF]")
						.arg(QString::fromUtf8(it.name.c_str()));
			QMenu *sub = menu.addMenu(title);
			std::string child_name = it.name;

			QAction *prop_act = sub->addAction("Properties (OBS)...");
			QObject::connect(prop_act, &QAction::triggered, [child_name]() {
				if (obs_source_t *s = obs_get_source_by_name(child_name.c_str())) {
					obs_frontend_open_source_properties(s);
					obs_source_release(s);
				}
			});

			QAction *filt_act = sub->addAction("Filters (OBS)...");
			QObject::connect(filt_act, &QAction::triggered, [child_name]() {
				if (obs_source_t *s = obs_get_source_by_name(child_name.c_str())) {
					obs_frontend_open_source_filters(s);
					obs_source_release(s);
				}
			});

			QAction *vis_act = sub->addAction(it.visible ? "Sembunyikan Source" : "Tampilkan Source");
			QObject::connect(vis_act, &QAction::triggered, [scene_name, child_name]() {
				if (obs_source_t *sc_src = obs_get_source_by_name(scene_name.c_str())) {
					if (obs_scene_t *sc = obs_scene_from_source(sc_src)) {
						if (obs_sceneitem_t *si = obs_scene_find_source(sc, child_name.c_str())) {
							obs_sceneitem_set_visible(si, !obs_sceneitem_visible(si));
						}
					}
					obs_source_release(sc_src);
				}
			});
		}
	}

	menu.exec(QCursor::pos());
}

void handle_hotkey_action(int action_id)
{
	if (g_shutting_down)
		return;

	if (action_id >= static_cast<int>(BASE_HOTKEY_COUNT) &&
	    action_id < static_cast<int>(BASE_HOTKEY_COUNT + MAX_INPUT_HOTKEYS)) {
		size_t slot = static_cast<size_t>(action_id - static_cast<int>(BASE_HOTKEY_COUNT));
		send_card_index_to_program(slot, "cut_transition");
		return;
	}

	if (action_id >= static_cast<int>(BASE_HOTKEY_COUNT + MAX_INPUT_HOTKEYS) &&
	    action_id < static_cast<int>(BASE_HOTKEY_COUNT + (MAX_INPUT_HOTKEYS * 2))) {
		size_t slot = static_cast<size_t>(action_id - static_cast<int>(BASE_HOTKEY_COUNT + MAX_INPUT_HOTKEYS));
		send_card_index_to_program(slot, "fade_transition");
		return;
	}

	switch (action_id) {
	case 0:
		toggle_ftb();
		break;
	case 1:
		trigger_obs_transition("cut_transition");
		break;
	case 2:
		trigger_obs_transition("fade_transition");
		break;
	case 3:
		trigger_merge_transition();
		break;
	case 4:
	case 5:
	case 6:
	case 7:
		toggle_overlay_slot_from_preview(static_cast<size_t>(action_id - 4));
		break;
	default:
		break;
	}
}

void on_hotkey_triggered(void *data, obs_hotkey_id id, obs_hotkey_t *hotkey, bool pressed)
{
	(void)id;
	(void)hotkey;
	if (!pressed || g_shutting_down || !g_grid_content)
		return;

	int action_id = static_cast<int>(reinterpret_cast<intptr_t>(data));
	QPointer<QWidget> target = g_grid_content;
	auto fn = [action_id]() { handle_hotkey_action(action_id); };
	QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
}

void on_save_callback(obs_data_t *save_data, bool saving, void *private_data)
{
	(void)private_data;
	if (!save_data)
		return;

	for (size_t i = 0; i < HOTKEY_SPECS.size() && i < g_hotkeys.size(); ++i) {
		if (g_hotkeys[i] == OBS_INVALID_HOTKEY_ID)
			continue;

		if (saving) {
			obs_data_array_t *arr = obs_hotkey_save(g_hotkeys[i]);
			obs_data_set_array(save_data, HOTKEY_SPECS[i].id, arr);
			obs_data_array_release(arr);
		} else {
			obs_data_array_t *arr = obs_data_get_array(save_data, HOTKEY_SPECS[i].id);
			if (arr) {
				obs_hotkey_load(g_hotkeys[i], arr);
				obs_data_array_release(arr);
			}
		}
	}
}

void update_card_states()
{
	if (g_shutting_down)
		return;

	install_center_transition_panel();
	ensure_inputs_dock_movable();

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

	const char *audio_none_css =
		"QPushButton { background-color: #161b22; color: #475569; border: 1px solid #26303e;"
		" border-radius: 2px; padding: 2px 4px; font-size: 10px; font-weight: 700; }";
	const char *audio_on_css =
		"QPushButton { background-color: #15803d; color: #ffffff; border: 1px solid #22c55e;"
		" border-radius: 2px; padding: 2px 4px; font-size: 10px; font-weight: 700; }";
	const char *audio_off_css =
		"QPushButton { background-color: #232c38; color: #94a3b8; border: 1px solid #354254;"
		" border-radius: 2px; padding: 2px 4px; font-size: 10px; font-weight: 700; }";
	const char *ov_on_css =
		"QPushButton { background-color: #16a34a; color: #ffffff; border: 1px solid #4ade80;"
		" border-radius: 2px; padding: 2px 0px; font-size: 10px; font-weight: 700; }";
	const char *ov_off_css =
		"QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
		" border-radius: 2px; padding: 2px 0px; font-size: 10px; font-weight: 700; }"
		"QPushButton:hover { background-color: #334155; }";
	const char *ov_status_off_css =
		"QPushButton { background-color: #1e2631; color: #94a3b8; border: 1px solid #334155;"
		" border-radius: 2px; padding: 2px 0px; font-size: 10px; font-weight: 700; }";

	for (const auto &card : g_cards) {
		bool is_program = (card.scene_name == program_name);
		bool is_preview = (!is_program && card.scene_name == preview_name);

		QString header_color = "#1e3a5f";
		if (is_program) {
			header_color = "#16a34a";
		} else if (is_preview) {
			header_color = "#d97706";
		}

		if (card.header_bar) {
			const char *radius_css = card.minimized
							 ? "border-radius: 2px;"
							 : "border-top-left-radius: 2px; border-top-right-radius: 2px;";
			card.header_bar->setStyleSheet(
				QString("QFrame#vmixCardHeader { background-color: %1; border: none; %2 }")
					.arg(header_color)
					.arg(radius_css));
		}

		if (card.header_btn) {
			QString title = QString(" %1  %2")
						.arg(card.card_index)
						.arg(QString::fromUtf8(card.scene_name.c_str()));
			if (card.minimized) {
				QStringList ov_tags;
				for (size_t s = 0; s < 4; ++s) {
					if (!g_overlay_scenes[s].empty() && g_overlay_scenes[s] == card.scene_name) {
						ov_tags.append(QString("OV%1").arg(static_cast<int>(s) + 1));
					}
				}
				if (!ov_tags.isEmpty()) {
					title += QString(" [%1]").arg(ov_tags.join(","));
				}
			}
			card.header_btn->setText(title);
		}

		if (card.audio_btn) {
			AudioScanData audio = get_scene_audio_state(card.scene_name);
			if (!audio.has_audio) {
				card.audio_btn->setStyleSheet(audio_none_css);
			} else if (audio.any_unmuted) {
				card.audio_btn->setStyleSheet(audio_on_css);
			} else {
				card.audio_btn->setStyleSheet(audio_off_css);
			}
		}

		for (size_t s = 0; s < 4; ++s) {
			if (!card.ov_btns[s])
				continue;
			bool active = (!g_overlay_scenes[s].empty() && g_overlay_scenes[s] == card.scene_name);
			card.ov_btns[s]->setStyleSheet(active ? ov_on_css : ov_off_css);
		}
	}

	for (size_t s = 0; s < 4; ++s) {
		if (!g_ov_status_btns[s])
			continue;
		bool active = !g_overlay_scenes[s].empty();
		g_ov_status_btns[s]->setStyleSheet(active ? ov_on_css : ov_status_off_css);
	}

	if (g_ftb_btn) {
		const char *ftb_on_css =
			"QPushButton { background-color: #dc2626; color: #ffffff; border: 1px solid #f87171;"
			" border-radius: 3px; padding: 5px 4px; font-size: 11px; font-weight: 700; }";
		const char *ftb_off_css =
			"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
			" border-radius: 3px; padding: 5px 4px; font-size: 11px; font-weight: 700; }"
			"QPushButton:hover { background-color: #334155; }";
		g_ftb_btn->setStyleSheet(g_ftb_active ? ftb_on_css : ftb_off_css);
	}

	if (g_studio_btn) {
		bool studio = obs_frontend_preview_program_mode_active();
		const char *st_on_css =
			"QPushButton { background-color: #1e3a5f; color: #ffffff; border: 1px solid #3b82f6;"
			" border-radius: 3px; padding: 4px 10px; font-weight: 700; }";
		const char *st_off_css =
			"QPushButton { background-color: #232c38; color: #cbd5e1; border: 1px solid #354254;"
			" border-radius: 3px; padding: 4px 10px; font-weight: 700; }";
		g_studio_btn->setStyleSheet(studio ? st_on_css : st_off_css);
	}

	update_duration_buttons();
	refresh_transition_combo();
}

void reflow_input_grid(bool force)
{
	if (!g_grid_layout || !g_grid_scroll || !g_grid_content || g_shutting_down)
		return;

	int card_w = CARD_WIDTHS[g_size_mode];
	int preview_h = PREVIEW_HEIGHTS[g_size_mode];
	int max_stack = MIN_STACK_PER_COL[g_size_mode];
	int avail_w = g_grid_scroll->viewport() ? g_grid_scroll->viewport()->width() : 800;
	int cols = std::max(1, (avail_w - 12) / (card_w + 6));

	if (!force && cols == g_last_cols)
		return;
	g_last_cols = cols;

	for (auto &card : g_cards) {
		if (card.card_frame && card.card_frame->parentWidget() != g_grid_content) {
			card.card_frame->setParent(g_grid_content);
		}
	}

	while (QLayoutItem *item = g_grid_layout->takeAt(0)) {
		delete item;
	}

	for (auto &box : g_stack_containers) {
		if (box) {
			delete box;
		}
	}
	g_stack_containers.clear();

	QString query = g_search_box ? g_search_box->text().trimmed() : QString();
	std::vector<CardEntry *> visible_cards;
	bool any_expanded = false;

	for (auto &card : g_cards) {
		if (!card.card_frame)
			continue;

		card.card_frame->setFixedWidth(card_w);
		if (card.preview_widget) {
			card.preview_widget->setFixedHeight(preview_h);
		}

		bool matches = true;
		if (!query.isEmpty()) {
			QString qname = QString::fromUtf8(card.scene_name.c_str());
			matches = qname.contains(query, Qt::CaseInsensitive);
		}
		if (matches && g_filter_overlays_only) {
			bool on_ov = false;
			for (size_t s = 0; s < 4; ++s) {
				if (g_overlay_scenes[s] == card.scene_name) {
					on_ov = true;
					break;
				}
			}
			matches = on_ov;
		}

		if (matches) {
			visible_cards.push_back(&card);
			if (!card.minimized) {
				any_expanded = true;
			}
		} else {
			if (card.preview_widget) {
				card.preview_widget->destroy_display();
			}
			card.card_frame->hide();
		}
	}

	if (!any_expanded) {
		for (size_t idx = 0; idx < visible_cards.size(); ++idx) {
			CardEntry *card = visible_cards[idx];
			int row = static_cast<int>(idx) / cols;
			int col = static_cast<int>(idx) % cols;
			g_grid_layout->addWidget(card->card_frame, row, col, 1, 1, Qt::AlignTop);
			card->card_frame->show();
			card->card_frame->adjustSize();
		}
		return;
	}

	int slot_idx = 0;
	QVBoxLayout *open_stack_layout = nullptr;
	int open_stack_count = 0;

	for (CardEntry *card : visible_cards) {
		if (!card->minimized) {
			int row = slot_idx / cols;
			int col = slot_idx % cols;
			++slot_idx;

			g_grid_layout->addWidget(card->card_frame, row, col, 1, 1, Qt::AlignTop);
			card->card_frame->show();
			if (card->preview_widget) {
				card->preview_widget->show();
			}
			card->card_frame->adjustSize();
		} else {
			if (!open_stack_layout || open_stack_count >= max_stack) {
				int row = slot_idx / cols;
				int col = slot_idx % cols;
				++slot_idx;

				auto *stack_box = new QWidget(g_grid_content);
				stack_box->setFixedWidth(card_w);
				stack_box->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);
				stack_box->setStyleSheet("background: transparent;");

				auto *stack_layout = new QVBoxLayout(stack_box);
				stack_layout->setContentsMargins(0, 0, 0, 0);
				stack_layout->setSpacing(4);
				stack_layout->setAlignment(Qt::AlignTop);

				g_grid_layout->addWidget(stack_box, row, col, 1, 1, Qt::AlignTop);
				stack_box->show();
				g_stack_containers.push_back(stack_box);

				open_stack_layout = stack_layout;
				open_stack_count = 0;
			}

			open_stack_layout->addWidget(card->card_frame);
			card->card_frame->show();
			card->card_frame->adjustSize();
			++open_stack_count;
		}
	}
}

void clear_input_grid_immediately()
{
	if (g_grid_layout) {
		while (QLayoutItem *item = g_grid_layout->takeAt(0)) {
			delete item;
		}
	}

	for (auto &card : g_cards) {
		if (card.card_frame) {
			delete card.card_frame;
		}
	}
	g_cards.clear();

	for (auto &box : g_stack_containers) {
		if (box) {
			delete box;
		}
	}
	g_stack_containers.clear();
	g_last_cols = 0;
}

void rebuild_input_grid()
{
	if (!g_grid_layout || !g_grid_content || g_shutting_down)
		return;

	clear_input_grid_immediately();

	obs_frontend_source_list scenes = {};
	obs_frontend_get_scenes(&scenes);

	std::vector<std::string> obs_names;
	obs_names.reserve(scenes.sources.num);
	for (size_t i = 0; i < scenes.sources.num; ++i) {
		const char *raw_name = obs_source_get_name(scenes.sources.array[i]);
		if (raw_name && raw_name[0] != '\0') {
			obs_names.emplace_back(raw_name);
		}
	}
	obs_frontend_source_list_free(&scenes);

	std::vector<std::string> ordered_names;
	ordered_names.reserve(obs_names.size());
	std::set<std::string> added;

	for (const auto &saved : g_custom_scene_order) {
		if (std::find(obs_names.begin(), obs_names.end(), saved) != obs_names.end() &&
		    added.insert(saved).second) {
			ordered_names.push_back(saved);
		}
	}
	for (const auto &name : obs_names) {
		if (added.insert(name).second) {
			ordered_names.push_back(name);
		}
	}
	g_custom_scene_order = ordered_names;

	int card_w = CARD_WIDTHS[g_size_mode];
	int preview_h = PREVIEW_HEIGHTS[g_size_mode];

	const char *mini_btn_style =
		"QPushButton { background-color: #232c38; color: #e5e7eb; border: 1px solid #354254;"
		" border-radius: 2px; padding: 2px 4px; font-size: 10px; font-weight: 600; }"
		"QPushButton:hover { background-color: #334155; }";
	const char *header_btn_css =
		"QPushButton { background-color: transparent; color: #ffffff; font-weight: 700;"
		" text-align: left; padding: 3px 6px; border: none; }"
		"QPushButton:hover { background-color: rgba(255, 255, 255, 0.08); }";
	const char *min_btn_css =
		"QPushButton { background-color: transparent; color: #ffffff; font-weight: 700;"
		" font-size: 12px; border: none; border-radius: 2px; padding: 0px; }"
		"QPushButton:hover { background-color: rgba(0, 0, 0, 0.25); }";

	for (size_t i = 0; i < ordered_names.size(); ++i) {
		const std::string &scene_name = ordered_names[i];
		bool is_minimized = (g_minimized_scenes.find(scene_name) != g_minimized_scenes.end());

		auto on_drop = [](const std::string &src_scene, const std::string &dst_scene) {
			if (!g_grid_content || g_shutting_down)
				return;
			QPointer<QWidget> target = g_grid_content;
			auto fn = [src_scene, dst_scene]() { reorder_scene_card(src_scene, dst_scene); };
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		};
		auto *card = new VmixCardFrame(scene_name, on_drop, g_grid_content);
		card->setFixedWidth(card_w);
		card->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Fixed);

		auto *card_layout = new QVBoxLayout(card);
		card_layout->setContentsMargins(0, 0, 0, is_minimized ? 0 : 4);
		card_layout->setSpacing(is_minimized ? 0 : 3);

		auto *header_bar = new QFrame(card);
		header_bar->setObjectName("vmixCardHeader");
		auto *header_layout = new QHBoxLayout(header_bar);
		header_layout->setContentsMargins(0, 0, 2, 0);
		header_layout->setSpacing(0);

		const QString hdr_txt =
			QString(" %1  %2").arg(static_cast<int>(i) + 1).arg(QString::fromUtf8(scene_name.c_str()));
		auto *header_btn = new VmixHeaderButton(hdr_txt, scene_name, header_bar);
		header_btn->setMinimumWidth(0);
		header_btn->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
		header_btn->setCursor(Qt::PointingHandCursor);
		header_btn->setToolTip("Klik kiri: Preview | Tahan & seret: Geser urutan | Klik kanan: Menu cepat");
		header_btn->setContextMenuPolicy(Qt::CustomContextMenu);
		header_btn->setStyleSheet(header_btn_css);
		QObject::connect(header_btn, &QPushButton::clicked, [scene_name]() {
			send_scene_to_preview(scene_name);
		});
		QObject::connect(header_btn, &QWidget::customContextMenuRequested, [scene_name](const QPoint &) {
			open_card_settings_menu(scene_name);
		});

		auto *min_btn = new QPushButton(is_minimized ? "+" : QString::fromUtf8("\xE2\x88\x92"), header_bar);
		min_btn->setFixedSize(22, 22);
		min_btn->setCursor(Qt::PointingHandCursor);
		min_btn->setToolTip(is_minimized ? "Tampilkan preview & tombol kartu"
						 : "Minimize ke title saja (hemat ruang)");
		min_btn->setStyleSheet(min_btn_css);
		QObject::connect(min_btn, &QPushButton::clicked, [scene_name]() {
			toggle_card_minimized(scene_name);
		});

		header_layout->addWidget(header_btn, 1);
		header_layout->addWidget(min_btn, 0);
		card_layout->addWidget(header_bar);

		auto on_preview_click = [scene_name]() { send_scene_to_preview(scene_name); };
		auto *preview = new VmixPreviewWidget(scene_name, preview_h, on_preview_click, card);
		if (is_minimized) {
			preview->hide();
		}
		card_layout->addWidget(preview);

		auto *controls_widget = new QWidget(card);
		controls_widget->setStyleSheet("background: transparent;");
		auto *controls_layout = new QVBoxLayout(controls_widget);
		controls_layout->setContentsMargins(0, 0, 0, 0);
		controls_layout->setSpacing(3);

		auto *row1 = new QHBoxLayout();
		row1->setContentsMargins(4, 0, 4, 0);
		row1->setSpacing(3);

		auto *btn_qp = new QPushButton("Quick Play", controls_widget);
		btn_qp->setStyleSheet(mini_btn_style);
		QObject::connect(btn_qp, &QPushButton::clicked, [scene_name]() {
			send_scene_to_program(scene_name, "fade_transition");
		});

		auto *btn_cut = new QPushButton("Cut", controls_widget);
		btn_cut->setStyleSheet(mini_btn_style);
		QObject::connect(btn_cut, &QPushButton::clicked, [scene_name]() {
			send_scene_to_program(scene_name, "cut_transition");
		});

		auto *btn_audio = new QPushButton("Audio", controls_widget);
		btn_audio->setToolTip("Mute / Unmute sumber audio di Scene ini");
		QObject::connect(btn_audio, &QPushButton::clicked, [scene_name]() { toggle_scene_audio(scene_name); });

		row1->addWidget(btn_qp);
		row1->addWidget(btn_cut);
		row1->addWidget(btn_audio);
		controls_layout->addLayout(row1);

		auto *row2 = new QHBoxLayout();
		row2->setContentsMargins(4, 0, 4, 0);
		row2->setSpacing(3);

		CardEntry entry;
		entry.card_index = static_cast<int>(i) + 1;
		entry.scene_name = scene_name;
		entry.minimized = is_minimized;
		entry.card_frame = card;
		entry.card_layout = card_layout;
		entry.header_bar = header_bar;
		entry.header_btn = header_btn;
		entry.min_btn = min_btn;
		entry.preview_widget = preview;
		entry.controls_widget = controls_widget;
		entry.audio_btn = btn_audio;

		for (size_t s = 0; s < 4; ++s) {
			auto *ov_btn = new QPushButton(QString::number(static_cast<int>(s) + 1), controls_widget);
			const QString ov_tip = QString("Overlay Channel %1 (Fade In / Out di atas Program)")
						       .arg(static_cast<int>(s) + 1);
			ov_btn->setToolTip(ov_tip);
			QObject::connect(ov_btn, &QPushButton::clicked, [s, scene_name]() {
				toggle_overlay_slot(s, scene_name);
			});
			row2->addWidget(ov_btn);
			entry.ov_btns[s] = ov_btn;
		}

		auto *btn_gear = new QPushButton(QString::fromUtf8("\xE2\x9A\x99"), controls_widget);
		btn_gear->setToolTip("Kelola Scene (Rename, Duplicate, Hapus) dan Source OBS");
		btn_gear->setMaximumWidth(26);
		btn_gear->setStyleSheet(mini_btn_style);
		QObject::connect(btn_gear, &QPushButton::clicked, [scene_name]() {
			open_card_settings_menu(scene_name);
		});
		row2->addWidget(btn_gear);
		controls_layout->addLayout(row2);

		if (is_minimized) {
			controls_widget->hide();
		}
		card_layout->addWidget(controls_widget);

		g_cards.push_back(entry);
	}

	reflow_input_grid(true);
	update_card_states();
}

QWidget *create_input_grid_dock()
{
	auto *wrapper = new QWidget();
	wrapper->setObjectName("vmixInputGridDock");
	wrapper->setMinimumHeight(220);
	wrapper->setStyleSheet("QWidget#vmixInputGridDock { background-color: #0f1318; }");
	g_inputs_wrapper = wrapper;

	auto *outer = new QVBoxLayout(wrapper);
	outer->setContentsMargins(0, 0, 0, 0);
	outer->setSpacing(0);

	auto *top_bar = new QFrame(wrapper);
	top_bar->setStyleSheet("QFrame { background-color: #131820; border-bottom: 1px solid #2b3544; }");
	auto *top_layout = new QHBoxLayout(top_bar);
	top_layout->setContentsMargins(6, 3, 6, 3);
	top_layout->setSpacing(4);

	auto *btn_all = new QPushButton("All", top_bar);
	QObject::connect(btn_all, &QPushButton::clicked, []() {
		g_filter_overlays_only = false;
		update_toolbar_buttons();
		reflow_input_grid(true);
	});
	g_filter_all_btn = btn_all;

	auto *btn_ov = new QPushButton("Active Ov", top_bar);
	btn_ov->setToolTip("Tampilkan hanya input yang sedang aktif di Overlay 1-4");
	QObject::connect(btn_ov, &QPushButton::clicked, []() {
		g_filter_overlays_only = true;
		update_toolbar_buttons();
		reflow_input_grid(true);
	});
	g_filter_ov_btn = btn_ov;

	auto *search = new QLineEdit(top_bar);
	search->setPlaceholderText("Cari input...");
	search->setClearButtonEnabled(true);
	search->setMaximumWidth(180);
	search->setStyleSheet("QLineEdit { background-color: #0b0f14; color: #e5e7eb; border: 1px solid #334155;"
			      " border-radius: 3px; padding: 2px 6px; font-size: 11px; }");
	QObject::connect(search, &QLineEdit::textChanged, [](const QString &) { reflow_input_grid(true); });
	g_search_box = search;

	top_layout->addWidget(btn_all);
	top_layout->addWidget(btn_ov);
	top_layout->addWidget(search);
	top_layout->addStretch();

	const char *util_btn_style =
		"QPushButton { background-color: #1e2631; color: #cbd5e1; border: 1px solid #334155;"
		" border-radius: 2px; padding: 3px 7px; font-size: 10px; font-weight: 600; }"
		"QPushButton:hover { background-color: #334155; }";

	auto *btn_min_all = new QPushButton("Min All", top_bar);
	btn_min_all->setToolTip("Minimize semua kartu input ke title saja");
	btn_min_all->setStyleSheet(util_btn_style);
	QObject::connect(btn_min_all, &QPushButton::clicked, []() { set_all_cards_minimized(true); });

	auto *btn_max_all = new QPushButton("Max All", top_bar);
	btn_max_all->setToolTip("Tampilkan kembali preview & tombol semua kartu");
	btn_max_all->setStyleSheet(util_btn_style);
	QObject::connect(btn_max_all, &QPushButton::clicked, []() { set_all_cards_minimized(false); });

	top_layout->addWidget(btn_min_all);
	top_layout->addWidget(btn_max_all);
	top_layout->addSpacing(6);

	const char *size_labels[3] = {"S", "M", "L"};
	for (size_t i = 0; i < 3; ++i) {
		auto *sbtn = new QPushButton(size_labels[i], top_bar);
		sbtn->setMaximumWidth(28);
		sbtn->setToolTip("Ubah dan simpan ukuran kartu preview 16:9");
		int mode = static_cast<int>(i);
		QObject::connect(sbtn, &QPushButton::clicked, [mode]() {
			g_size_mode = mode;
			QSettings settings("MultimaxxProduction", "OBSvMixUI");
			settings.setValue("card_size_mode", g_size_mode);
			update_toolbar_buttons();
			reflow_input_grid(true);
		});
		top_layout->addWidget(sbtn);
		g_size_btns[i] = sbtn;
	}
	outer->addWidget(top_bar);

	auto *scroll = new VmixGridScrollArea([]() { reflow_input_grid(false); }, wrapper);
	scroll->setWidgetResizable(true);
	scroll->setFrameShape(QFrame::NoFrame);
	scroll->setStyleSheet("QScrollArea { background-color: #0f1318; }");
	g_grid_scroll = scroll;

	auto *content = new QWidget();
	content->setStyleSheet("background-color: #0f1318;");

	auto *grid = new QGridLayout(content);
	grid->setContentsMargins(6, 6, 6, 6);
	grid->setSpacing(6);
	grid->setAlignment(Qt::AlignTop | Qt::AlignLeft);

	g_grid_content = content;
	g_grid_layout = grid;

	scroll->setWidget(content);
	outer->addWidget(scroll, 1);

	auto *bar = new QFrame(wrapper);
	bar->setStyleSheet("QFrame { background-color: #131820; border-top: 1px solid #2b3544; }");
	auto *bar_layout = new QHBoxLayout(bar);
	bar_layout->setContentsMargins(6, 4, 6, 4);
	bar_layout->setSpacing(6);

	const char *bar_btn_style =
		"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
		" border-radius: 3px; padding: 4px 10px; font-weight: 700; }"
		"QPushButton:hover { background-color: #334155; }";

	auto *btn_add = new QPushButton("+ Add Input", bar);
	btn_add->setStyleSheet("QPushButton { background-color: #2563eb; color: #ffffff; border: 1px solid #60a5fa;"
			       " border-radius: 3px; padding: 4px 10px; font-weight: 700; }"
			       "QPushButton:hover { background-color: #1d4ed8; }");
	QObject::connect(btn_add, &QPushButton::clicked, []() { open_add_input_menu(); });

	auto *btn_title_ed = new QPushButton("Title Editor", bar);
	btn_title_ed->setToolTip("Buka vMix Title Editor (Lower Third, Running Text, Event Title)");
	btn_title_ed->setStyleSheet(bar_btn_style);
	QObject::connect(btn_title_ed, &QPushButton::clicked, []() { vmix_title::open_title_editor(); });

	auto *btn_rec = new QPushButton("Record", bar);
	btn_rec->setStyleSheet(bar_btn_style);
	QObject::connect(btn_rec, &QPushButton::clicked, []() {
		if (obs_frontend_recording_active()) {
			obs_frontend_recording_stop();
		} else {
			obs_frontend_recording_start();
		}
	});
	g_record_btn = btn_rec;

	auto *btn_stream = new QPushButton("Stream", bar);
	btn_stream->setStyleSheet(bar_btn_style);
	QObject::connect(btn_stream, &QPushButton::clicked, []() {
		if (obs_frontend_streaming_active()) {
			obs_frontend_streaming_stop();
		} else {
			obs_frontend_streaming_start();
		}
	});
	g_stream_btn = btn_stream;

	auto *btn_studio = new QPushButton("Studio Mode", bar);
	btn_studio->setStyleSheet(bar_btn_style);
	QObject::connect(btn_studio, &QPushButton::clicked, []() {
		bool active = obs_frontend_preview_program_mode_active();
		obs_frontend_set_preview_program_mode(!active);
	});
	g_studio_btn = btn_studio;

	auto *btn_refresh = new QPushButton("Refresh Inputs", bar);
	btn_refresh->setStyleSheet(bar_btn_style);
	QObject::connect(btn_refresh, &QPushButton::clicked, []() {
		install_center_transition_panel();
		ensure_inputs_dock_movable();
		refresh_transition_combo();
		rebuild_input_grid();
	});

	bar_layout->addWidget(btn_add);
	bar_layout->addWidget(btn_title_ed);
	bar_layout->addWidget(btn_rec);
	bar_layout->addWidget(btn_stream);
	bar_layout->addWidget(btn_studio);
	bar_layout->addStretch();
	bar_layout->addWidget(btn_refresh);

	outer->addWidget(bar);

	auto *timer = new QTimer(wrapper);
	QObject::connect(timer, &QTimer::timeout, []() {
		if (g_shutting_down)
			return;

		ensure_inputs_dock_movable();

		if (g_clock_lbl) {
			g_clock_lbl->setText(QTime::currentTime().toString("HH:mm:ss"));
		}

		bool streaming = obs_frontend_streaming_active();
		bool recording = obs_frontend_recording_active();

		const char *stream_on_css =
			"QPushButton { background-color: #dc2626; color: #ffffff; border: 1px solid #f87171;"
			" border-radius: 3px; padding: 4px 10px; font-weight: 700; }";
		const char *rec_on_css =
			"QPushButton { background-color: #d97706; color: #ffffff; border: 1px solid #fbbf24;"
			" border-radius: 3px; padding: 4px 10px; font-weight: 700; }";
		const char *out_off_css =
			"QPushButton { background-color: #232c38; color: #f1f5f9; border: 1px solid #354254;"
			" border-radius: 3px; padding: 4px 10px; font-weight: 700; }";

		if (g_stream_btn) {
			g_stream_btn->setText(streaming ? "STOP STREAM" : "Stream");
			g_stream_btn->setStyleSheet(streaming ? stream_on_css : out_off_css);
		}
		if (g_record_btn) {
			g_record_btn->setText(recording ? "STOP REC" : "Record");
			g_record_btn->setStyleSheet(recording ? rec_on_css : out_off_css);
		}
		if (g_live_badge) {
			const char *badge_red = "background-color: #dc2626; color: #ffffff; border-radius: 3px;"
						" font-size: 11px; font-weight: 700; padding: 3px;";
			const char *badge_amber = "background-color: #d97706; color: #ffffff; border-radius: 3px;"
						  " font-size: 11px; font-weight: 700; padding: 3px;";
			const char *badge_off = "background-color: #1e293b; color: #94a3b8; border-radius: 3px;"
						" font-size: 11px; font-weight: 700; padding: 3px;";
			if (streaming && recording) {
				g_live_badge->setText("LIVE + REC");
				g_live_badge->setStyleSheet(badge_red);
			} else if (streaming) {
				g_live_badge->setText("LIVE");
				g_live_badge->setStyleSheet(badge_red);
			} else if (recording) {
				g_live_badge->setText("REC");
				g_live_badge->setStyleSheet(badge_amber);
			} else {
				g_live_badge->setText("OFF AIR");
				g_live_badge->setStyleSheet(badge_off);
			}
		}
	});
	timer->start(500);

	update_toolbar_buttons();
	return wrapper;
}

void on_frontend_event(enum obs_frontend_event event, void *private_data)
{
	(void)private_data;

	switch (event) {
	case OBS_FRONTEND_EVENT_FINISHED_LOADING:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() {
				rebuild_input_grid();
				QTimer::singleShot(150, []() {
					install_center_transition_panel();
					ensure_inputs_dock_movable();
					update_card_states();
				});
				QTimer::singleShot(400, []() {
					install_center_transition_panel();
					ensure_inputs_dock_movable();
					apply_proportional_dock_size();
					reflow_input_grid(true);
				});
			};
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_SCENE_LIST_CHANGED:
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CHANGED:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() {
				rebuild_input_grid();
				refresh_transition_combo();
			};
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_STUDIO_MODE_ENABLED:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() {
				QTimer::singleShot(80, []() {
					install_center_transition_panel();
					update_card_states();
				});
			};
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_STUDIO_MODE_DISABLED:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() {
				if (g_center_transition_panel) {
					g_center_transition_panel->hide();
				}
				update_card_states();
			};
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_TRANSITION_CHANGED:
	case OBS_FRONTEND_EVENT_TRANSITION_LIST_CHANGED:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() { refresh_transition_combo(); };
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_PREVIEW_SCENE_CHANGED:
	case OBS_FRONTEND_EVENT_TRANSITION_DURATION_CHANGED:
		if (g_grid_content && !g_shutting_down) {
			QPointer<QWidget> target = g_grid_content;
			auto fn = []() { update_card_states(); };
			QMetaObject::invokeMethod(target, fn, Qt::QueuedConnection);
		}
		break;
	case OBS_FRONTEND_EVENT_SCENE_COLLECTION_CLEANUP:
		cleanup_overlays_and_ftb();
		clear_input_grid_immediately();
		break;
	case OBS_FRONTEND_EVENT_EXIT:
		g_shutting_down = true;
		vmix_title::cleanup_title_editor();
		cleanup_overlays_and_ftb();
		clear_input_grid_immediately();
		if (g_center_transition_panel) {
			delete g_center_transition_panel;
			g_center_transition_panel = nullptr;
		}
		g_transition_combo = nullptr;
		g_hidden_native_widgets.clear();
		g_grid_content = nullptr;
		g_grid_layout = nullptr;
		g_grid_scroll = nullptr;
		g_inputs_wrapper = nullptr;
		g_inputs_dock = nullptr;
		break;
	default:
		break;
	}
}

} // namespace

bool obs_module_load(void)
{
	obs_log(LOG_INFO, "plugin loaded successfully (version %s)", PLUGIN_VERSION);

	QSettings settings("MultimaxxProduction", "OBSvMixUI");
	g_size_mode = std::clamp(settings.value("card_size_mode", 1).toInt(), 0, 2);

	const QStringList saved_min = settings.value("minimized_scenes").toStringList();
	for (const QString &name : saved_min) {
		if (!name.isEmpty()) {
			g_minimized_scenes.insert(name.toUtf8().constData());
		}
	}

	const QStringList saved_order = settings.value("scene_order").toStringList();
	for (const QString &name : saved_order) {
		if (!name.isEmpty()) {
			g_custom_scene_order.push_back(name.toUtf8().constData());
		}
	}

	g_hotkeys.resize(HOTKEY_SPECS.size(), OBS_INVALID_HOTKEY_ID);
	for (size_t i = 0; i < HOTKEY_SPECS.size(); ++i) {
		void *user_data = reinterpret_cast<void *>(static_cast<intptr_t>(i));
		g_hotkeys[i] = obs_hotkey_register_frontend(HOTKEY_SPECS[i].id, HOTKEY_SPECS[i].label,
							    on_hotkey_triggered, user_data);
	}

	obs_frontend_add_save_callback(on_save_callback, nullptr);
	obs_frontend_add_dock_by_id("vmix_input_grid_dock", "vMix Inputs", create_input_grid_dock());
	obs_frontend_add_event_callback(on_frontend_event, nullptr);

	return true;
}

void obs_module_unload(void)
{
	obs_frontend_remove_event_callback(on_frontend_event, nullptr);
	obs_frontend_remove_save_callback(on_save_callback, nullptr);
	for (obs_hotkey_id id : g_hotkeys) {
		if (id != OBS_INVALID_HOTKEY_ID) {
			obs_hotkey_unregister(id);
		}
	}
	g_hotkeys.clear();
	cleanup_overlays_and_ftb();
	obs_log(LOG_INFO, "plugin unloaded");
}
