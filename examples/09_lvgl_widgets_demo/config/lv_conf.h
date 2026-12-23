/**
 * @file lv_conf.h
 * SDK LVGL v9.6.1 configuration ported from m3_mss_lcd_touch-v4 (M2S025 256 KB eNVM).
 */

/* clang-format off */
#if 1

#ifndef LV_CONF_H
#define LV_CONF_H

/*============================================================================
 * MEMORY AND STANDARD LIBRARY
 *============================================================================*/
#define LV_USE_STDLIB_MALLOC            LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_STRING            LV_STDLIB_BUILTIN
#define LV_USE_STDLIB_SPRINTF           LV_STDLIB_BUILTIN


/* 1. Give LVGL 32 KB of the 64 KB eSRAM so theme + draw tasks have headroom */
#if LV_USE_STDLIB_MALLOC == LV_STDLIB_BUILTIN
    #define LV_MEM_SIZE                 32768
    #define LV_MEM_ADR                  0x0
#endif



#define LV_STDINT_INCLUDE               "stdint.h"
#define LV_STDDEF_INCLUDE               "stddef.h"
#define LV_STDBOOL_INCLUDE              "stdbool.h"
#define LV_INTTYPES_INCLUDE             "inttypes.h"
#define LV_LIMITS_INCLUDE               "limits.h"
#define LV_STDARG_INCLUDE               "stdarg.h"

/*============================================================================
 * OPERATING SYSTEM
 *============================================================================*/
#define LV_USE_OS                       LV_OS_NONE

/*============================================================================
 * RENDERING CONFIGURATION
 *============================================================================*/
#define LV_COLOR_FORMAT_DEFAULT         LV_COLOR_FORMAT_RGB565
#define LV_COLOR_MIX_ROUND_OFS          0
#define LV_DEF_REFR_PERIOD              33
#define LV_DPI_DEF                      130

#define LV_DRAW_BUF_STRIDE_ALIGN        1
#define LV_DRAW_BUF_ALIGN               4

#define LV_USE_MATRIX                   0
#define LV_DRAW_LAYER_SIMPLE_BUF_SIZE   4096
#define LV_DRAW_LAYER_MAX_MEMORY        0

#define LV_USE_VECTOR_GRAPHIC           0
#define LV_USE_SNAPSHOT                 0
#define LV_USE_THORVG                   0

/* 2. Re-enable RGB565A8 + ARGB8888_PREMULTIPLIED (matches m3_mss_lcd_touch-v4) */
#define LV_USE_DRAW_SW                  1
#if LV_USE_DRAW_SW
    #define LV_DRAW_SW_SUPPORT_RGB565               1
    #define LV_DRAW_SW_SUPPORT_RGB565_SWAPPED       1
    #define LV_DRAW_SW_SUPPORT_RGB565A8             1
    #define LV_DRAW_SW_SUPPORT_RGB888               0
    #define LV_DRAW_SW_SUPPORT_XRGB8888             0
    #define LV_DRAW_SW_SUPPORT_ARGB8888             0
    #define LV_DRAW_SW_SUPPORT_ARGB8888_PREMULTIPLIED 1

    #define LV_DRAW_SW_SUPPORT_L8                   0
    #define LV_DRAW_SW_SUPPORT_AL88                 0
    #define LV_DRAW_SW_SUPPORT_A8                   0
    #define LV_DRAW_SW_SUPPORT_I1                   0

    #define LV_USE_DRAW_ARM2D_SYNC                  0
    #define LV_USE_NATIVE_HELIUM_ASM                0

    #define LV_DRAW_SW_COMPLEX                      1
    #define LV_GRADIENT_MAX_STOPS                   2
    #define LV_USE_DRAW_SW_COMPLEX_GRADIENTS        0

    #if LV_DRAW_SW_COMPLEX
        #define LV_DRAW_SW_SHADOW_CACHE_SIZE        0
        #define LV_DRAW_SW_CIRCLE_CACHE_SIZE        4
    #endif

    #define LV_USE_DRAW_SW_ASM                      LV_DRAW_SW_ASM_NONE
