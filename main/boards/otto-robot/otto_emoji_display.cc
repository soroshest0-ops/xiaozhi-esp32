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

// Use the theme's full-coverage Noto Sans UI font. The old 16 px B Titr
// display face was too small and too decorative for status and conversation text.
static const lv_font_t* MakeOttoTextFont(const lv_font_t* fallback) {
    return fallback != nullptr ? fallback : LV_FONT_DEFAULT;
}

static lv_obj_t* AddRobotShape(lv_obj_t* parent, int x, int y, int width, int height,
                               uint32_t color, uint32_t gradient, uint32_t border,
                               int radius, int border_width, int shadow_width) {
    auto* object = lv_obj_create(parent);
    lv_obj_remove_style_all(object);
    lv_obj_set_size(object, width, height);
    lv_obj_set_pos(object, x, y);
    lv_obj_set_style_bg_color(object, lv_color_hex(color), 0);
    lv_obj_set_style_bg_grad_color(object, lv_color_hex(gradient), 0);
    lv_obj_set_style_bg_grad_dir(object, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(object, LV_OPA_COVER, 0);
    lv_obj_set_style_radius(object, radius, 0);
    lv_obj_set_style_border_color(object, lv_color_hex(border), 0);
    lv_obj_set_style_border_width(object, border_width, 0);
    lv_obj_set_style_border_opa(object, LV_OPA_COVER, 0);
    lv_obj_set_style_shadow_color(object, lv_color_hex(0x00AFFF), 0);
    lv_obj_set_style_shadow_width(object, shadow_width, 0);
    lv_obj_set_style_shadow_opa(object, shadow_width > 0 ? LV_OPA_40 : LV_OPA_TRANSP, 0);
    lv_obj_set_style_shadow_offset_y(object, 2, 0);
    lv_obj_set_style_pad_all(object, 0, 0);
    lv_obj_clear_flag(object, LV_OBJ_FLAG_SCROLLABLE);
    return object;
}

OttoEmojiDisplay::OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel,
                                   int width, int height, int offset_x, int offset_y, bool mirror_x,
                                   bool mirror_y, bool swap_xy)
    : SpiLcdDisplay(panel_io, panel, width, height, offset_x, offset_y, mirror_x, mirror_y,
                    swap_xy) {}

