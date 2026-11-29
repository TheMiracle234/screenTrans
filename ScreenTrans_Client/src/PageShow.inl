#include <ClientApp.hpp>
#include <imgui_ex.hpp>
#include <filesystem>
#include <wins/wc_u8.hpp>
#include <format>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>


namespace fs = std::filesystem;

template <class T, class... Args>
void resize_emplace(std::vector<T>& v, std::size_t n, Args&&... args) {
	const std::size_t old = v.size();
	if (n <= old) {
		v.erase(v.begin() + n, v.end());   // ✅ 只析构，不需要默认构造
		return;
	}
	v.reserve(n);
	for (std::size_t i = old; i < n; ++i) {
		v.emplace_back(std::forward<Args>(args)...);
	}
}

// 从 [0, targetSplitPos) 范围内，从 targetSplitPos 往回找第一个 '\n'
// 找到：savedPart = s[0..pos+1]，返回 s[pos+1..end]
// 找不到换行：直接返回整个字符串，savedPart 为空（不分割）
[[nodiscard]]
static std::string_view split_at_newline_near(std::string_view s, size_t targetSplitPos, std::string& savedPart) noexcept
{
	savedPart.clear();
	if (s.empty()) return s;

	// 防止越界
	targetSplitPos = std::min(targetSplitPos, s.size());
	if (targetSplitPos == 0) return s;

	const char* const begin = s.data();
	const char* const p = begin + targetSplitPos;

	// 反向查找 '\n'：从 p-1 往 begin 扫
	const char* found = nullptr;
	for (const char* it = p - 1; it >= begin; --it)
	{
		if (*it == '\n')
		{
			found = it;
			break;
		}
	}

	if (!found)
	{
		// 这段里没有换行，不切割
		return s;
	}

	const size_t splitIdx = found - begin + 1; // 包含这个 \n
	savedPart.assign(begin, splitIdx);
	return s.substr(splitIdx);
}


struct loadPluginRes {
	bool on;
	bool changed;
};

// 一块待绘制画面（共享屏幕 / 摄像头）
struct fmTile {
	ImTextureID tex{};
	float ow{};
	float oh{};
	user::id_t id{};
	std::string name{};
	bool is_camera{ false };
};

// 画面小窗的内边距（和聊天窗口那套白底卡片一致）
static inline float fmTilePadX() { return 14.0f; }
static inline float fmTilePadY() { return 12.0f; }

// 给定窗口宽度，算出保持画面比例需要的窗口高度：
// 窗口高 = 标题栏 + 上下内边距 + (宽 - 左右内边距)/画面比例
static inline float fmTileSizeForWidth(float w, float ar) {
	if (w > 1.0f && ar > 0.0f) {
		return (w - 2.0f * fmTilePadX()) / ar + ImGui::GetFrameHeight() + 2.0f * fmTilePadY();
	}
	return w;
}

// 窗口尺寸约束：宽高比保持不变（UserData 指向该窗口的宽高比）
static void fmAspectConstraint(ImGuiSizeCallbackData* data) {
	const float ar = (data->UserData && *static_cast<const float*>(data->UserData) > 0.0f)
		? *static_cast<const float*>(data->UserData)
		: (4.0f / 3.0f);
	float w = data->DesiredSize.x;
	const float dx = data->DesiredSize.x - data->CurrentSize.x;
	const float dy = data->DesiredSize.y - data->CurrentSize.y;
	if (std::abs(dy) > std::abs(dx)) {
		// 纵向拖动主导：由高度反推宽度
		w = (data->DesiredSize.y - ImGui::GetFrameHeight() - 2.0f * fmTilePadY()) * ar + 2.0f * fmTilePadX();
	}
	w = ImMax(w, 120.0f);
	data->DesiredSize.x = w;
	data->DesiredSize.y = fmTileSizeForWidth(w, ar);
}

// 一个窗口的落位
struct fmSnapSlot {
	ImVec2 pos{};
	ImVec2 size{};
};

static inline loadPluginRes loadPlugin(const char* plug_type_dir, std::string& plug_dir, ClientApp* app, bool on, void (ClientApp::*load)(), void (ClientApp::* download)()) {
	const bool on0 = on;
	bool on1 = on0;
	loadPluginRes res;
	if (!on0) {
		ui::TextMuted("%s", (char*)u8"插件目录");
		ImGui::SetNextItemWidth(-FLT_MIN);
		const char* preview = plug_dir.empty()
			? (char*)u8"点击选择插件文件夹"
			: plug_dir.c_str();
		if (ImGui::BeginCombo("##plug_dir_select", preview, ImGuiComboFlags_None)) {
			for (const auto& entry : fs::directory_iterator(plug_type_dir)) {
				const std::string dir = entry.path().generic_string();
				if (ImGui::Selectable(dir.c_str())) {
					plug_dir = dir;
					break;
				}
			}
			ImGui::EndCombo();
		}
	}
	else {
		ui::TextMuted("%s", (char*)u8"插件目录");
		ImGui::TextUnformatted(plug_dir.empty() ? (char*)u8"（已启用）" : plug_dir.c_str());
	}
	if (!plug_dir.empty()) {
		ImGui::Checkbox((char*)u8"启用该插件", &on1);
	}
	//if (ImGui::BeginCombo("plugins", plug_dir.c_str())) {
	//	if (!on0) {
	//		std::string dir;
	//		for (const auto& entry : fs::directory_iterator(plug_type_dir)) {
	//			dir = entry.path().generic_string().c_str();
	//			if (ImGui::Selectable(dir.c_str())) {
	//				plug_dir = std::move(dir);
	//				break;
	//			}
	//		}
	//	}
	//	ImGui::EndCombo();
	//}
	if (!plug_dir.empty()) {
		ImGui::Checkbox("load", &on1);
	}
	if (on0 != on1) {
		res.changed = true;
		if (on1) {
			(*app.*load)();
		}
		else {
			(*app.*download)();
		}
	}
	else {
		res.changed = false;
	}
	res.on = on1;
	return res;
}

