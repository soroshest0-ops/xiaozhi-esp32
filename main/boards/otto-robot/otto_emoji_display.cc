#include "otto_emoji_display.h"

#include <esp_log.h>

#include <cstring>
#include <vector>

#include "assets.h"
#include "assets/lang_config.h"
#include "display/lvgl_display/emoji_collection.h"
#include "display/lvgl_display/lvgl_image.h"
#include "display/lvgl_display/lvgl_theme.h"

#define TAG "OttoEmojiDisplay"
OttoEmojiDisplay::OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                                   int width, int height, int offset_x, int offset_y, bool mirror_x,
                                   bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y,
                    swap_xy) {}

void OttoEmojiDisplay::SetupUI() {
    // Prevent duplicate calls - parent SetupUI() will also check, but check here for early return
    if (setup_ui_called_) {
        ESP_LOGW(TAG, "SetupUI() called multiple times, skipping duplicate call");
        return;
    }

    // Call parent SetupUI() first to create all lvgl objects
    SpiLcdDisplay::SetupUI();

    // Amiro visual identity: deep navy background with electric-blue accents.
    auto* dark_theme = LvglThemeManager::GetInstance().GetTheme("dark");
    if (dark_theme != nullptr) {
        dark_theme->set_background_color(lv_color_hex(0x06152E));
        dark_theme->set_text_color(lv_color_hex(0xF3F8FF));
        dark_theme->set_chat_background_color(lv_color_hex(0x0B2345));
        dark_theme->set_user_bubble_color(lv_color_hex(0x0757A8));
        dark_theme->set_assistant_bubble_color(lv_color_hex(0x102F56));
        dark_theme->set_system_bubble_color(lv_color_hex(0x0A2444));
        dark_theme->set_system_text_color(lv_color_hex(0xDCEBFF));
        dark_theme->set_border_color(lv_color_hex(0x168BFF));
        SetTheme(dark_theme);
    }

    // Brand header and conversation footer are overlays; the Otto animated
    // expression remains visible in the central area.
    {
        DisplayLockGuard lock(this);
        auto* screen = lv_screen_active();
        auto* text_font = static_cast<LvglTheme*>(current_theme_)->text_font()->font();

        lv_obj_set_style_bg_color(screen, lv_color_hex(0x06152E), 0);

        brand_bar_ = lv_obj_create(screen);
        lv_obj_remove_style_all(brand_bar_);
        lv_obj_set_size(brand_bar_, width_, 36);
        lv_obj_align(brand_bar_, LV_ALIGN_TOP_MID, 0, 0);
        lv_obj_set_style_bg_color(brand_bar_, lv_color_hex(0x06152E), 0);
        lv_obj_set_style_bg_opa(brand_bar_, LV_OPA_90, 0);
        lv_obj_set_style_border_width(brand_bar_, 0, 0);
        lv_obj_set_style_pad_all(brand_bar_, 4, 0);
        lv_obj_clear_flag(brand_bar_, LV_OBJ_FLAG_SCROLLABLE);

        brand_label_ = lv_label_create(brand_bar_);
        lv_label_set_text(brand_label_, "امیرو");
        lv_obj_set_style_text_font(brand_label_, text_font, 0);
        lv_obj_set_style_base_dir(brand_label_, LV_BASE_DIR_RTL, 0);
        lv_obj_set_style_text_color(brand_label_, lv_color_hex(0xFFFFFF), 0);
        lv_obj_align(brand_label_, LV_ALIGN_CENTER, 0, 0);

        footer_bar_ = lv_obj_create(screen);
        lv_obj_remove_style_all(footer_bar_);
        lv_obj_set_size(footer_bar_, width_, 34);
        lv_obj_align(footer_bar_, LV_ALIGN_BOTTOM_MID, 0, 0);
        lv_obj_set_style_bg_color(footer_bar_, lv_color_hex(0x06152E), 0);
        lv_obj_set_style_bg_opa(footer_bar_, LV_OPA_90, 0);
        lv_obj_set_style_border_width(footer_bar_, 0, 0);
        lv_obj_set_style_border_side(footer_bar_, LV_BORDER_SIDE_TOP, 0);
        lv_obj_set_style_border_color(footer_bar_, lv_color_hex(0x168BFF), 0);
        lv_obj_set_style_border_width(footer_bar_, 1, 0);
        lv_obj_set_style_pad_all(footer_bar_, 3, 0);
        lv_obj_clear_flag(footer_bar_, LV_OBJ_FLAG_SCROLLABLE);

        footer_label_ = lv_label_create(footer_bar_);
        lv_label_set_text(footer_label_, "آماده گفت‌وگو با شما");
        lv_obj_set_style_text_font(footer_label_, text_font, 0);
        lv_obj_set_style_base_dir(footer_label_, LV_BASE_DIR_RTL, 0);
        lv_obj_set_style_text_color(footer_label_, lv_color_hex(0x8ED8FF), 0);
        lv_obj_align(footer_label_, LV_ALIGN_CENTER, 0, 0);
    }

    // Setup preview image after UI is initialized - release lock before calling SetEmotion
    // to avoid deadlock (SetEmotion also acquires DisplayLockGuard internally)
    {
        DisplayLockGuard lock(this);
        lv_obj_set_size(preview_image_, width_, height_);
    }

    // The Otto GIF component provides "neutral" (animated idle/blinking) and
    // does not define the legacy "staticstate" name. Use the real collection key.
    SetEmotion("neutral");
}

