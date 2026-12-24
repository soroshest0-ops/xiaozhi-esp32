#pragma once

#include "display/lcd_display.h"

/**
 * @brief Otto机器人GIF表情显示类
 * 继承SpiLcdDisplay，通过EmojiCollection添加GIF表情支持
 */
class OttoEmojiDisplay : public SpiLcdDisplay {
   public:
    /**
     * @brief 构造函数，参数与SpiLcdDisplay相同
     */
    OttoEmojiDisplay(esp_lcd_panel_io_handle_t panel_io, esp_lcd_panel_handle_t panel, int width, int height, int offset_x, int offset_y, bool mirror_x, bool mirror_y, bool swap_xy);

    virtual ~OttoEmojiDisplay() override;
    virtual void SetStatus(const char* status) override;
    virtual void SetTheme(Theme* theme) override;
    virtual bool SetEmotion(const char* emotion) override;
    virtual void SetPreviewImage(std::unique_ptr<LvglImage> image) override;
    virtual void SetupUI() override;
    void SetPreviewRotation(int rotation) { preview_rotation_ = rotation; }

   private:
    void InitializeOttoEmojis();
    void SetupPreviewImage();

    // Otto camera previews are mounted 270 degrees relative to LVGL's default
    // orientation. OV2640/OV3660 and GC2145 share the same preview path.
    int preview_rotation_ = 2700;
    lv_obj_t* brand_bar_ = nullptr;
    lv_obj_t* brand_label_ = nullptr;
    lv_obj_t* s_label_ = nullptr;
    lv_obj_t* footer_bar_ = nullptr;
    lv_obj_t* footer_label_ = nullptr;
    lv_timer_t* eye_animation_timer_ = nullptr;
    lv_obj_t* eye_left_open_ = nullptr;
    lv_obj_t* eye_right_open_ = nullptr;
    lv_obj_t* eye_left_closed_ = nullptr;
    lv_obj_t* eye_right_closed_ = nullptr;
    lv_obj_t* eye_left_iris_ = nullptr;
    lv_obj_t* eye_right_iris_ = nullptr;
    bool robot_ui_ready_ = false;
    uint32_t eye_animation_ticks_ = 0;
    void UpdateRobotEyes();
};