inline ClientApp::Page ClientApp::Show() {
	initBeforeShow();

	//constexpr size_t thread_count = 10;

	DEFER{ [this]() {
		//client.Close();
		//client_audio.Close();
		//for (size_t i = 0;i < thread_count;++i) {
			//p_show.wait_threads.acquire();
		//}
		restoreAfterShow();
	} };

	bool windowClosed = false;
	{

		std::jthread threads[] = {
			std::jthread{ &ClientApp::audioMix, this },
			std::jthread{ &ClientApp::Send, this },
			std::jthread{ &ClientApp::Receive, this },
			std::jthread{ &ClientApp::audioSend, this },
			std::jthread{ &ClientApp::audioRecv, this },
			std::jthread{ &ClientApp::ScreenCaptureEncode, this },
			std::jthread{ &ClientApp::ScreenDecode, this },
			std::jthread{ &ClientApp::CameraCaptureThread, this },
			std::jthread{ &ClientApp::CameraCaptureEncode, this },
			std::jthread{ &ClientApp::CameraDecode, this },
		};

		//static_assert(thread_count == sizeof(threads) / sizeof(std::jthread));

		ui.video.encode.wait_wh.acquire();
		const int sc_width{ ui.video.encode.width };
		const int sc_height{ ui.video.encode.height };

		ui.camera.encode.wait_wh.acquire();
		const int cam_width{ ui.camera.encode.width };
		const int cam_height{ ui.camera.encode.height };

		//assert(thread_count == threads.size());

		glfwSetWindowTitle(window->m_get, ("client: " + logger.name).c_str());

		struct imgStruct {
			float pos[3];
			float texCoords[2];
		};

		std::vector<gl::Texture2D> imgs;
		////gl::Texture2D img(1, 1, { 0x33,0x33,0x33,0xFF }, gl::GpuTextureFmt::RGBA8, gl::TextureFmt::BGRA, 4);
		std::vector<gl::Texture2D> camTextures;
		////gl::Texture2D camTexture(1, 1, { 0,0,0,0 }, gl::GpuTextureFmt::RGBA8, gl::TextureFmt::BGRA, 4);
		//std::vector<uint8_t> camPixelBuffer;
		//ST::DecodedFrame cam_frame;

		std::unique_ptr<std::jthread> threadVideoRecord;
		std::unique_ptr<std::jthread> threadTranslate;

#if USE_IMGUI
		bool save_words_message{};
		std::string words_message_tobesaved;
#endif

		boost::float64_t d_time = 0;
		float fps = 0;
		bool show_chat = false;
		bool show_members = false;
		bool show_settings = false;   // 每次进会议默认全关，不沿用上次
		bool show_host = false;
		bool hide_toolbar = false;   // 会议页“隐藏”按钮：把顶部那一行工具栏收起来
		bool at_bottom = true;
		bool focus_chat = false;
		int max_history_bytes = 2048;

		// 本帧收集到的画面
		std::vector<fmTile> screen_tiles;
		std::vector<fmTile> camera_tiles;
		// 每个画面小窗口各自的宽高比（供 SetNextWindowSizeConstraints 回调读取，必须逐窗独立）
		std::vector<float> ar_store;
		// 本帧点了关闭的画面（成员）
		std::vector<user::id_t> tile_close_ids;
		struct Mid {
			char words_msg_buf[sizeof(ui.send.words_msg.buf)]{};
			char name_buf[2 * sizeof(p1.name)]{};
			char rename[sizeof(p1.name)]{};
			uint32_t room_passwd{ Room::invalid_passwd };
			std::string summary_model{};
		} mid;
		//std::shared_ptr<ST::DecodedFrame> decodedFrame;


		auto last_time = std::chrono::steady_clock::now();
		auto renderDealing = [&]() {
			const auto target_interval = std::chrono::duration_cast<std::chrono::steady_clock::duration>(
				std::chrono::duration<boost::float64_t>(1.0 / get(ui.video.fps))
			);
			auto next_frame = last_time + target_interval;
			std::this_thread::sleep_until(next_frame);
			last_time = next_frame;

#if USE_IMGUI
			// Start the Dear ImGui frame
			ImGui_ImplOpenGL3_NewFrame();
			ImGui_ImplGlfw_NewFrame();
			ImGui::NewFrame();
#endif

			glClearColor(0.1f, 0.1f, 0.1f, 0.1f);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			//shader.use();
			//vaoImg.bind();
			//gl::draw(eboImg, gl::DrawMode::TRIANGLES);

			DEFER{
				[this]() {window->swapBuffers();}
			};

#if USE_IMGUI
                const ImGuiViewport* const vp = ImGui::GetMainViewport();
                const float toolbar_h = 64.0f;
                const bool am_host = isHost<true>();
                // 隐藏工具栏后画面区占满整个窗口
                const float top_h = hide_toolbar ? 0.0f : toolbar_h;

                // ==================== 顶部工具栏 ====================
                char status_text[512]{};
                {
                    std::lock_guard lk(logger.mtx_name);
                    std::snprintf(status_text, sizeof(status_text), (char*)u8"房间 %u · %s",
                        (unsigned)(logger.room_id), logger.name.c_str());
                }
                const bool camera_on = get(ui.send.share_camera);
                const bool audio_on = get(ui.send.share_audio);
                const bool video_on = get(ui.send.share_video);
                // 主持人开了“保持全员静音”时，成员本端的音频按钮变灰不可点（is_muted_keep 由收到的 faudio 标志更新）
                const bool audio_locked = !am_host && get(ui.room_user.is_muted_keep);

                ui::ToolbarItem toolbar_items[9] = {
                    // 最左是“隐藏”，在聊天左边
                    { (char*)u8"隐藏",     false,                        false },
                    { (char*)u8"聊天",     show_chat,                    false },
                    { (char*)u8"成员",     show_members,                 false },
                    { (char*)u8"摄像头",   camera_on,                    false },
                    { (char*)u8"音频",     audio_on,                     false, audio_locked },
                    { (char*)u8"共享屏幕", video_on,                     false },
                    { (char*)u8"设置",     show_settings,                false },
                    { (char*)u8"权限",     show_host && am_host,          false, !am_host },
                    // 主持人看到“结束会议”，普通成员看到“离开会议”（同一个退出动作）
                    { am_host ? (char*)u8"结束会议" : (char*)u8"离开会议", false, true },
                };
                // 原版逻辑：Esc 键开关“设置”窗口
                if (ImGui::IsKeyPressed(ImGuiKey_Escape)) { show_settings = !show_settings; }

                if (!hide_toolbar) {
                    const int clicked = ui::TopToolbar(status_text, toolbar_items, 9, toolbar_h);                    if (clicked == 0)      { hide_toolbar = true; }
                    else if (clicked == 1) { show_chat = !show_chat; if (show_chat) { focus_chat = true; } }
                    else if (clicked == 2) { show_members = !show_members; }
                    else if (clicked == 3) { set(ui.send.share_camera, !camera_on); }
                    else if (clicked == 4) { set(ui.send.share_audio, !audio_on); }
                    else if (clicked == 5) { set(ui.send.share_video, !video_on); }
                    else if (clicked == 6) { show_settings = !show_settings; }
                    else if (clicked == 7) { if (am_host) { show_host = !show_host; } }
                    else if (clicked == 8) { p_show.setEnd(true, ShowPara::End::Return); }
                }

                // ==================== 收集画面（纹理更新 + 网格数据） ====================
                screen_tiles.clear();
                camera_tiles.clear();
                {
                    std::lock_guard lock{ ui.room_user.mtx_chosen_users };
                    ::resize_emplace(camTextures, ui.room_user.chosen_users.size(), 1, 1,
                        std::vector<uint8_t>{ 0,0,0,0 }, gl::GpuTextureFmt::RGBA8, gl::TextureFmt::BGRA, 4);
                    ::resize_emplace(imgs, ui.room_user.chosen_users.size(), 1, 1,
                        std::vector<uint8_t>{ 0x33,0x33,0x33,0xFF }, gl::GpuTextureFmt::RGBA8, gl::TextureFmt::BGRA, 4);

                    size_t i = 0;
                    for (const auto& chosen_user : ui.room_user.chosen_users) {
                        const user::id_t target_id = chosen_user.first;
                        auto& camTexture = camTextures[i];
                        auto& img = imgs[i];

                        // ---- 摄像头帧 ----
                        auto& total_camera_frames = chosen_user.second->total_camera_frames;
                        auto& cam_frame = chosen_user.second->cam_frame;
                        const auto rv_cam_orig_w = get(chosen_user.second->rv_cam_orig_w);
                        const auto rv_cam_orig_h = get(chosen_user.second->rv_cam_orig_h);
                        if (!total_camera_frames.empty()) { total_camera_frames.pop(cam_frame); }
                        {
                            const int cam_w = cam_frame.width;
                            const int cam_h = cam_frame.height;
                            if (cam_w > 0 && cam_h > 0 && cam_frame.rgba.size() == (size_t)cam_w * cam_h * 4) {
                                camTexture.bindTo(0);
                                camTexture.resize(nullptr, cam_w, cam_h, 4);
                                camTexture.resetData(cam_frame.rgba, 4);
                            }
                        }

                        // ---- 共享屏幕帧 ----
                        auto& total_video_frames_v1 = chosen_user.second->total_video_frames_v1;
                        auto& decodedFrame = chosen_user.second->decodedFrame;
                        const auto rv_sc_orig_w = get(chosen_user.second->rv_sc_orig_w);
                        const auto rv_sc_orig_h = get(chosen_user.second->rv_sc_orig_h);
                        if (!total_video_frames_v1.empty()) { total_video_frames_v1.pop(decodedFrame); }

                        // ---- 该成员的状态与名字 ----
                        std::string name{};
                        bool share_camera{};
                        bool share_video{};
                        {
                            std::lock_guard ulk(mtx_users);
                            auto it = users.find(target_id);
                            if (it != users.end()) {
                                name = it->second.name;
                                share_camera = get(it->second.share_camera);
                                share_video = get(it->second.share_video);
                            }
                        }

                        if (decodedFrame && decodedFrame->width > 0 && decodedFrame->height > 0 &&
                            decodedFrame->rgba.size() == (size_t)decodedFrame->width * decodedFrame->height * 4) {
                            img.bindTo(0);
                            if (share_video) {
                                img.resize(nullptr, decodedFrame->width, decodedFrame->height, 4);
                                img.resetData(decodedFrame->rgba, 4);
                            }
                            else {
                                img.resize(nullptr, 1, 1, 4);
                                img.resetData({ 0,0,0,0 }, 4);
                            }
                        }

                        if (share_video) {
                            fmTile tile{};
                            tile.tex = img.id();
                            tile.ow = static_cast<float>(rv_sc_orig_w);
                            tile.oh = static_cast<float>(rv_sc_orig_h);
                            tile.name = name;
                            tile.id = target_id;
                            tile.is_camera = false;
                            screen_tiles.push_back(std::move(tile));
                        }
                        if (share_camera) {
                            fmTile tile{};
                            tile.tex = camTexture.id();
                            tile.ow = static_cast<float>(rv_cam_orig_w);
                            tile.oh = static_cast<float>(rv_cam_orig_h);
                            tile.name = name;
                            tile.id = target_id;
                            tile.is_camera = true;
                            camera_tiles.push_back(std::move(tile));
                        }

                        ++i;
                    }
                }

                // ==================== 会议画面区====================
                std::vector<const fmTile*> view_tiles;
                view_tiles.reserve(screen_tiles.size() + camera_tiles.size());
                for (const auto& t : screen_tiles) { view_tiles.push_back(&t); }
                for (const auto& t : camera_tiles) { view_tiles.push_back(&t); }

                const ImVec2 area_pos(vp->WorkPos.x, vp->WorkPos.y + top_h);
                const ImVec2 area_size(vp->WorkSize.x, vp->WorkSize.y - top_h);
                ImDrawList* const stage_dl = ImGui::GetBackgroundDrawList();
                stage_dl->AddRectFilled(area_pos, ImVec2(area_pos.x + area_size.x, area_pos.y + area_size.y),
                    IM_COL32(20, 20, 26, 255));

                // 工具栏已隐藏时，画面区顶部中间放一句灰色“恢复显示”，点一下就把工具栏叫回来
                if (hide_toolbar && stage_dl) {
                    const char* const bar_tip = (char*)u8"恢复显示";
                    const ImVec2 tip_size = ImGui::CalcTextSize(bar_tip);
                    const ImVec2 tip_pos(area_pos.x + (area_size.x - tip_size.x) * 0.5f, area_pos.y + 14.0f);
                    const bool tip_hot = ImGui::IsMouseHoveringRect(
                        ImVec2(tip_pos.x - 10.0f, tip_pos.y - 6.0f),
                        ImVec2(tip_pos.x + tip_size.x + 10.0f, tip_pos.y + tip_size.y + 6.0f), false);
                    if (tip_hot) { ImGui::SetHoveredID(ImGui::GetID("##restore_toolbar_tip")); }
                    stage_dl->AddText(tip_pos, tip_hot ? IM_COL32(225, 230, 240, 255) : IM_COL32(150, 155, 168, 255), bar_tip);
                    if (tip_hot && ImGui::IsMouseClicked(0)) { hide_toolbar = false; }
                }

                if (view_tiles.empty()) {
                    const char* const hint = (char*)u8"暂无画面：打开摄像头，或在「成员」里勾选要观看的人";
                    if (stage_dl) {
                        const ImVec2 hint_size = ImGui::CalcTextSize(hint);
                        stage_dl->AddText(
                            ImVec2(area_pos.x + (area_size.x - hint_size.x) * 0.5f,
                                area_pos.y + (area_size.y - hint_size.y) * 0.5f),
                            IM_COL32(160, 165, 175, 255), hint);
                    }
                }
                else {
                    ar_store.resize(view_tiles.size());
                    for (size_t idx = 0; idx < view_tiles.size(); ++idx) {
                        const fmTile& tile = *view_tiles[idx];
                        const float fallback_ar = tile.is_camera ? (4.0f / 3.0f) : (16.0f / 9.0f);
                        const float ar = (tile.ow > 0.0f && tile.oh > 0.0f) ? (tile.ow / tile.oh) : fallback_ar;
                        ar_store[idx] = ar;
                        const uint64_t tile_key = static_cast<uint64_t>(tile.id) * 2u + (tile.is_camera ? 1u : 0u);

                        // ---- 九宫格停靠：整个黑区分成 3×3 格；窗口填满格子 ----
                        const float cell_gap = 10.0f;
                        const float cell_scale = 1.0f;   // 窗口填满格子：九个格子正好铺满整个黑色背景
                        const float cell_w = (area_size.x - cell_gap * 4.0f) / 3.0f;
                        const float cell_h = (area_size.y - cell_gap * 4.0f) / 3.0f;
                        auto fm_cell_rect = [&](int gc, int gr, ImVec2& out_pos, ImVec2& out_size) {
                            gc = std::clamp(gc, 0, 2);
                            gr = std::clamp(gr, 0, 2);
                            const ImVec2 cell_pos(area_pos.x + cell_gap + gc * (cell_w + cell_gap),
                                area_pos.y + cell_gap + gr * (cell_h + cell_gap));
                            out_size = ImVec2(cell_w * cell_scale, cell_h * cell_scale);
                            out_pos = ImVec2(cell_pos.x + (cell_w - out_size.x) * 0.5f,
                                cell_pos.y + (cell_h - out_size.y) * 0.5f);
                        };
                        ImVec2 def_pos{}, def_size{};
                        fm_cell_rect(static_cast<int>(idx) % 3, static_cast<int>(idx) / 3, def_pos, def_size);

                        const std::string title = tile.name
                            + (tile.is_camera ? (char*)u8" 的摄像头###cam" : (char*)u8" 的屏幕###screen")
                            + std::to_string((unsigned long long)tile.id);

                        ImGui::SetNextWindowSize(def_size, ImGuiCond_FirstUseEver);
                        ImGui::SetNextWindowPos(def_pos, ImGuiCond_FirstUseEver);

                        // 与聊天窗口同一套样式：白底、细描边、圆角 12、同样的内边距
                        ImGui::PushStyleColor(ImGuiCol_WindowBg, ImVec4(1.0f, 1.0f, 1.0f, 0.96f));
                        ImGui::PushStyleColor(ImGuiCol_Border, ImVec4(0.88f, 0.93f, 0.96f, 1.0f));
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 12.0f);
                        ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2(fmTilePadX(), fmTilePadY()));
                        ImGui::Begin(title.c_str(), nullptr,
                            ImGuiWindowFlags_NoScrollbar | ImGuiWindowFlags_NoScrollWithMouse | ImGuiWindowFlags_NoCollapse);
                        ImGuiWindow* const cur = ImGui::GetCurrentWindow();
                        ImDrawList* const wdl = ImGui::GetWindowDrawList();

                        // ---- 标题栏双击：全屏（铺满整个黑色画面区）↔ 还原 ----
                        struct FmTileView { bool full = false; ImVec2 old_pos{}; ImVec2 old_size{}; };
                        static std::unordered_map<uint64_t, FmTileView> fm_tile_views;
                        FmTileView& tv = fm_tile_views[tile_key];
                        {
                            const float tb_h = ImGui::GetFontSize() + ImGui::GetStyle().FramePadding.y * 2.0f;
                            const ImVec2 mp0 = ImGui::GetIO().MousePos;
                            const bool on_title = mp0.x >= cur->Pos.x && mp0.x <= cur->Pos.x + cur->Size.x &&
                                mp0.y >= cur->Pos.y && mp0.y <= cur->Pos.y + tb_h;
                            if (on_title && !ImGui::IsMouseDragging(ImGuiMouseButton_Left) &&
                                ImGui::IsMouseDoubleClicked(ImGuiMouseButton_Left)) {
                                if (!tv.full) {
                                    tv.old_pos = cur->Pos;
                                    tv.old_size = cur->Size;
                                    tv.full = true;
                                    ImGui::SetWindowPos(cur, area_pos);
                                    ImGui::SetWindowSize(cur, area_size);
                                }
                                else {
                                    tv.full = false;
                                    ImGui::SetWindowPos(cur, tv.old_pos);
                                    ImGui::SetWindowSize(cur, tv.old_size);
                                }
                            }
                        }

                        // ---- 九宫格吸附：只在黑色画面区里面吸附（拖到黑区外则自由摆放、不吸附）----
                        {
                            static ImGuiWindow* fm_drag_win = nullptr;
                            const ImVec2 mp0 = ImGui::GetIO().MousePos;
                            const bool in_area = mp0.x >= area_pos.x && mp0.x <= area_pos.x + area_size.x &&
                                mp0.y >= area_pos.y && mp0.y <= area_pos.y + area_size.y;
                            const int gc_t = std::clamp(static_cast<int>(std::floor((mp0.x - area_pos.x - cell_gap) / (cell_w + cell_gap))), 0, 2);
                            const int gr_t = std::clamp(static_cast<int>(std::floor((mp0.y - area_pos.y - cell_gap) / (cell_h + cell_gap))), 0, 2);
                            ImVec2 tg_pos{}, tg_size{};
                            fm_cell_rect(gc_t, gr_t, tg_pos, tg_size);

                            if (GImGui->MovingWindow == cur) {
                                fm_drag_win = cur;   // 正在拖这个窗口
                                if (in_area) {
                                    stage_dl->AddRectFilled(tg_pos, ImVec2(tg_pos.x + tg_size.x, tg_pos.y + tg_size.y),
                                        IM_COL32(59, 130, 246, 45), 8.0f);
                                    stage_dl->AddRect(tg_pos, ImVec2(tg_pos.x + tg_size.x, tg_pos.y + tg_size.y),
                                        IM_COL32(59, 130, 246, 170), 8.0f, 0, 2.0f);
                                }
                            }
                            else if (fm_drag_win == cur && !ImGui::IsMouseDown(ImGuiMouseButton_Left)) {
                                fm_drag_win = nullptr;   // 刚松手
                                if (in_area) {
                                    // 松手在黑色画面区里：整窗填满目标格
                                    ImGui::SetWindowPos(cur, tg_pos);
                                    ImGui::SetWindowSize(cur, tg_size);
                                    tv.full = false;
                                }
                                // 松手在黑区外：原样留在那里，不吸附
                            }
                        }

                        // ---- 画面本体：直接用 drawlist 画在内容区（不产生 item，窗口尺寸不会被内容反推着抖） ----
                        {
                            const ImVec2 cpos = ImGui::GetCursorScreenPos();
                            const ImVec2 csize = ImGui::GetContentRegionAvail();
                            if (csize.x > 1.0f && csize.y > 1.0f) {
                                const float img_ar = (tile.ow > 0.0f && tile.oh > 0.0f) ? (tile.ow / tile.oh) : ar;
                                float dw = csize.x;
                                float dh = dw / img_ar;
                                if (dh > csize.y) {
                                    dh = csize.y;
                                    dw = dh * img_ar;
                                }
                                const ImVec2 p0(cpos.x + (csize.x - dw) * 0.5f, cpos.y + (csize.y - dh) * 0.5f);
                                const ImVec2 p1(p0.x + dw, p0.y + dh);
                                const ImVec2 uv0 = tile.is_camera ? ImVec2(0.0f, 1.0f) : ImVec2(0.0f, 0.0f);
                                const ImVec2 uv1 = tile.is_camera ? ImVec2(1.0f, 0.0f) : ImVec2(1.0f, 1.0f);
                                wdl->AddImageRounded(tile.tex, p0, p1, uv0, uv1, IM_COL32_WHITE, 6.0f);
                            }
                        }

                        // ---- 右上角按钮：放在窗口标题栏最右端（和系统关闭按钮同一个位置） ----
                        // 标题栏区域在 ImGui 里被排除在内容裁剪区之外，普通 item 会被裁掉、点不到，
                        // 所以这里自己按鼠标矩形判定 + SetHoveredID（这样点按钮不会顺带拖动窗口）
                        ImGui::PushID(static_cast<int>(tile_key));
                        const float chip_sz = 22.0f;
                        const ImVec2 chip_close(cur->Pos.x + cur->Size.x - 5.0f - chip_sz,
                            cur->Pos.y + (cur->TitleBarHeight - chip_sz) * 0.5f);
                        const bool on_this_window = (GImGui->HoveredWindow == cur);
                        const ImU32 icon_col = IM_COL32(70, 76, 88, 255);

                        bool close_hot = false, close_clicked = false;
                        {
                            const ImVec2 mn(cur->Pos.x, cur->Pos.y);
                            const ImVec2 mx(cur->Pos.x + cur->Size.x, cur->Pos.y + cur->Size.y);
                            wdl->PushClipRect(mn, mx, false);
                            {
                                auto chip_hit = [on_this_window, chip_sz](const ImVec2& p, bool& hot) {
                                    // clip=false：标题栏在内容裁剪区之外，按窗口 ClipRect 裁会永远命中不了
                                    hot = on_this_window && ImGui::IsMouseHoveringRect(p, ImVec2(p.x + chip_sz, p.y + chip_sz), false);
                                    return hot;
                                };
                                auto chip_paint = [wdl, chip_sz](const ImVec2& p, bool hot) {
                                    wdl->AddRectFilled(p, ImVec2(p.x + chip_sz, p.y + chip_sz),
                                        hot ? IM_COL32(219, 226, 238, 255) : IM_COL32(245, 246, 249, 235), 4.0f);
                                    wdl->AddRect(p, ImVec2(p.x + chip_sz, p.y + chip_sz),
                                        IM_COL32(206, 212, 222, 255), 4.0f);
                                };

                                // 关闭（× 图标）
                                if (chip_hit(chip_close, close_hot)) {
                                    ImGui::SetHoveredID(ImGui::GetID("##chip_close"));
                                    close_clicked = ImGui::IsMouseClicked(0);
                                }
                                chip_paint(chip_close, close_hot);
                                wdl->AddLine(ImVec2(chip_close.x + 6.0f, chip_close.y + 6.0f),
                                    ImVec2(chip_close.x + chip_sz - 6.0f, chip_close.y + chip_sz - 6.0f), icon_col, 1.6f);
                                wdl->AddLine(ImVec2(chip_close.x + chip_sz - 6.0f, chip_close.y + 6.0f),
                                    ImVec2(chip_close.x + 6.0f, chip_close.y + chip_sz - 6.0f), icon_col, 1.6f);
                            }
                            wdl->PopClipRect();
                        }
                        if (close_hot) { ImGui::SetTooltip((char*)u8"关闭该画面"); }

                        // 拖动就是自由拖动：小窗停在黑色背景上的任意位置（不做任何吸附）

                        // ---- 按钮动作 ----
                        if (close_clicked) {
                            // 点按钮不经过普通 item，窗口不会自动置顶，这里手动聚焦
                            ImGui::FocusWindow(cur);
                            if (tile.id == get(logger.id)) {
                                // 自己的画面：摄像头 → 关摄像头；屏幕共享 → 停共享
                                if (tile.is_camera) { set(ui.send.share_camera, false); }
                                else { set(ui.send.share_video, false); }
                            }
                            else {
                                tile_close_ids.push_back(tile.id);
                            }
                        }

                        ImGui::PopID();
                        ImGui::End();
                        ImGui::PopStyleVar(2);
                        ImGui::PopStyleColor(2);
                    }
                }

                // 点了关闭的画面：取消勾选该成员（自己则关摄像头）
                if (!tile_close_ids.empty()) {
                    std::lock_guard lk{ ui.room_user.mtx_chosen_users };
                    for (const auto& cid : tile_close_ids) {
                        ui.room_user.chosen_users.erase(cid);
                    }
                    tile_close_ids.clear();
                }

                // ==================== 聊天窗口 ====================
                if (show_chat) {
                    ImGui::SetNextWindowSize(ImVec2(380.0f, 520.0f), ImGuiCond_FirstUseEver);
                    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 20.0f, vp->WorkPos.y + toolbar_h + 16.0f), ImGuiCond_FirstUseEver);
                    ImGui::Begin((char*)u8"聊天###chat", &show_chat, ImGuiWindowFlags_NoCollapse);
                    const user::id_t target = get(ui.send.words_msg_target);

                    std::string target_label = (char*)u8"所有人";
                    if (target != user::public_target) {
                        std::lock_guard lk(mtx_users);
                        auto it = users.find(target);
                        target_label = (it != users.end()) ? it->second.name : (char*)u8"未知成员";
                    }
                    ui::TextMuted("%s", (char*)u8"发送给");
                    ImGui::SetNextItemWidth(-FLT_MIN);
                    if (ImGui::BeginCombo("##chat_target", target_label.c_str())) {
                        if (ImGui::Selectable((char*)u8"所有人", target == user::public_target)) {
                            set(ui.send.words_msg_target, user::public_target);
                        }
                        {
                            std::lock_guard lk(mtx_users);
                            for (const auto& user : users) {
                                if (user.first == get(logger.id)) { continue; }
                                ImGui::PushU64Guard pushU64Guard(user.first);
                                if (ImGui::Selectable(user.second.name.c_str(), user.first == target)) {
                                    set(ui.send.words_msg_target, user.first);
                                }
                            }
                        }
                        ImGui::EndCombo();
                    }

                    ImGui::BeginChild("##chat_msgs", ImVec2(-FLT_MIN, -60.0f), true, ImGuiWindowFlags_HorizontalScrollbar);
                    ImGui::PushTextWrapPos(0.0f);
                    if (target == user::public_target) {
                        std::lock_guard lk{ ui.send.total_words_msg.mtx };
                        for (const auto& msg : ui.send.total_words_msg.buf) {
                            ImGui::TextUnformatted(msg.c_str());
                        }
                    }
                    else {
                        std::lock_guard lk(mtx_users);
                        auto it = users.find(target);
                        if (it != users.end()) {
                            for (const auto& msg : it->second.total_words_msg.buf) {
                                ImGui::TextUnformatted(msg.c_str());
                            }
                        }
                    }
                    ImGui::PopTextWrapPos();
                    ImGui::SetScrollHereY(1.0f);
                    ImGui::EndChild();

                    if (focus_chat) { ImGui::SetKeyboardFocusHere(); focus_chat = false; }
                    ImGui::SetNextItemWidth(-80.0f);
                    const bool enter_send = ImGui::InputText("##chat_input", mid.words_msg_buf,
                        sizeof(mid.words_msg_buf), ImGuiInputTextFlags_EnterReturnsTrue);
                    ImGui::SameLine();
                    const bool click_send = ui::PrimaryButton((char*)u8"发送", ImVec2(70.0f, 0.0f));
                    if ((enter_send || click_send) && mid.words_msg_buf[0] != '\0') {
                        {
                            std::lock_guard lk(ui.send.words_msg.mtx);
                            memcpy(ui.send.words_msg.buf, mid.words_msg_buf, sizeof(mid.words_msg_buf));
                        }
                        mid.words_msg_buf[0] = '\0';
                        focus_chat = true;   // 发完立刻把光标放回输入框
                    }
                    ImGui::End();
                }

                // ==================== 成员窗口 ====================
                if (show_members) {
                    ImGui::SetNextWindowSize(ImVec2(560.0f, 440.0f), ImGuiCond_FirstUseEver);
                    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 20.0f, vp->WorkPos.y + toolbar_h + 16.0f), ImGuiCond_FirstUseEver);
                    ImGui::Begin((char*)u8"成员###members", &show_members, ImGuiWindowFlags_NoCollapse);

                    struct memberRow {
                        user::id_t id{};
                        std::string name{};
                        bool is_host{};
                        bool share_video{};
                        bool share_audio{};
                        bool playing{};
                        bool chosen{};
                        bool want_chosen{};
                    };
                    std::vector<memberRow> rows;
                    {
                        std::lock_guard lk0{ ui.room_user.mtx_chosen_users };
                        std::lock_guard lk1{ mtx_users };
                        for (const auto& user : users) {
                            rows.push_back(memberRow{
                                user.first, user.second.name,
                                get(user.second.is_host),
                                get(user.second.share_video),
                                get(user.second.share_audio),
                                get(user.second.audio_playing),
                                ui.room_user.chosen_users.count(user.first) != 0,
                                ui.room_user.chosen_users.count(user.first) != 0,
                                });
                        }
                    }

                    ui::TextMuted("%s", (char*)u8"勾选“观看”即订阅该成员的画面");
                    ImGui::Spacing();
                    const int col_count = am_host ? 6 : 4;
                    if (ImGui::BeginTable("##members_tbl", col_count,
                        ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_RowBg | ImGuiTableFlags_SizingFixedFit)) {
                        ImGui::TableSetupColumn((char*)u8"观看");
                        ImGui::TableSetupColumn((char*)u8"成员");
                        ImGui::TableSetupColumn((char*)u8"视频");
                        ImGui::TableSetupColumn((char*)u8"声音");
                        if (am_host) {
                            ImGui::TableSetupColumn((char*)u8"移出");
                            ImGui::TableSetupColumn((char*)u8"移交");
                        }
                        ImGui::TableHeadersRow();

                        for (auto& row : rows) {
                            ImGui::PushU64Guard pushU64Guard(row.id);
                            ImGui::TableNextRow();
                            ImGui::TableNextColumn();
                            ImGui::Checkbox("##watch", &row.want_chosen);
                            ImGui::TableNextColumn();
                            const std::string label = row.name + (row.is_host ? (char*)u8"（主持人）" : "");
                            ImGui::TextUnformatted(label.c_str());
                            ImGui::TableNextColumn();
                            ImGui::TextUnformatted(row.share_video ? (char*)u8"共享中" : (char*)u8"—");
                            ImGui::TableNextColumn();
                            if (row.share_audio) {
                                ImGui::TextUnformatted(row.playing ? (char*)u8"发声" : (char*)u8"静音");
                            }
                            else {
                                ImGui::TextUnformatted((char*)u8"—");
                            }
                            if (am_host) {
                                ImGui::TableNextColumn();
                                if (row.is_host) { ImGui::TextUnformatted((char*)u8"—"); }
                                else if (ImGui::SmallButton((char*)u8"移出")) {
                                    set(ui.room_user.host.wanna_kick_off, row.id);
                                }
                                ImGui::TableNextColumn();
                                if (ImGui::SmallButton((char*)u8"移交")) {
                                    set(ui.room_user.host.transfer_host, row.id);
                                }
                            }
                        }
                        ImGui::EndTable();
                    }

                    // 应用“观看”勾选的变化
                    for (const auto& row : rows) {
                        if (row.want_chosen == row.chosen) { continue; }
                        std::lock_guard lk{ ui.room_user.mtx_chosen_users };
                        if (row.want_chosen) {
                            ui.room_user.chosen_users.emplace(row.id, std::make_shared<RecvDataEx>(row.id));
                        }
                        else {
                            ui.room_user.chosen_users.erase(row.id);
                        }
                    }
                    ImGui::End();
                }

                // ==================== 设置窗口====================
                if (show_settings) {
                    ImGui::SetNextWindowSize(ImVec2(720.0f, 520.0f), ImGuiCond_FirstUseEver);
                    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x - 740.0f, vp->WorkPos.y + toolbar_h + 16.0f), ImGuiCond_FirstUseEver);
                    ImGui::Begin((char*)u8"设置###settings", &show_settings, ImGuiWindowFlags_NoCollapse);

                    if (ImGui::BeginTabBar("##settings_tab")) {

                    if (ImGui::BeginTabItem((char*)u8"消息")) {
                        ImGui::PushIdGuard pushIdGuard(__LINE__);

                        ImGui::BeginChild("##speech", ImVec2(-FLT_MIN, 150), true, ImGuiWindowFlags_HorizontalScrollbar);
                        ImGui::PushTextWrapPos(0.0f);
                        if (ui.send.words_msg_target == user::public_target) {
                            std::lock_guard lock{ ui.send.total_words_msg.mtx };
                            if (!save_words_message) {
                                for (const auto& msg : ui.send.total_words_msg.buf) {
                                    ImGui::TextUnformatted(msg.c_str());
                                }
                            }
                            else {
                                for (const auto& msg : ui.send.total_words_msg.buf) {
                                    ImGui::TextUnformatted(msg.c_str());
                                    words_message_tobesaved += (msg + "\n");
                                }
                            }
                        }
                        else {
                            std::string private_text;
                            {
                                std::lock_guard lock(mtx_users);
                                auto it = users.find(get(ui.send.words_msg_target));
                                if (it != users.end()) {
                                    for (const auto& msg : it->second.total_words_msg.buf) {
                                        private_text += msg;
                                        private_text += "\n";
                                    }
                                }
                            }
                            ImGui::TextUnformatted(private_text.c_str());
                            if (save_words_message) { words_message_tobesaved += private_text; }
                        }
                        ImGui::PopTextWrapPos();
                        ImGui::EndChild();
                        if (save_words_message) {
                            ::saveFile(::makeRecordPath("record/words_message", ".txt"), words_message_tobesaved.data(), words_message_tobesaved.size());
                            words_message_tobesaved.clear();
                            save_words_message = false;   // 只导出一次
                        }
                        save_words_message = ui::PrimaryButton((char*)u8"导出聊天记录", ImVec2(-FLT_MIN, 0));
                        ImGui::TextUnformatted((char*)u8"提示：导出的文件保存到 record/words_message 目录");
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem((char*)u8"共享屏幕")) {
                        ImGui::PushIdGuard pushIdGuard(__LINE__);
                        ImGui::Text((char*)u8"实际发送帧率：%.3f", get(ui.send.real_fps));
                        COMP_ATOMIC_T(ImGui::SliderScalar, (char*)u8"发送帧率", ImGuiDataType_Double, ui.send.fps, &MIN_MAX_FPS, &MAX_MAX_FPS);
                        if (d_time > 0.4) { fps = ImGui::GetIO().Framerate; d_time = 0; }
                        ImGui::Text((char*)u8"界面帧率：%.3f", fps);
                        COMP_ATOMIC_T(ImGui::SliderScalar, (char*)u8"采集帧率", ImGuiDataType_Double, ui.video.fps, &MIN_MAX_FPS, &MAX_MAX_FPS);
                        if (ImGui::TreeNode((char*)u8"编码")) {
                            COMP_ATOMIC(ImGui::SliderInt, (char*)u8"编码帧率", ui.video.encode.fps, static_cast<int>(MIN_MAX_FPS), static_cast<int>(MAX_MAX_FPS));
                            COMP_ATOMIC(ImGui::SliderInt, (char*)u8"码率(Kbps)", ui.video.encode.bitrate, video::min_bitrate, video::max_bitrate);
                            COMP_ATOMIC_EX(ImGui::SliderInt, (char*)u8"宽度", ui.video.encode.width, [](int v) {return v & ~1;}, static_cast<int>(sc_width * 0.1), sc_width);
                            COMP_ATOMIC_EX(ImGui::SliderInt, (char*)u8"高度", ui.video.encode.height, [](int v) {return v & ~1;}, static_cast<int>(sc_height * 0.1), sc_height);
                            ImGui::TreePop();
                        }
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem((char*)u8"摄像头")) {
                        ImGui::PushIdGuard pushIdGuard(__LINE__);
                        ImGui::Text((char*)u8"界面帧率：%.3f", fps);
                        if (ImGui::TreeNode((char*)u8"编码")) {
                            COMP_ATOMIC(ImGui::SliderInt, (char*)u8"编码帧率", ui.camera.encode.fps, static_cast<int>(MIN_MAX_FPS), static_cast<int>(MAX_MAX_FPS));
                            COMP_ATOMIC(ImGui::SliderInt, (char*)u8"码率(Kbps)", ui.camera.encode.bitrate, video::min_bitrate, video::max_bitrate);
                            COMP_ATOMIC_EX(ImGui::SliderInt, (char*)u8"宽度", ui.camera.encode.width, [](int v) {return v & ~1;}, std::max(static_cast<int>(cam_width * 0.1), 1), cam_width);
                            COMP_ATOMIC_EX(ImGui::SliderInt, (char*)u8"高度", ui.camera.encode.height, [](int v) {return v & ~1;}, std::max(static_cast<int>(cam_height * 0.1), 1), cam_height);
                            ImGui::TreePop();
                        }
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem((char*)u8"录制")) {
                        ImGui::PushIdGuard pushIdGuard(__LINE__);
                        std::string current_record_name;
                        user::id_t record_uid = get(ui.room_user.record_user);
                        {
                            std::lock_guard lock(mtx_users);
                            auto it = users.find(record_uid);
                            if (it != users.end()) { current_record_name = it->second.name; }
                        }
                        ui::TextMuted("%s", (char*)u8"录制对象");
                        ImGui::SetNextItemWidth(-FLT_MIN);
                        if (ImGui::BeginCombo("##record_user_combo", current_record_name.c_str())) {
                            if (!get(ui.room_user.record_video)) {
                                std::lock_guard lock(mtx_users);
                                for (const auto& user : users) {
                                    ImGui::PushU64Guard pushU64Guard(user.first);
                                    const bool is_selected = (record_uid == user.first);
                                    if (ImGui::Selectable(user.second.name.c_str(), is_selected)) {
                                        set(ui.room_user.record_user, user.first);
                                    }
                                    if (is_selected) { ImGui::SetItemDefaultFocus(); }
                                }
                            }
                            ImGui::EndCombo();
                        }
                        bool record_video0 = get(ui.room_user.record_video);
                        bool record_video1 = record_video0;
                        if (get(ui.room_user.record_user) != user::invalid_id) {
                            ImGui::Spacing();
                            ImGui::Checkbox((char*)u8"录制画面", &record_video1);
                            if (record_video0 != record_video1 && record_video1) {
                                initVideoRecord();
                                threadVideoRecord = std::make_unique<std::jthread>(&ClientApp::videoRecord, this);
                            }
                        }
                        set(ui.room_user.record_video, record_video1);

                        if (get(ui.room_user.record_user) != user::invalid_id) {
                            bool is_muted_keep = ui.room_user.is_muted_keep;
                            ImGui::Checkbox((char*)u8"保持静音", &is_muted_keep);
                            ui.room_user.is_muted_keep = is_muted_keep;
                        }
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem((char*)u8"改名")) {
                        ImGui::PushIdGuard pushIdGuard(__LINE__);
#ifndef NDEBUG
                        ImGui::Text((char*)u8"会话编号：%zu", (size_t)(get(logger.id)));
                        ImGui::Text((char*)u8"连接编号：%zu", (size_t)(client.Id()));
#endif
                        ImGui::Text((char*)u8"房间号：%u", (unsigned)logger.room_id);
                        {
                            std::lock_guard lk(logger.mtx_name);
                            ImGui::Text((char*)u8"当前昵称：%s", logger.name.c_str());
                        }
                        ImGui::SetNextItemWidth(-90.0f);
                        ImGui::InputText("##rename", mid.rename, sizeof(mid.rename), ImGuiInputTextFlags_CharsNoBlank);
                        ImGui::SameLine();
                        if (ImGui::Button((char*)u8"改名")) {
                            {
                                std::lock_guard lock(logger.mtx_name);
                                logger.name = mid.rename;
                            }
                            glfwSetWindowTitle(window->m_get, ("client: " + logger.name).c_str());
                        }
                        ImGui::EndTabItem();
                    }

                    if (ImGui::BeginTabItem((char*)u8"插件")) {
                        while (ImGui::TreeNode((char*)u8"语音识别（ASR）")) {
                            DEFER{ ImGui::TreePop };
                            if (!get(ui.plugin.allow_asr)) {
                                ui::TextMuted("%s", (char*)u8"主持人未开启该插件");
                                break;
                            }
                            ImGui::PushIdGuard pushIdGuard(__LINE__);
                            auto [on, changed] = ::loadPlugin("plugin/asr", plug.asr.dir, this, asrOn<false>(), &ClientApp::asrLoad, &ClientApp::asrDownload);
                            if (on) {
                                ImGui::BeginChild("##asr", ImVec2(-FLT_MIN, 150), true, ImGuiWindowFlags_HorizontalScrollbar);
                                ImGui::PushTextWrapPos(0.0f);
                                std::string partialStay;
                                {
                                    std::lock_guard lk(plug.asr.mtx);
                                    if (plug.asr.stream && plug.asr.poll) {
                                        plugin::asr::drain_events(plug.asr.stream, plug.asr.poll, plug.asr.ui);
                                    }
                                    std::lock_guard ui_lk(plug.asr.ui.mtx);
                                    if (!plug.asr.ui.history.empty()) {
                                        if (plug.asr.ui.history.size() > max_history_bytes) [[unlikely]] {
                                            std::string save;
                                            std::string_view remain = ::split_at_newline_near(plug.asr.ui.history, max_history_bytes / 2, save);
                                            ::file_append(asrHistoryPath(), save.data(), sizeof(save));
                                            plug.asr.ui.history = remain;
                                        }
                                        ImGui::TextUnformatted(plug.asr.ui.history.c_str());
                                    }
                                    if (!plug.asr.ui.partialStay.empty()) {
                                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.16f, 0.42f, 0.88f, 1.0f));
                                        ImGui::TextUnformatted(plug.asr.ui.partialStay.c_str());
                                        partialStay = plug.asr.ui.partialStay;
                                        ImGui::PopStyleColor();
                                    }
                                    if (!plug.asr.ui.status.empty()) {
                                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.27f, 0.27f, 1.0f));
                                        ImGui::TextUnformatted(plug.asr.ui.status.c_str());
                                        ImGui::PopStyleColor();
                                        plug.asr.ui.status = (char*)u8"语音识别运行正常";
                                    }
                                }
                                ImGui::PopTextWrapPos();
                                if (at_bottom) { ImGui::SetScrollHereY(1.0f); }
                                ImGui::EndChild();
                                ImGui::Checkbox((char*)u8"自动滚动到底部", &at_bottom);
                                ImGui::SliderInt((char*)u8"历史记录上限(字节)", &max_history_bytes, 256, 0x2FFF);
                            }
                            break;
                        }
                        ImGui::Spacing();
                        ImGui::Separator();
                        ImGui::Spacing();
                        while (ImGui::TreeNode((char*)u8"实时翻译")) {
                            DEFER{ ImGui::TreePop };
                            if (!get(ui.plugin.allow_translator)) {
                                ui::TextMuted("%s", (char*)u8"主持人未开启该插件");
                                break;
                            }
                            ImGui::PushIdGuard pushIdGuard(__LINE__);
                            auto [on, changed] = ::loadPlugin("plugin/translator", plug.translator.dir, this, translatorOn<false>(), &ClientApp::translatorLoad, &ClientApp::translatorDownload);
                            if (on) {
                                if (changed) [[unlikely]] {
                                    threadTranslate = std::make_unique<std::jthread>(&ClientApp::translateThread, this);
                                }
                                std::string now_label = plug.translator.direction.src + " -> " + plug.translator.direction.tar;
                                ui::TextMuted("%s", (char*)u8"翻译方向");
                                ImGui::SetNextItemWidth(-FLT_MIN);
                                if (ImGui::BeginCombo("##translation_direction", now_label.c_str())) {
                                    for (const auto& dir : plug.translator.directions) {
                                        std::string item_label = dir.src + " -> " + dir.tar;
                                        const bool is_selected = plug.translator.direction == dir;
                                        if (ImGui::Selectable(item_label.c_str(), is_selected)) {
                                            if (!is_selected) [[likely]] {
                                                char* error{};
                                                if (plug.translator.unload) [[likely]] {
                                                    std::lock_guard lock0{ plug.translator.mtx };
                                                    std::lock_guard lock1{ plug.translator.mtx_ui };
                                                    plug.translator.unload(plug.translator.direction.src.c_str(), plug.translator.direction.tar.c_str(), &error);
                                                }
                                                {
                                                    std::lock_guard lock1{ plug.translator.mtx_ui };
                                                    plug.translator.direction = dir;
                                                }
                                                if (error) { translatorSetError<true>(error); }
                                            }
                                        }
                                        if (is_selected) { ImGui::SetItemDefaultFocus(); }
                                    }
                                    ImGui::EndCombo();
                                }
                                ImGui::BeginChild("##translate", ImVec2(-FLT_MIN, 150), true, ImGuiWindowFlags_HorizontalScrollbar);
                                ImGui::PushTextWrapPos(0.0f);
                                if (!asrOn<true>()) { translatorSetError<true>((char*)u8"请先加载语音识别插件"); }
                                {
                                    std::lock_guard lock{ plug.translator.mtx_ui };
                                    ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.16f, 0.42f, 0.88f, 1.0f));
                                    ImGui::TextUnformatted(plug.translator.result.c_str());
                                    ImGui::PopStyleColor();
                                }
                                {
                                    std::lock_guard lock{ plug.translator.mtx_ui };
                                    if (!plug.translator.error.empty()) {
                                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.27f, 0.27f, 1.0f));
                                        ImGui::TextUnformatted(plug.translator.error.c_str());
                                        plug.translator.error.clear();
                                        ImGui::PopStyleColor();
                                    }
                                }
                                ImGui::PopTextWrapPos();
                                ImGui::EndChild();
                            }
                            break;
                        }
                        ImGui::Spacing();
                        ImGui::Separator();
                        ImGui::Spacing();
                        while (ImGui::TreeNode((char*)u8"会议总结")) {
                            DEFER{ ImGui::TreePop };
                            if (!get(ui.plugin.allow_summary)) {
                                ui::TextMuted("%s", (char*)u8"主持人未开启该插件");
                                break;
                            }
                            ImGui::PushIdGuard pushIdGuard(__LINE__);
                            auto [on, changed] = ::loadPlugin("plugin/summary", plug.summary_dir, this, summaryOn<false>(), &ClientApp::summaryLoad, &ClientApp::summaryDownload);
                            (void)changed;
                            auto st = plug.summary;
                            if (on && st) {
                                ui::TextMuted("%s", (char*)u8"总结模型");
                                ImGui::SetNextItemWidth(-FLT_MIN);
                                ImGui::SelectFile((char*)u8"选择模型", fs::path{ st->dir } / "models", mid.summary_model);
                                {
                                    std::lock_guard lk_ui{ st->ui.mtx };
                                    st->ui.src = mid.summary_model;
                                }
                                if (!mid.summary_model.empty() && !st->ready()) {
                                    if (ui::PrimaryButton((char*)u8"加载模型", ImVec2(-FLT_MIN, 0))) {
                                        st->busy.release();
                                    }
                                }
                                if (st->generating.load()) {
                                    const auto now = std::chrono::steady_clock::now().time_since_epoch();
                                    const long long ms = std::chrono::duration_cast<std::chrono::milliseconds>(now).count();
                                    const long long started = st->gen_start_ms.load();
                                    const long long elapsed = (started > 0 ? (ms - started) : 0);
                                    ImGui::Text((char*)u8"正在总结… %.1f s", elapsed / 1000.0);
                                    if (!st->cancel_sent.load() && elapsed > 9000000) {
                                        st->cancel_sent = true;
                                        if (st->cancel) { st->cancel(); }
                                        std::cout << "[summary] generate timeout(90s), requesting cancel\n";
                                    }
                                }
                                else if (st->ready() && ui::PrimaryButton((char*)u8"生成总结", ImVec2(-FLT_MIN, 0))) {
                                    {
                                        std::lock_guard lk_ui{ st->ui.mtx };
                                        std::lock_guard lk_asr{ plug.asr.ui.mtx };
                                        st->ui.content = plug.asr.ui.history;
                                    }
                                    st->busy.release();
                                }
                                ImGui::BeginChild("##summary_view", ImVec2(-FLT_MIN, 150), true, ImGuiWindowFlags_HorizontalScrollbar);
                                ImGui::PushTextWrapPos(0.0f);
                                {
                                    std::lock_guard lock{ st->ui.mtx };
                                    if (!st->ui.result.empty()) {
                                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.16f, 0.42f, 0.88f, 1.0f));
                                        ImGui::TextUnformatted(st->ui.result.c_str());
                                        ImGui::PopStyleColor();
                                    }
                                    if (!st->ui.error.empty()) {
                                        ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.27f, 0.27f, 1.0f));
                                        ImGui::TextUnformatted(st->ui.error.c_str());
                                        ImGui::PopStyleColor();
                                    }
                                }
                                ImGui::PopTextWrapPos();
                                ImGui::EndChild();
                            }
                            else if (on && !plug.summary_error.empty()) {
                                ImGui::PushStyleColor(ImGuiCol_Text, ImVec4(0.85f, 0.27f, 0.27f, 1.0f));
                                ImGui::TextUnformatted(plug.summary_error.c_str());
                                ImGui::PopStyleColor();
                            }
                            break;
                        }
                        ImGui::EndTabItem();
                    }
                    ImGui::EndTabBar();
                    }
                    ImGui::End();
                }

                // ==================== 权限窗口（仅主持人） ====================
                if (show_host && am_host) {
                    ImGui::SetNextWindowSize(ImVec2(420.0f, 380.0f), ImGuiCond_FirstUseEver);
                    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + 20.0f, vp->WorkPos.y + toolbar_h + 16.0f), ImGuiCond_FirstUseEver);
                    ImGui::Begin((char*)u8"权限###host", &show_host, ImGuiWindowFlags_NoCollapse);
                    ui::TextMuted("%s", (char*)u8"主持人专用：全员静音、房间密码与插件许可");
                    ImGui::Spacing();

                    bool mute_all_once = get(ui.room_user.host.mute_all_once);
                    if (mute_all_once) { set(ui.room_user.host.mute_all_once, false); }
                    if (ui::OutlineButton((char*)u8"全体静音一次", ImVec2(-FLT_MIN, 36))) {
                        set(ui.room_user.host.mute_all_once, true);
                    }
                    COMP_ATOMIC(ImGui::Checkbox, (char*)u8"保持全员静音", ui.room_user.host.mute_all_keep);

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ui::TextMuted("%s", (char*)u8"房间密码");
                    ui::TextMuted("%s%u", (char*)u8"当前：", (unsigned)get(ui.room_user.host.room_passwd));
                    ImGui::SetNextItemWidth(-100.0f);
                    ImGui::InputScalar("##set_room_passwd", ImGuiDataType_U32, &mid.room_passwd);
                    ImGui::SameLine();
                    if (ui::PrimaryButton((char*)u8"修改", ImVec2(72.0f, 0.0f))) {
                        set(ui.room_user.host.set_room_passwd, mid.room_passwd);
                        set(ui.room_user.host.room_passwd, mid.room_passwd);
                    }

                    ImGui::Spacing();
                    ImGui::Separator();
                    ImGui::Spacing();
                    ui::TextMuted("%s", (char*)u8"插件许可");
                    COMP_ATOMIC(ImGui::Checkbox, (char*)u8"语音识别", ui.room_user.host.allow_asr);
                    COMP_ATOMIC(ImGui::Checkbox, (char*)u8"实时翻译", ui.room_user.host.allow_translator);
                    COMP_ATOMIC(ImGui::Checkbox, (char*)u8"会议总结", ui.room_user.host.allow_summary);
                    ImGui::End();
                }

                // ==================== 渲染 ====================
                ImGui::Render();
                ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