void OttoEmojiDisplay::SetupUI() {
    if (setup_ui_called_) {
        ESP_LOGW(TAG, "SetupUI() called multiple times, skipping duplicate call");
        return;
    }
    SpiLcdDisplay::SetupUI();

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

    DisplayLockGuard lock(this);
    auto* screen = lv_screen_active();
    if (screen == nullptr) {
        ESP_LOGE(TAG, "Active LVGL screen is null");
        return;
    }
    const lv_color_t navy = lv_color_hex(0x06152E);
    const lv_color_t cyan = lv_color_hex(0x35D9FF);
    lv_obj_set_style_bg_color(screen, navy, 0);
    lv_obj_set_style_bg_opa(screen, LV_OPA_COVER, 0);
    lv_obj_set_style_pad_all(screen, 0, 0);

    // Hide the tiny fallback emoji; draw the complete Amiro mascot instead.
    if (emoji_box_ != nullptr) lv_obj_add_flag(emoji_box_, LV_OBJ_FLAG_HIDDEN);
    if (preview_image_ != nullptr) lv_obj_add_flag(preview_image_, LV_OBJ_FLAG_HIDDEN);

    // Circuit accents in the deep-blue background.
    AddRobotShape(screen, 0, 65, 26, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 23, 65, 3, 27, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 23, 89, 20, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 214, 78, 26, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 214, 78, 3, 30, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 194, 105, 23, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 0, 250, 22, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 217, 240, 23, 3, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 217, 240, 3, 29, 0x07569B, 0x0B8ACB, 0x07569B, 2, 0, 0);
    AddRobotShape(screen, 4, 60, 8, 8, 0x36DFFF, 0x0472C6, 0x36DFFF, LV_RADIUS_CIRCLE, 1, 5);
    AddRobotShape(screen, 229, 73, 8, 8, 0x36DFFF, 0x0472C6, 0x36DFFF, LV_RADIUS_CIRCLE, 1, 5);
    AddRobotShape(screen, 9, 245, 7, 7, 0x36DFFF, 0x0472C6, 0x36DFFF, LV_RADIUS_CIRCLE, 1, 4);
    AddRobotShape(screen, 226, 264, 7, 7, 0x36DFFF, 0x0472C6, 0x36DFFF, LV_RADIUS_CIRCLE, 1, 4);

    // White-and-blue body with shoulders and dark neck joint.
    AddRobotShape(screen, 36, 211, 168, 116, 0xF5FAFF, 0xB8D7F8, 0x49C8FF, 30, 3, 16);
    AddRobotShape(screen, 16, 222, 48, 57, 0xEAF5FF, 0x75B8F2, 0x42BFFF, 21, 2, 8);
    AddRobotShape(screen, 176, 222, 48, 57, 0xEAF5FF, 0x75B8F2, 0x42BFFF, 21, 2, 8);
    AddRobotShape(screen, 91, 184, 58, 39, 0x071A35, 0x0C3560, 0x20B7F4, 16, 2, 7);

    // Friendly raised hand, including the thumb and fingers.
    AddRobotShape(screen, 24, 199, 34, 57, 0xF4FAFF, 0xA9C9F0, 0x61CFFF, 16, 2, 7);
    AddRobotShape(screen, 12, 179, 43, 34, 0xF7FBFF, 0xC5DDF8, 0x7AD9FF, 14, 2, 6);
    AddRobotShape(screen, 13, 160, 14, 29, 0xFFFFFF, 0xC8E6FF, 0x83DFFF, 8, 2, 4);
    AddRobotShape(screen, 28, 168, 11, 22, 0xFFFFFF, 0xC8E6FF, 0x83DFFF, 7, 1, 2);
    AddRobotShape(screen, 39, 173, 9, 17, 0xFFFFFF, 0xC8E6FF, 0x83DFFF, 6, 1, 2);

    // Blue ear modules and rounded white helmet.
    AddRobotShape(screen, 7, 84, 34, 76, 0x0B60C4, 0x36DFFF, 0x8DEBFF, 15, 2, 10);
    AddRobotShape(screen, 199, 84, 34, 76, 0x0B60C4, 0x36DFFF, 0x8DEBFF, 15, 2, 10);
    AddRobotShape(screen, 27, 36, 186, 158, 0xF8FBFF, 0xB9D7F7, 0x83DBFF, 42, 3, 18);
    AddRobotShape(screen, 64, 21, 112, 29, 0x0875D9, 0x35E2FF, 0x9DEFFF, 15, 2, 10);
    AddRobotShape(screen, 78, 27, 84, 7, 0x42E9FF, 0x0B93EA, 0x42E9FF, 4, 0, 3);

    // Glossy dark face panel and cyan brows.
    AddRobotShape(screen, 43, 55, 154, 122, 0x020817, 0x06162D, 0x1AADEB, 29, 2, 12);
    AddRobotShape(screen, 75, 76, 27, 4, 0x00BFF5, 0x57E9FF, 0x57E9FF, 3, 0, 3);
    AddRobotShape(screen, 145, 84, 27, 4, 0x00BFF5, 0x57E9FF, 0x57E9FF, 3, 0, 3);

    auto create_eye = [screen](int x, int y, lv_obj_t** iris_out) {
        auto* eye = lv_obj_create(screen);
        lv_obj_remove_style_all(eye);
        lv_obj_set_style_bg_opa(eye, LV_OPA_TRANSP, 0);
        lv_obj_set_style_border_width(eye, 0, 0);
        lv_obj_set_size(eye, 40, 44);
        lv_obj_set_pos(eye, x, y);
        lv_obj_clear_flag(eye, LV_OBJ_FLAG_SCROLLABLE);
        AddRobotShape(eye, 0, 0, 40, 44, 0xFFFFFF, 0xD8F4FF, 0x9FE5FF, LV_RADIUS_CIRCLE, 2, 5);
        *iris_out = AddRobotShape(eye, 10, 10, 20, 23, 0x19C7FF, 0x0756C5, 0x8CEBFF, LV_RADIUS_CIRCLE, 1, 4);
        AddRobotShape(*iris_out, 5, 5, 10, 13, 0x020817, 0x020817, 0x020817, LV_RADIUS_CIRCLE, 0, 0);
        AddRobotShape(*iris_out, 3, 3, 5, 5, 0xFFFFFF, 0xFFFFFF, 0xFFFFFF, LV_RADIUS_CIRCLE, 0, 1);
        AddRobotShape(*iris_out, 13, 15, 3, 3, 0x7CEBFF, 0x7CEBFF, 0x7CEBFF, LV_RADIUS_CIRCLE, 0, 0);
        return eye;
    };

    eye_left_open_ = create_eye(68, 84, &eye_left_iris_);
    eye_right_open_ = create_eye(137, 92, &eye_right_iris_);
    eye_left_closed_ = AddRobotShape(screen, 75, 105, 28, 4, 0x32D9FF, 0xA7F5FF, 0x32D9FF, 3, 0, 3);
    eye_right_closed_ = AddRobotShape(screen, 144, 113, 28, 4, 0x32D9FF, 0xA7F5FF, 0x32D9FF, 3, 0, 3);
    lv_obj_add_flag(eye_left_closed_, LV_OBJ_FLAG_HIDDEN);
    lv_obj_add_flag(eye_right_closed_, LV_OBJ_FLAG_HIDDEN);

    // A small smile with a warm pink tongue.
    AddRobotShape(screen, 98, 141, 45, 23, 0x050B1A, 0x101A34, 0x174C85, 12, 1, 2);
    AddRobotShape(screen, 106, 146, 29, 4, 0xFFFFFF, 0xD9F5FF, 0xFFFFFF, 3, 0, 1);
    AddRobotShape(screen, 111, 155, 20, 6, 0xFF5F8F, 0xFF91B5, 0xFF91B5, 5, 0, 1);

    // Glowing blue chest badge and S emblem.
    AddRobotShape(screen, 83, 242, 74, 65, 0x0756C4, 0x0AA9F5, 0x3FE6FF, 20, 2, 12);
    const lv_font_t* fallback_font = LV_FONT_DEFAULT;
    if (current_theme_ != nullptr) {
        auto* theme = static_cast<LvglTheme*>(current_theme_);
        auto font_owner = theme->text_font();
        if (font_owner != nullptr && font_owner->font() != nullptr) {
            fallback_font = font_owner->font();
        }
    }
    const lv_font_t* text_font = MakeOttoTextFont(fallback_font);
    lv_obj_set_style_text_font(screen, text_font, 0);

    s_label_ = lv_label_create(screen);
    lv_label_set_text(s_label_, "S");
    lv_obj_set_style_text_font(s_label_, text_font, 0);
    lv_obj_set_style_text_color(s_label_, lv_color_hex(0x75F4FF), 0);
    lv_obj_align(s_label_, LV_ALIGN_TOP_LEFT, 104, 249);

    // Persian brand and footer overlays.
    brand_bar_ = lv_obj_create(screen);
    lv_obj_remove_style_all(brand_bar_);
    lv_obj_set_size(brand_bar_, width_, 35);
    lv_obj_align(brand_bar_, LV_ALIGN_TOP_MID, 0, 0);
    lv_obj_set_style_bg_color(brand_bar_, navy, 0);
    lv_obj_set_style_bg_opa(brand_bar_, LV_OPA_80, 0);
    lv_obj_set_style_border_width(brand_bar_, 0, 0);
    lv_obj_set_style_pad_all(brand_bar_, 2, 0);
    lv_obj_clear_flag(brand_bar_, LV_OBJ_FLAG_SCROLLABLE);

    brand_label_ = lv_label_create(brand_bar_);
    lv_label_set_text(brand_label_, "امیرو");
    lv_obj_set_style_text_font(brand_label_, text_font, 0);
    lv_obj_set_style_base_dir(brand_label_, LV_BASE_DIR_RTL, 0);
    lv_obj_set_style_text_color(brand_label_, lv_color_hex(0xFFFFFF), 0);
    lv_obj_align(brand_label_, LV_ALIGN_CENTER, 0, 0);

    footer_bar_ = lv_obj_create(screen);
    lv_obj_remove_style_all(footer_bar_);
    lv_obj_set_size(footer_bar_, width_, 36);
    lv_obj_align(footer_bar_, LV_ALIGN_BOTTOM_MID, 0, 0);
    lv_obj_set_style_bg_color(footer_bar_, navy, 0);
    lv_obj_set_style_bg_opa(footer_bar_, LV_OPA_80, 0);
    lv_obj_set_style_border_color(footer_bar_, cyan, 0);
    lv_obj_set_style_border_side(footer_bar_, LV_BORDER_SIDE_TOP, 0);
    lv_obj_set_style_border_width(footer_bar_, 1, 0);
    lv_obj_set_style_pad_all(footer_bar_, 2, 0);
    lv_obj_clear_flag(footer_bar_, LV_OBJ_FLAG_SCROLLABLE);

    footer_label_ = lv_label_create(footer_bar_);
    lv_label_set_text(footer_label_, "آماده گفت‌وگو با شما");
    lv_obj_set_style_text_font(footer_label_, text_font, 0);
    lv_obj_set_style_base_dir(footer_label_, LV_BASE_DIR_RTL, 0);
    lv_obj_set_style_text_color(footer_label_, lv_color_hex(0x8ED8FF), 0);
    lv_obj_align(footer_label_, LV_ALIGN_CENTER, 0, 0);

    robot_ui_ready_ = true;
    eye_animation_ticks_ = 0;
    eye_animation_timer_ = lv_timer_create(
        [](lv_timer_t* timer) {
            auto* self = static_cast<OttoEmojiDisplay*>(lv_timer_get_user_data(timer));
            if (self != nullptr) self->UpdateRobotEyes();
        },
        100, this);
    ESP_LOGI(TAG, "Amiro robot UI initialized with animated eyes");
}


