// ui_fm.hpp
// FlexMeet 客户端 UI 控件层（namespace ui，header-only）：
// 浅色（白底 + 蓝色主按钮）主题与通用控件，供 ClientApp.cpp / PageShow.inl 组合使用。
// 说明：本工程只开了 /source-charset:utf-8（没有 /execution-charset:utf-8），
//       所以所有中文字面量统一写成 (char*)u8"..."，保证运行时字节是 UTF-8，避免乱码。
#pragma once
#include <imgui.h>
#include <imgui_internal.h>

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstdarg>
#include <cstring>
#include <string>

namespace ui {

// ---------- 颜色 ----------
inline ImU32 U32(int r, int g, int b, int a = 255) {
	return IM_COL32(r, g, b, a);
}

// ---------- 主题：白底浅色 + 蓝色主按钮 ----------
inline void applyLightTheme(ImGuiStyle& style) {
	ImGui::StyleColorsLight(&style);
	ImVec4* c = style.Colors;

	c[ImGuiCol_WindowBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
	c[ImGuiCol_ChildBg] = ImVec4(0.97f, 0.98f, 0.99f, 1.00f);
	c[ImGuiCol_PopupBg] = ImVec4(1.00f, 1.00f, 1.00f, 0.98f);
	c[ImGuiCol_Border] = ImVec4(0.87f, 0.89f, 0.92f, 1.00f);
	c[ImGuiCol_MenuBarBg] = ImVec4(0.97f, 0.98f, 0.99f, 1.00f);

	c[ImGuiCol_Text] = ImVec4(0.13f, 0.16f, 0.21f, 1.00f);
	c[ImGuiCol_TextDisabled] = ImVec4(0.44f, 0.47f, 0.52f, 1.00f);

	c[ImGuiCol_FrameBg] = ImVec4(0.97f, 0.98f, 0.99f, 1.00f);
	c[ImGuiCol_FrameBgHovered] = ImVec4(0.95f, 0.97f, 1.00f, 1.00f);
	c[ImGuiCol_FrameBgActive] = ImVec4(0.90f, 0.94f, 1.00f, 1.00f);

	c[ImGuiCol_Button] = ImVec4(0.94f, 0.96f, 0.99f, 1.00f);
	c[ImGuiCol_ButtonHovered] = ImVec4(0.86f, 0.91f, 0.98f, 1.00f);
	c[ImGuiCol_ButtonActive] = ImVec4(0.76f, 0.84f, 0.96f, 1.00f);

	c[ImGuiCol_Header] = ImVec4(0.91f, 0.94f, 1.00f, 1.00f);
	c[ImGuiCol_HeaderHovered] = ImVec4(0.86f, 0.91f, 1.00f, 1.00f);
	c[ImGuiCol_HeaderActive] = ImVec4(0.80f, 0.87f, 1.00f, 1.00f);

	c[ImGuiCol_Separator] = ImVec4(0.90f, 0.92f, 0.94f, 1.00f);
	c[ImGuiCol_TitleBg] = ImVec4(0.98f, 0.98f, 0.99f, 1.00f);
	c[ImGuiCol_TitleBgActive] = ImVec4(0.98f, 0.98f, 0.99f, 1.00f);

	c[ImGuiCol_TableHeaderBg] = ImVec4(0.95f, 0.96f, 0.98f, 1.00f);
	c[ImGuiCol_TableRowBg] = ImVec4(1.00f, 1.00f, 1.00f, 1.00f);
	c[ImGuiCol_TableRowBgAlt] = ImVec4(0.98f, 0.98f, 0.99f, 1.00f);

	c[ImGuiCol_ScrollbarBg] = ImVec4(0.97f, 0.98f, 0.99f, 1.00f);
	c[ImGuiCol_ScrollbarGrab] = ImVec4(0.80f, 0.83f, 0.88f, 1.00f);
	c[ImGuiCol_ScrollbarGrabHovered] = ImVec4(0.70f, 0.74f, 0.80f, 1.00f);
	c[ImGuiCol_ScrollbarGrabActive] = ImVec4(0.60f, 0.65f, 0.72f, 1.00f);

	style.WindowRounding = 10.0f;
	style.ChildRounding = 10.0f;
	style.PopupRounding = 10.0f;
	style.FrameRounding = 8.0f;
	style.GrabRounding = 8.0f;
	style.ScrollbarRounding = 10.0f;

	style.WindowPadding = ImVec2(18, 16);
	style.FramePadding = ImVec2(12, 7);
	style.ItemSpacing = ImVec2(10, 10);
	style.ItemInnerSpacing = ImVec2(8, 6);
	style.WindowBorderSize = 1.0f;
	style.FrameBorderSize = 0.0f;
	style.ChildBorderSize = 1.0f;
	style.ScrollbarSize = 10.0f;
}

// ---------- 全屏背景窗口 ----------
inline void beginFullScreenWindow(const char* id, ImU32 bg_color) {
	ImGuiViewport* vp = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(vp->WorkPos);
	ImGui::SetNextWindowSize(vp->WorkSize);
	ImGui::SetNextWindowViewport(vp->ID);

	const ImGuiWindowFlags flags =
		ImGuiWindowFlags_NoDocking |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoBringToFrontOnFocus |
		ImGuiWindowFlags_NoNavFocus |
		ImGuiWindowFlags_NoScrollbar;

	ImGui::PushStyleColor(ImGuiCol_WindowBg, bg_color);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(0, 0));
	ImGui::Begin(id, nullptr, flags);
	ImGui::PopStyleVar(3);
}

inline void endFullScreenWindow() {
	ImGui::End();
	ImGui::PopStyleColor(); // WindowBg
}

// ---------- 居中卡片 ----------
// content_width > 0 时用一块不可见的 Dummy 把卡片宽度固定下来（高度仍然自适应内容）
inline void CardBegin(const char* id, float content_width = 0.0f) {
	ImGuiViewport* vp = ImGui::GetMainViewport();
	const ImVec2 center = ImVec2(
		vp->WorkPos.x + vp->WorkSize.x * 0.5f,
		vp->WorkPos.y + vp->WorkSize.y * 0.5f);

	ImGui::SetNextWindowPos(center, ImGuiCond_Always, ImVec2(0.5f, 0.5f));
	// 卡片高度限制：避免内容过高时卡片超出主窗口（多 viewport 下会多冒出一个平台窗口）
	ImGui::SetNextWindowSizeConstraints(ImVec2(0, 0), ImVec2(FLT_MAX, vp->WorkSize.y - 24.0f));

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
	ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.90f, 0.92f, 0.95f, 1));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 16.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(36, 30));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);

	ImGui::Begin(id, nullptr,
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoSavedSettings |
		ImGuiWindowFlags_AlwaysAutoResize);

	if (content_width > 0.0f) {
		ImGui::Dummy(ImVec2(content_width, 0.0f));
	}
}