#endif

#define LV_USE_DRAW_VG_LITE             0
#define LV_USE_DRAW_DAVE2D              0
#define LV_USE_NEMA_GFX                 0
#define LV_USE_PXP                      0
#define LV_USE_DRAW_PXP                 0
#define LV_USE_PPA                      0
#define LV_USE_DRAW_DMA2D               0
#define LV_USE_SIFLI_EPIC               0
#define LV_USE_DRAW_EVE                 0
#define LV_USE_G2D                      0
#define LV_USE_DRAW_G2D                 0
#define LV_USE_DRAW_NANOVG              0
#define LV_USE_DRAW_OPENGLES            0
#define LV_USE_DRAW_SDL                 0

/*============================================================================
 * INPUT DEVICES & CORE
 *============================================================================*/
#define LV_INDEV_DEF_SCROLL_LIMIT       10
#define LV_INDEV_DEF_SCROLL_THROW       10
#define LV_INDEV_DEF_SCROLL_ELASTIC_FACTOR 4
#define LV_INDEV_DEF_LONG_PRESS_TIME    400
#define LV_INDEV_DEF_LONG_PRESS_REP_TIME 100
#define LV_INDEV_DEF_DOUBLE_CLICK_TIME  400
#define LV_INDEV_DEF_GESTURE_LIMIT      50
#define LV_INDEV_DEF_GESTURE_MIN_VELOCITY 3
#define LV_INDEV_DEF_ROTARY_SENSITIVITY 256
#define LV_USE_GRIDNAV                  0
#define LV_USE_GESTURE_RECOGNITION      0

#define LV_OBJ_STYLE_CACHE              1
#define LV_USE_OBJ_NAME                 0
#define LV_USE_OBJ_ID                   0
#define LV_USE_OBJ_PROPERTY             0
#define LV_USE_EXT_DATA                 0
#define LV_USE_FLOAT                    0
#define LV_USE_OBSERVER                 0
#define LV_USE_TRANSLATION              0
#define LV_USE_COLOR_FILTER             0

#define LV_USE_LOG                      0

/*============================================================================
 * THEMES & LAYOUTS (Preserved from m3_mss_lcd_touch-v4)
 *============================================================================*/
#define LV_USE_THEME_DEFAULT            1
#if LV_USE_THEME_DEFAULT
    #define LV_THEME_DEFAULT_DARK       1
    #define LV_THEME_DEFAULT_GROW       1
    #define LV_THEME_DEFAULT_TRANSITION_TIME 80
#endif
#define LV_USE_THEME_SIMPLE             0
#define LV_USE_THEME_MONO               0

#define LV_USE_FLEX                     1
#define LV_USE_GRID                     0

/*============================================================================
 * IMAGE SETTINGS
 *============================================================================*/
#define LV_CACHE_DEF_SIZE               0
#define LV_IMAGE_HEADER_CACHE_DEF_CNT   0
#define LV_USE_RLE                      0
#define LV_USE_LZ4                      0
#define LV_BIN_DECODER_RAM_LOAD         0
#define LV_USE_LODEPNG                  0
#define LV_USE_LIBPNG                   0
#define LV_USE_BMP                      0
#define LV_USE_TJPGD                    0
#define LV_USE_LIBJPEG_TURBO            0
#define LV_USE_LIBWEBP                  0
#define LV_USE_SVG                      0

/*============================================================================
 * TEXT & FONT SETTINGS (Montserrat 14 + Montserrat 20 from m3_mss_lcd_touch-v4)
 *============================================================================*/
#define LV_TXT_ENC                      LV_TXT_ENC_UTF8
#define LV_TXT_BREAK_CHARS              " ,.;:-_)]}"
#define LV_TXT_LINE_BREAK_LONG_LEN      0
#define LV_TXT_COLOR_CMD                "#"
#define LV_USE_BIDI                     0
#define LV_USE_ARABIC_PERSIAN_CHARS     0