void OttoEmojiDisplay::SetTheme(Theme* theme) {
    if (theme == nullptr) {
        ESP_LOGW(TAG, "Ignoring null display theme");
        return;
    }

    // Before the custom mascot is built, keep the standard LCD initialization path.
    if (!robot_ui_ready_) {
        LcdDisplay::SetTheme(theme);
        return;
    }

    auto* lvgl_theme = static_cast<LvglTheme*>(theme);
    auto text_font_owner = lvgl_theme->text_font();
    const lv_font_t* fallback_font =
        text_font_owner != nullptr ? text_font_owner->font() : nullptr;
    if (fallback_font == nullptr) {
        ESP_LOGW(TAG, "Ignoring display theme with an invalid text font");
        return;
    }
    const lv_font_t* text_font = MakeOttoTextFont(fallback_font);

    // The Otto screen is a custom scene, not the generic LCD chat layout.
    // Re-running LcdDisplay::SetTheme() here touches generic widgets and skin
    // resources that are not part of this scene. Rebind only the text objects
    // owned by the Otto scene, then persist the selected theme.
    DisplayLockGuard lock(this);
    if (!lock) {
        return;
    }

    lv_obj_t* screen = lv_screen_active();
    if (screen != nullptr) {
        lv_obj_set_style_text_font(screen, text_font, 0);
    }
    if (s_label_ != nullptr) {
        lv_obj_set_style_text_font(s_label_, text_font, 0);
    }
    if (brand_label_ != nullptr) {
        lv_obj_set_style_text_font(brand_label_, text_font, 0);
    }
    if (footer_label_ != nullptr) {
        lv_obj_set_style_text_font(footer_label_, text_font, 0);
    }
    if (notification_label_ != nullptr) {
        lv_obj_set_style_text_font(notification_label_, text_font, 0);
    }
    if (low_battery_label_ != nullptr) {
        lv_obj_set_style_text_font(low_battery_label_, text_font, 0);
    }
    if (chat_message_label_ != nullptr) {
        lv_obj_set_style_text_font(chat_message_label_, text_font, 0);
    }

    Display::SetTheme(theme);
}