inline void CardEnd() {
	ImGui::End();
	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(2);
}

// ---------- 按钮 ----------
inline bool PrimaryButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
	ImGui::PushStyleColor(ImGuiCol_Button, U32(37, 99, 235));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, U32(59, 130, 246));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, U32(29, 78, 216));
	ImGui::PushStyleColor(ImGuiCol_Text, U32(255, 255, 255));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
	bool r = ImGui::Button(label, size);
	ImGui::PopStyleVar();
	ImGui::PopStyleColor(4);
	return r;
}

inline bool OutlineButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
	ImGui::PushStyleColor(ImGuiCol_Button, U32(255, 255, 255));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, U32(239, 246, 255));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, U32(219, 234, 254));
	ImGui::PushStyleColor(ImGuiCol_Border, U32(37, 99, 235));
	ImGui::PushStyleColor(ImGuiCol_Text, U32(37, 99, 235));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_FrameBorderSize, 1.0f);
	bool r = ImGui::Button(label, size);
	ImGui::PopStyleVar(2);
	ImGui::PopStyleColor(5);
	return r;
}

inline bool GhostButton(const char* label, const ImVec2& size = ImVec2(0, 0)) {
	ImGui::PushStyleColor(ImGuiCol_Button, U32(255, 255, 255, 0));
	ImGui::PushStyleColor(ImGuiCol_ButtonHovered, U32(239, 246, 255, 255));
	ImGui::PushStyleColor(ImGuiCol_ButtonActive, U32(219, 234, 254, 255));
	ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 8.0f);
	bool r = ImGui::Button(label, size);
	ImGui::PopStyleVar();
	ImGui::PopStyleColor(3);
	return r;
}