#define LV_FONT_MONTSERRAT_8            0
#define LV_FONT_MONTSERRAT_10           0
#define LV_FONT_MONTSERRAT_12           0
#define LV_FONT_MONTSERRAT_14           1
#define LV_FONT_MONTSERRAT_16           0
#define LV_FONT_MONTSERRAT_18           0
#define LV_FONT_MONTSERRAT_20           1
#define LV_FONT_MONTSERRAT_22           0
#define LV_FONT_MONTSERRAT_24           0
#define LV_FONT_MONTSERRAT_26           0
#define LV_FONT_MONTSERRAT_28           0
#define LV_FONT_MONTSERRAT_30           0
#define LV_FONT_MONTSERRAT_32           0
#define LV_FONT_MONTSERRAT_34           0
#define LV_FONT_MONTSERRAT_36           0
#define LV_FONT_MONTSERRAT_38           0
#define LV_FONT_MONTSERRAT_40           0
#define LV_FONT_MONTSERRAT_42           0
#define LV_FONT_MONTSERRAT_44           0
#define LV_FONT_MONTSERRAT_46           0
#define LV_FONT_MONTSERRAT_48           0
#define LV_FONT_MONTSERRAT_28_COMPRESSED 0
#define LV_FONT_DEJAVU_16_PERSIAN_HEBREW 0
#define LV_FONT_SOURCE_HAN_SANS_SC_14_CJK 0
#define LV_FONT_SOURCE_HAN_SANS_SC_16_CJK 0
#define LV_FONT_UNSCII_8                0
#define LV_FONT_UNSCII_16               0

#define LV_FONT_USE_CUSTOM_INCLUDE      0
#define LV_USE_CUSTOM_FONT_DEFAULT      0
#define LV_FONT_DEFAULT                 LV_FONT_DEFAULT_MONTSERRAT_14

#define LV_FONT_FMT_TXT_LARGE           0
#define LV_USE_FONT_COMPRESSED          0
#define LV_USE_FONT_PLACEHOLDER         1
#define LV_USE_FONT_MANAGER             0
#define LV_USE_IMGFONT                  0
#define LV_USE_FREETYPE                 0
#define LV_USE_TINY_TTF                 0

/*============================================================================
 * WIDGETS
 *============================================================================*/
#define LV_WIDGETS_HAS_DEFAULT_VALUE    1

#define LV_USE_3DTEXTURE                0
#define LV_USE_ANIMIMG                  0
#define LV_USE_ARC                      1
#define LV_USE_ARCLABEL                 0
#define LV_USE_BAR                      1
#define LV_USE_BARCODE                  0
#define LV_USE_BUTTON                   1
#define LV_USE_BUTTONMATRIX             0
#define LV_USE_CALENDAR                 0
#define LV_USE_CANVAS                   0
#define LV_USE_CHART                    1
#define LV_USE_CHECKBOX                 1
#define LV_USE_DROPDOWN                 0
#define LV_USE_FFMPEG                   0
#define LV_USE_GIF                      0
#define LV_USE_GLTF                     0
#define LV_USE_GSTREAMER                0
#define LV_USE_IMAGE                    0
#define LV_USE_IMAGEBUTTON              0
#define LV_USE_IME_PINYIN               0
#define LV_USE_KEYBOARD                 0
#define LV_USE_LABEL                    1
#if LV_USE_LABEL
    #define LV_LABEL_TEXT_SELECTION     0
    #define LV_LABEL_LONG_TXT_HINT      0
    #define LV_LABEL_WAIT_CHAR_COUNT    3