bool OttoEmojiDisplay::SetEmotion(const char* emotion) {
    if (robot_ui_ready_) {
        (void)emotion;
        return true;
    }
    return SpiLcdDisplay::SetEmotion(emotion);
}

void OttoEmojiDisplay::UpdateRobotEyes() {
    if (!robot_ui_ready_ || eye_left_open_ == nullptr || eye_right_open_ == nullptr ||
        eye_left_closed_ == nullptr || eye_right_closed_ == nullptr ||
        eye_left_iris_ == nullptr || eye_right_iris_ == nullptr) {
        return;
    }

    ++eye_animation_ticks_;
    const uint32_t blink_phase = eye_animation_ticks_ % 48;
    if (blink_phase == 0) {
        lv_obj_add_flag(eye_left_open_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(eye_right_open_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(eye_left_closed_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(eye_right_closed_, LV_OBJ_FLAG_HIDDEN);
    } else if (blink_phase == 2) {
        lv_obj_clear_flag(eye_left_open_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_clear_flag(eye_right_open_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(eye_left_closed_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_add_flag(eye_right_closed_, LV_OBJ_FLAG_HIDDEN);
    }

    const int gaze = static_cast<int>((eye_animation_ticks_ / 24) % 3) - 1;
    lv_obj_set_pos(eye_left_iris_, 10 + gaze * 3, 10);
    lv_obj_set_pos(eye_right_iris_, 10 + gaze * 3, 10);
}

OttoEmojiDisplay::~OttoEmojiDisplay() {
    if (eye_animation_timer_ != nullptr) {
        lv_timer_del(eye_animation_timer_);
        eye_animation_timer_ = nullptr;
    }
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
    if (status == nullptr) {
        ESP_LOGE(TAG, "SetStatus: status is nullptr");
        return;
    }

    const lv_font_t* text_font = LV_FONT_DEFAULT;
    auto* lvgl_theme = static_cast<LvglTheme*>(current_theme_);
    if (lvgl_theme != nullptr) {
        auto font_owner = lvgl_theme->text_font();
        if (font_owner != nullptr && font_owner->font() != nullptr) {
            text_font = font_owner->font();
        }
    }

    DisplayLockGuard lock(this);
    if (!lock || status_label_ == nullptr) {
        ESP_LOGW(TAG, "SetStatus skipped: display is not ready");
        return;
    }

    if (strcmp(status, Lang::Strings::LISTENING) == 0) {
        lv_obj_set_style_text_font(status_label_, &OTTO_ICON_FONT, 0);
        lv_label_set_text(status_label_, "\xEF\x84\xB0");  // U+F130 麦克风图标
        lv_obj_clear_flag(status_label_, LV_OBJ_FLAG_HIDDEN);
        if (network_label_ != nullptr) lv_obj_add_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        if (battery_label_ != nullptr) lv_obj_add_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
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
        if (network_label_ != nullptr) lv_obj_clear_flag(network_label_, LV_OBJ_FLAG_HIDDEN);
        if (battery_label_ != nullptr) lv_obj_clear_flag(battery_label_, LV_OBJ_FLAG_HIDDEN);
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