#if USE_IMGUI_VIEWPORT
                {
                    GLFWwindow* backup = glfwGetCurrentContext();
                    ImGui::UpdatePlatformWindows();
                    ImGui::RenderPlatformWindowsDefault();
                    glfwMakeContextCurrent(backup);   // 恢复主上下文
                }
#endif// USE_IMGUI_VIEWPORT

                d_time += 1 / (boost::float64_t)ImGui::GetIO().Framerate;
#endif

			std::this_thread::sleep_for(std::chrono::milliseconds(SLEEP_TIME));

		};
		any_usage = &renderDealing;
		using renderFuncType = decltype(renderDealing);
		glfwSetWindowUserPointer(window->m_get, this);
		glfwSetWindowPosCallback(window->m_get, [](GLFWwindow* window, int xpos, int ypos) {
			auto user = static_cast<ClientApp*>(glfwGetWindowUserPointer(window));
			user->window->updatePos({ xpos, ypos });
			auto renderDealing = *static_cast<renderFuncType*>(user->any_usage);
			renderDealing();
			});
		glfwSetFramebufferSizeCallback(window->m_get, [](GLFWwindow* window, int width, int height) {
			auto user = static_cast<ClientApp*>(glfwGetWindowUserPointer(window));
			glViewport(0, 0, width, height);
			user->window->setViewport({ 0,0,width, height });
			auto renderDealing = *static_cast<renderFuncType*>(user->any_usage);
			renderDealing();
			});

		while (!p_show.ended() && !clientClosed()) {
			if (window->shouldClose()) [[unlikely]] {
				p_show.setEnd(true, ShowPara::End::Default);
				set(close_signal, true);
				windowClosed = true;
			}
			glfwPollEvents();
			renderDealing();
		}

		// 原版顺序：先收掉 summary 线程（最多等 3 秒），再断开两条连接
		summaryDownload();

		client.Close();
		client_audio.Close();

	}

	// 结束会议：确保摄像头设备被真正释放（指示灯熄灭）
	{
		std::lock_guard camLock(mtx_camera);
		m_cameraCapture.Close();
	}

	println("asr downloading");
	asrDownload();
	println("asr downloaded");

	println("translate downloading");
	translatorDownload();
	println("translate downloaded");

	println("show ended");
	if (windowClosed) {
		return Page::Tmp;
	}

	switch (p_show.showEnd()) {
	case ShowPara::End::clientClosed:
		return makeTmp("clientClosed", "your tcp socket closed in the middle.", Page::connectToServer);
		break;
	case ShowPara::End::kickOff:
		return makeTmp("kickOff", "you are kicked off by the room host.", Page::connectToServer);
		break;
	case ShowPara::End::Return:
		return Page::connectToServer;
		break;
	default:
		assert(false);
	}
	return Page::Tmp;
}