#endif
#define LV_USE_LED                      1
#define LV_USE_LINE                     0
#define LV_USE_LIST                     0
#define LV_USE_MENU                     0
#define LV_USE_MSGBOX                   0
#define LV_USE_QRCODE                   0
#define LV_USE_RLOTTIE                  0
#define LV_USE_ROLLER                   0
#define LV_USE_SCALE                    0
#define LV_USE_SLIDER                   1
#define LV_USE_SPAN                     0
#define LV_USE_SPINBOX                  0
#define LV_USE_SPINNER                  0
#define LV_USE_SWITCH                   1
#define LV_USE_TEXTAREA                 0
#define LV_USE_TABLE                    0
#define LV_USE_TABVIEW                  1
#define LV_USE_TILEVIEW                 0
#define LV_USE_WIN                      0

/*============================================================================
 * DRIVERS, FS, DEBUGGING, BUILD
 *============================================================================*/
#define LV_USE_LINUX_DRM                0
#define LV_USE_LINUX_FBDEV              0
#define LV_USE_FT81X                    0
#define LV_USE_LOVYAN_GFX               0
#define LV_USE_GENERIC_MIPI             0
#define LV_USE_ST7735                   0
#define LV_USE_ST7789                   0
#define LV_USE_ST7796                   0
#define LV_USE_ILI9341                  0
#define LV_USE_NV3007                   0
#define LV_USE_NXP_ELCDIF               0
#define LV_USE_RENESAS_GLCDC            0
#define LV_USE_ST_LTDC                  0
#define LV_USE_TFT_ESPI                 0
#define LV_USE_EVDEV                    0
#define LV_USE_LIBINPUT                 0
#define LV_USE_NUTTX                    0
#define LV_USE_OPENGLES                 0
#define LV_USE_GLFW                     0
#define LV_USE_QNX                      0
#define LV_USE_SDL                      0
#define LV_USE_UEFI                     0
#define LV_USE_WAYLAND                  0
#define LV_USE_X11                      0
#define LV_USE_NANOVG                   0

#define LV_FS_DEFAULT_DRIVER_LETTER     0
#define LV_USE_FS_STDIO                 0
#define LV_USE_FS_POSIX                 0
#define LV_USE_FS_WIN32                 0
#define LV_USE_FS_FATFS                 0
#define LV_USE_FS_LITTLEFS              0
#define LV_USE_FS_ARDUINO_ESP_LITTLEFS  0
#define LV_USE_FS_ARDUINO_SD            0
#define LV_USE_FS_UEFI                  0
#define LV_USE_FS_FROGFS                0
#define LV_USE_FS_MEMFS                 0

#define LV_USE_SYSMON                   0
#define LV_USE_PROFILER                 0
#define LV_USE_PROFILER_BUILTIN         0
#define LV_USE_TEST                     0
#define LV_USE_MONKEY                   0
#define LV_USE_REFR_DEBUG               0
#define LV_USE_LAYER_DEBUG              0
#define LV_USE_PARALLEL_DRAW_DEBUG      0
#define LV_USE_FRAGMENT                 0
#define LV_USE_FILE_EXPLORER            0

#define LV_USE_PRIVATE_API              0
#define LV_ENABLE_GLOBAL_CUSTOM         0
#define LV_USE_ASSERT                   0
#define LV_USE_ASSERT_MALLOC            0
#define LV_USE_ASSERT_NULL              0
#define LV_USE_ASSERT_STYLE             0
#define LV_USE_ASSERT_MEM_INTEGRITY     0
#define LV_USE_ASSERT_OBJ               0
#define LV_DISABLE_ASSERT_HANDLER_INCLUDE_WARNING 0
#define LV_ASSERT_USE_CUSTOM_INCLUDE    0
#define LV_USE_CHECK_ARG                0

/* 3. Force 4-byte alignment on LVGL internal pools/arrays under -Os */
#define LV_BIG_ENDIAN_SYSTEM            0
#define LV_ATTRIBUTE_MEM_ALIGN          __attribute__((aligned(4)))
#define LV_ATTRIBUTE_USE_CUSTOM_INCLUDE 0

#define LV_BUILD_EXAMPLES               0
#define LV_BUILD_DEMOS                  0

#endif /* LV_CONF_H */
#endif