// 两态切换按钮：active = true 蓝色实心，否则蓝边白底
inline bool ToggleButton(bool active, const char* label, const ImVec2& size = ImVec2(0, 0)) {
	return active ? PrimaryButton(label, size) : OutlineButton(label, size);
}

// ---------- 文字 ----------
inline void Title(const char* text) {
	ImGui::PushStyleColor(ImGuiCol_Text, U32(17, 24, 39));
	ImGui::TextUnformatted(text);
	ImGui::PopStyleColor();
	ImGui::Spacing();
	ImGui::Separator();
	ImGui::Spacing();
}

inline void TextMuted(const char* fmt, ...) {
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.44f, 0.47f, 0.52f, 1.0f));
	va_list args; va_start(args, fmt);
	ImGui::TextV(fmt, args);
	va_end(args);
	ImGui::PopStyleColor();
}

inline void TextError(const char* fmt, ...) {
	ImGui::PushStyleColor(ImGuiCol_Text, U32(220, 38, 38));
	va_list args; va_start(args, fmt);
	ImGui::TextV(fmt, args);
	va_end(args);
	ImGui::PopStyleColor();
}

inline void CenteredText(const char* text) {
	ImVec2 sz = ImGui::CalcTextSize(text);
	float avail = ImGui::GetContentRegionAvail().x;
	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - sz.x) * 0.5f);
	ImGui::TextUnformatted(text);
}

inline void CenterTextBig(const char* text, float scale) {
	ImVec2 sz = ImGui::CalcTextSize(text);
	float avail = ImGui::GetContentRegionAvail().x;
	ImGui::SetCursorPosX(ImGui::GetCursorPosX() + (avail - sz.x * scale) * 0.5f);
	ImFont* font = ImGui::GetFont();
	const float fs = ImGui::GetFontSize();
	ImDrawList* dl = ImGui::GetWindowDrawList();
	const ImVec2 p = ImGui::GetCursorScreenPos();
	dl->AddText(font, fs * scale, p, ImGui::GetColorU32(ImGuiCol_Text), text);
	ImGui::Dummy(ImVec2(sz.x * scale, sz.y * scale));
}

// ---------- 输入 ----------
inline bool LabeledInput(const char* label, char* buf, size_t size,
	ImGuiInputTextFlags flags = 0, bool password = false) {
	ui::TextMuted("%s", label);
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::PushID(label);
	bool r = ImGui::InputText(password ? "##pw" : "##v", buf, size,
		flags | (password ? ImGuiInputTextFlags_Password : 0));
	ImGui::PopID();
	return r;
}

// 数字输入：空值显示空白（不显示占位符），非法输入回到“空白”状态
inline bool LabeledNumInput(const char* label, uint32_t& v, uint32_t empty_value, uint32_t max_value,
	char* buf, size_t buf_size, bool& editing) {
	if (!editing) {
		if (v == empty_value) buf[0] = '\0';
		else std::snprintf(buf, buf_size, "%u", v);
	}
	ui::TextMuted("%s", label);
	ImGui::SetNextItemWidth(-FLT_MIN);
	ImGui::PushID(label);
	bool r = false;
	if (ImGui::InputText("##v", buf, buf_size, ImGuiInputTextFlags_CharsDecimal)) {
		char* end = nullptr;
		const unsigned long parsed = std::strtoul(buf, &end, 10);
		if (end != buf && *end == '\0' && parsed <= max_value) {
			v = static_cast<uint32_t>(parsed);
			r = true;
		}
		else {
			v = empty_value;   // 清空/非法输入 → 回到“空白”状态
		}
	}
	if (ImGui::IsItemDeactivated()) editing = false;
	else if (ImGui::IsItemActive()) editing = true;
	ImGui::PopID();
	return r;
}