void OttoEmojiDisplay::SetupPreviewImage() {
    DisplayLockGuard lock(this);
    if (preview_image_ == nullptr) {
        ESP_LOGW(TAG,
                 "SetupPreviewImage called but preview_image_ is nullptr (UI not initialized yet)");
        return;
    }
    lv_obj_set_size(preview_image_, width_, height_);
}

void OttoEmojiDisplay::InitializeOttoEmojis() {
    ESP_LOGI(TAG, "Otto表情初始化将由Assets系统处理");
    // 表情初始化已移至assets系统,通过DEFAULT_EMOJI_COLLECTION=otto-gif配置
    // assets.cc会从assets分区加载GIF表情并设置到theme
    // Note: Default emotion is now set in SetupUI() after LVGL objects are created
}

LV_FONT_DECLARE(OTTO_ICON_FONT);
void OttoEmojiDisplay::SetStatus(const char* status) {
    auto lvgl_theme = static_cast<LvglTheme*>(current_theme_);
    auto text_font = lvgl_theme->text_font()->font();
    DisplayLockGuard lock(this);
    if (!status) {
        ESP_LOGE(TAG, "SetStatus: status is nullptr");
        return;
    }

    if (strcmp(status, Lang::Strings::LISTENING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x84\xB0");  // U+F130 麦克风图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::SPEAKING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x80\xA8");  // U+F028 说话图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::CONNECTING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x83\x81");  // U+F0c1 连接图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    } else if (strcmp(status, Lang::Strings::STANDBY) == 0) {
        lv_obj_set_style_text_font(status_label_, text_font, 0);
        lv_label_set_text(status_label_, "");
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
        return;
    }

    lv_obj_set_style_text_font(status_label_, text_font, 0);
    lv_label_set_text(status_label_, status);
}

void OttoEmojiDisplay::SetPreviewImage(std::unique_ptr<LvglImage> image) {
    DisplayLockGuard lock(this);
    if (preview_image_ == nullptr) {
        ESP_LOGE(TAG, "Preview image is not initialized");
        return;
    }

    if (image == nullptr) {
        esp_timer_stop(preview_timer_);
        lv_obj_remove_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(preview_image_, LV_OBJ_FLAG_HIDDEN);
        preview_image_cached_.reset();
        if (gif_controller_) {
            gif_controller_->Start();
        }
        return;
    }

    preview_image_cached_ = std::move(image);
    auto img_dsc = preview_image_cached_->image_dsc();
    // 设置图片源并显示预览图片
    lv_image_set_src(preview_image_, img_dsc);
    lv_image_set_rotation(preview_image_, preview_rotation_);
    if (img_dsc->header.w > 0 && img_dsc->header.h > 0) {
        // zoom factor 1.0
        lv_image_set_scale(preview_image_, 256 * width_ / img_dsc->header.w);
    }

    // Hide emoji_box_
    if (gif_controller_) {
        gif_controller_->Stop();
    }
    lv_obj_add_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(preview_image_, LV_OBJ_FLAG_HIDDEN);
    esp_timer_stop(preview_timer_);
    ESP_ERROR_CHECK(esp_timer_start_once(preview_timer_, PREVIEW_IMAGE_DURATION_MS * 1000));
}