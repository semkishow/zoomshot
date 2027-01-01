#ifndef ZOOMSHOT_H_
#define ZOOMSHOT_H_

#include "config.h"
#include <raylib.h>
#include <stdio.h>

typedef struct _GMainLoop GMainLoop; // NOLINT

typedef enum
{
    Mode_Screenshot,
    Mode_Zoom,
} Mode;

typedef enum
{
    Tool_Select,
    Tool_Move,
    Tool_Pencil,
    Tool_Eraser,
    Tool_Rectangle,
    Tool_Frame,
    Tool_Ellipse,
    Tool_Disc,
    Tool_Laser_Pointer,
    Tool_Pixelate,
    Tool_Color_Picker,
    Tool_Line,
    Tool_Arrow,
    Tool_Bucket,
    Tool_Number,
    Tool_Grid,
} Tool;

typedef enum
{
    Select_State_Resize,
    Select_State_Move,
} Select_State;

typedef struct
{
#if CAPTURE_METHOD == CAPTURE_METHOD_PORTAL
    GMainLoop* startup_loop;
#endif
    Texture screenshot;

    bool loop;
    Mode mode;
    Camera2D camera;
    Vector2 last_mouse_pos;
    float tool_resize_timer;
    int palette_idx;
    float palette_timer;
    int palette_idx2;
    float palette_timer2;
    Tool tool;
    float info_overlay_timer;
    Vector2 tool_start;
    float tool_thickness;
    float number_font_size;
    Color tool_color;
    Color tool_color2;
    Rectangle selection;
    Select_State select_state;
    size_t pixelate_seed;
    float color_picker_timer;
    int number;
    int grid_rows;
    int grid_cols;

    RenderTexture2D canvas;
    RenderTexture2D overlay;
    RenderTexture2D mask;

    Image history[MAX_UNDO];
    size_t history_count;
    size_t history_top;
    size_t history_head;
} State;

#define CHECK_NULL(val)                                                                            \
    do                                                                                             \
    {                                                                                              \
        if (!(val))                                                                                \
        {                                                                                          \
            nob_log(NOB_ERROR, #val " is NULL\n");                                                 \
            return false;                                                                          \
        }                                                                                          \
    } while (0)

#define MAX_COLOR 255

Rectangle fix_rec(Rectangle rec);

#endif // ZOOMSHOT_H_