// ---------- 顶部会议工具栏 ----------
struct ToolbarItem {
	const char* label;      // 按钮文字
	bool active = false;    // 蓝色高亮（当前开启）
	bool danger = false;    // 红色（结束/退出会议）
	bool disabled = false;  // 灰色不可点（当前身份无权限）
};

// 渲染贴合窗口顶部的白色工具栏：左侧状态文字（可选中复制），右侧一排按钮。
// 返回被点击按钮的索引（-1 = 未点击）。
inline int TopToolbar(const char* status_left, const ToolbarItem* items, int count, float height) {
	ImGuiViewport* vp = ImGui::GetMainViewport();
	ImGui::SetNextWindowPos(vp->WorkPos);
	ImGui::SetNextWindowSize(ImVec2(vp->WorkSize.x, height));
	ImGui::SetNextWindowViewport(vp->ID);

	ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1, 1, 1, 1));
	ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.90f, 0.92f, 0.95f, 1));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
	ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(18, 0));
	ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);

	ImGui::Begin("##TopToolbar", nullptr,
		ImGuiWindowFlags_NoDocking |
		ImGuiWindowFlags_NoTitleBar |
		ImGuiWindowFlags_NoCollapse |
		ImGuiWindowFlags_NoResize |
		ImGuiWindowFlags_NoMove |
		ImGuiWindowFlags_NoScrollbar |
		ImGuiWindowFlags_NoScrollWithMouse |
		ImGuiWindowFlags_NoBringToFrontOnFocus |
		ImGuiWindowFlags_NoSavedSettings);

	int clicked = -1;
	const float win_h = ImGui::GetWindowHeight();

	// 按钮宽度随文字长度自适应
	float btn_ws[16];
	float total_w = 0.0f;
	const int n = count < 16 ? count : 16;
	for (int i = 0; i < n; ++i) {
		const float tw = ImGui::CalcTextSize(items[i].label).x;
		btn_ws[i] = tw + 34.0f < 76.0f ? 76.0f : tw + 34.0f;
		total_w += btn_ws[i];
	}
	total_w += 10.0f * (n - 1);

	const float btn_h = win_h - 20.0f;
	const float y0 = (win_h - btn_h) * 0.5f;
	float x = ImGui::GetWindowWidth() - total_w - 18.0f;
	const float btn_x0 = x;   // 按钮区左边界，标题文字不得越界，避免和“隐藏”按钮重叠

	for (int i = 0; i < n; ++i) {
		ImGui::SetCursorPos(ImVec2(x, y0));
		ImGui::PushID(i);

		const ImVec2 p = ImGui::GetCursorScreenPos();
		ImGui::InvisibleButton("##tb", ImVec2(btn_ws[i], btn_h), ImGuiButtonFlags_None);
		const bool disabled = items[i].disabled;
		const bool hovered = !disabled && ImGui::IsItemHovered();
		const bool pressed = !disabled && ImGui::IsItemClicked();

		ImDrawList* dl = ImGui::GetWindowDrawList();
		const ImVec2 b1 = ImVec2(p.x + btn_ws[i], p.y + btn_h);
		if (items[i].danger) {
			dl->AddRectFilled(p, b1, hovered ? U32(255, 120, 120) : U32(239, 68, 68), 8.0f);
		}
		else if (items[i].active) {
			dl->AddRectFilled(p, b1, hovered ? U32(59, 130, 246) : U32(37, 99, 235), 8.0f);
		}
		else if (hovered) {
			dl->AddRectFilled(p, b1, U32(239, 246, 255), 8.0f);
		}

		const ImVec2 tsz = ImGui::CalcTextSize(items[i].label);
		const ImU32 col = disabled
			? U32(170, 176, 188)
			: ((items[i].danger || items[i].active) ? U32(255, 255, 255) : U32(60, 66, 82));
		dl->AddText(ImVec2(p.x + (btn_ws[i] - tsz.x) * 0.5f, p.y + (btn_h - tsz.y) * 0.5f),
			col, items[i].label);

		if (pressed) clicked = i;
		ImGui::PopID();
		x += btn_ws[i] + 10.0f;
	}

	// 左侧状态：只读输入框实现，可点击全选后 Ctrl+C 复制房间号
	if (status_left && status_left[0]) {
		const float fh = ImGui::GetFrameHeight();
		ImGui::SetCursorPos(ImVec2(18, (win_h - fh) * 0.5f));
		char sbuf[256];
		std::snprintf(sbuf, sizeof(sbuf), "%s", status_left);
		ImGui::PushStyleColor(ImGuiCol_FrameBg, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4(0.90f, 0.93f, 1.0f, 0.5f));
		ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0, 0, 0, 0));
		ImGui::PushStyleColor(ImGuiCol_Text, U32(60, 66, 82));
		ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 6.0f);
		float status_w = ImGui::CalcTextSize(status_left).x + 18.0f;
		const float status_max_w = btn_x0 - 18.0f - 12.0f;
		if (status_max_w > 40.0f && status_w > status_max_w) status_w = status_max_w;
		ImGui::SetNextItemWidth(status_w);
		ImGui::InputText("##toolbar_status", sbuf, sizeof(sbuf),
			ImGuiInputTextFlags_ReadOnly | ImGuiInputTextFlags_AutoSelectAll);
		ImGui::PopStyleVar();
		ImGui::PopStyleColor(4);
	}

	ImGui::End();
	ImGui::PopStyleVar(3);
	ImGui::PopStyleColor(2);
	return clicked;
}

// ---------- 单块画面绘制（contain 居中，可选上下翻转） ----------
// 在给定矩形区域内按 src_w:src_h 的比例居中绘制纹理，不拉伸变形。
inline void DrawTextureContain(ImTextureID tex, const ImVec2& rect_pos, const ImVec2& rect_size,
	float src_w, float src_h, bool flip_y = false) {
	if (!tex) return;
	if (!(rect_size.x > 1.0f && rect_size.y > 1.0f)) return;
	const float img_w_y = (src_w > 0.0f && src_h > 0.0f) ? (src_w / src_h) : (16.0f / 9.0f);
	const float rect_w_y = rect_size.x / rect_size.y;
	ImVec2 show;
	float offx{}, offy{};
	if (img_w_y > rect_w_y) {
		offx = 0.0f;
		show.x = rect_size.x;
		show.y = show.x / img_w_y;
		offy = (rect_size.y - show.y) * 0.5f;
	}
	else {
		offy = 0.0f;
		show.y = rect_size.y;
		show.x = show.y * img_w_y;
		offx = (rect_size.x - show.x) * 0.5f;
	}
	ImGui::SetCursorScreenPos(ImVec2(rect_pos.x + offx, rect_pos.y + offy));
	ImGui::Image(tex, show,
		flip_y ? ImVec2(0, 1) : ImVec2(0, 0),
		flip_y ? ImVec2(1, 0) : ImVec2(1, 1));
}

// ---------- 深色画布（等待画面） ----------
inline void WaitingCanvas(const char* hint, const ImVec2& size = ImVec2(0, 0)) {
	ImGui::PushStyleColor(ImGuiCol_ChildBg, ImVec4(0.10f, 0.10f, 0.12f, 1.0f));
	ImGui::PushStyleVar(ImGuiStyleVar_ChildRounding, 0.0f);
	ImGui::BeginChild("##canvas", size, true, ImGuiWindowFlags_NoScrollbar);

	const ImVec2 avail = ImGui::GetContentRegionAvail();
	const ImVec2 tsz = ImGui::CalcTextSize(hint);
	ImGui::SetCursorPos(ImVec2((avail.x - tsz.x) * 0.5f, (avail.y - tsz.y) * 0.5f));
	ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.55f, 0.58f, 0.62f, 1.0f));
	ImGui::TextUnformatted(hint);
	ImGui::PopStyleColor();

	ImGui::EndChild();
	ImGui::PopStyleVar();
	ImGui::PopStyleColor();
}

} // namespace ui
