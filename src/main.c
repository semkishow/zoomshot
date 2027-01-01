#define NOB_IMPLEMENTATION
#include "config.h"
#include "screenshot.h"
#include "tools.h"
#include "zoomshot.h"
#include <math.h>
#include <nob.h>
#include <raylib.h>
#include <raymath.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if CAPTURE_METHOD == CAPTURE_METHOD_PORTAL
#include <glib.h>
#endif

static const Color PALETTE[] = {
    BLACK,     WHITE,    RED,      GREEN,  BLUE,       YELLOW, MAGENTA, SKYBLUE,
    LIGHTGRAY, GRAY,     DARKGRAY, GOLD,   ORANGE,     PINK,   MAROON,  LIME,
    DARKGREEN, DARKBLUE, PURPLE,   VIOLET, DARKPURPLE, BEIGE,  BROWN,   DARKBROWN,
};
#define PALETTE_SIZE (sizeof(PALETTE) / sizeof(PALETTE[0]))

static bool reset_camera(State* state)
{
    CHECK_NULL(state);

    state->camera = (Camera2D){0};
    switch (state->mode)
    {
    case Mode_Screenshot:
        state->camera.zoom = 1.0F;
        break;
    case Mode_Zoom:
    {
        // Wait for GetMousePosition
        while (Vector2Equals(GetMousePosition(), (Vector2){0, 0}))
        {
            BeginDrawing();
            ClearBackground(BLANK);
            DrawTexture(state->screenshot, 0, 0, WHITE);
            EndDrawing();
        }

        Vector2 mouse_pos = GetMousePosition();
        state->camera.target = mouse_pos;
        state->camera.offset = mouse_pos;
        state->camera.zoom = INITIAL_ZOOM;
    }
    break;
    }

    return true;
}

static const char* get_tool_string(Tool tool)
{
    switch (tool)
    {
    case Tool_Select:
        return "select";
    case Tool_Move:
        return "move";
    case Tool_Pencil:
        return "pencil";
    case Tool_Eraser:
        return "eraser";
    case Tool_Rectangle:
        return "rectangle";
    case Tool_Frame:
        return "frame";
    case Tool_Ellipse:
        return "ellipse";
    case Tool_Disc:
        return "disc";
    case Tool_Laser_Pointer:
        return "laser pointer";
    case Tool_Pixelate:
        return "pixelate";
    case Tool_Color_Picker:
        return "color picker";
    case Tool_Line:
        return "line";
    case Tool_Arrow:
        return "arrow";
    case Tool_Bucket:
        return "bucket";
    case Tool_Number:
        return "number";
    case Tool_Grid:
        return "grid";
    }
    return "";
}

static bool change_tool(State* state, Tool tool)
{
    CHECK_NULL(state);

    state->tool = tool;
    state->info_overlay_timer = POPUP_DURATION;

    return true;
}

static bool screenshot_mode(State* state)
{
    CHECK_NULL(state);

    state->mode = Mode_Screenshot;
    change_tool(state, Tool_Select);
    reset_camera(state);

    return true;
}

static bool zoom_mode(State* state)
{
    CHECK_NULL(state);

    state->mode = Mode_Zoom;
    change_tool(state, Tool_Move);
    reset_camera(state);

    return true;
}

static State state_new()
{
    State state = {0};
#if CAPTURE_METHOD == CAPTURE_METHOD_PORTAL
    state.startup_loop = g_main_loop_new(NULL, FALSE);
#endif
    state.loop = true;
    state.palette_idx = DEFAULT_PALETTE_COLOR_IDX;
    state.palette_idx2 = DEFAULT_PALETTE_COLOR_IDX2;
    state.tool_thickness = INITIAL_THICKNESS;
    state.number_font_size = DEFAULT_NUMBER_FONT_SIZE;
    state.tool_color = PALETTE[state.palette_idx];
    state.tool_color2 = PALETTE[state.palette_idx2];
    state.pixelate_seed = time(0);
    screenshot_mode(&state);
    state.info_overlay_timer = 0;
    state.number = 1;
    state.grid_rows = 2;
    state.grid_cols = 2;
    return state;
}

Rectangle fix_rec(Rectangle rec)
{
    if (rec.width < 0)
    {
        rec.x += rec.width;
        rec.width *= -1;
    }
    if (rec.height < 0)
    {
        rec.y += rec.height;
        rec.height *= -1;
    }
    return rec;
}

static Color invert_color(Color color)
{
    return (Color){
        MAX_COLOR - color.r,
        MAX_COLOR - color.g,
        MAX_COLOR - color.b,
        color.a,
    };
}

static bool process_input(State* state)
{
    CHECK_NULL(state);

    if (IsMouseButtonReleased(MOUSE_BUTTON_LEFT) || IsMouseButtonReleased(MOUSE_BUTTON_RIGHT))
    {
        BeginTextureMode(state->canvas);
        DrawTextureRec(state->overlay.texture,
                       (Rectangle){
                           0,
                           0,
                           (float)state->overlay.texture.width,
                           -(float)state->overlay.texture.height,
                       },
                       (Vector2){0, 0}, WHITE);
        EndTextureMode();
        save_action(state);

        if (state->tool == Tool_Number && !IsKeyDown(KEY_LEFT_SHIFT)) state->number++;
    }

    BeginTextureMode(state->overlay);
    ClearBackground(BLANK);
    EndTextureMode();

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    float wheel = GetMouseWheelMove();
    if (state->tool != Tool_Grid || !IsKeyDown(KEY_LEFT_CONTROL))
    {
        if (wheel != 0.0F) zoom_tool(state);
    }

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        state->tool_start.x = mouse_world_pos.x;
        state->tool_start.y = mouse_world_pos.y;
        if (state->tool == Tool_Select)
        {
            if (CheckCollisionPointRec(mouse_world_pos, fix_rec(state->selection)))
            {
                state->select_state = Select_State_Move;
            }
            else
            {
                state->select_state = Select_State_Resize;
                state->selection = (Rectangle){mouse_world_pos.x, mouse_world_pos.y, 0, 0};
            }
        }
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_LEFT) || IsMouseButtonDown(MOUSE_BUTTON_RIGHT))
    {
        Color color =
            (int)IsMouseButtonDown(MOUSE_BUTTON_LEFT) ? state->tool_color : state->tool_color2;

        switch (state->tool)
        {
        case Tool_Select:
            if (IsKeyDown(KEY_LEFT_SHIFT))
            {
                move_tool(state);
            }
            else
            {
                switch (state->select_state)
                {
                case Select_State_Resize:
                    state->selection.width = mouse_world_pos.x - state->selection.x;
                    state->selection.height = mouse_world_pos.y - state->selection.y;
                    break;
                case Select_State_Move:
                {
                    Vector2 delta = Vector2Subtract(
                        mouse_world_pos, GetScreenToWorld2D(state->last_mouse_pos, state->camera));
                    state->selection.x += delta.x;
                    state->selection.y += delta.y;
                }
                break;
                }
            }
            break;
        case Tool_Move:
            move_tool(state);
            break;
        case Tool_Pencil:
            pencil_tool(state, color);
            break;
        case Tool_Eraser:
            eraser_tool(state, color);
            break;
        case Tool_Rectangle:
            rectangle_tool(state, color);
            break;
        case Tool_Frame:
            frame_tool(state, color);
            break;
        case Tool_Ellipse:
            ellipse_tool(state, color);
            break;
        case Tool_Disc:
            disc_tool(state, color);
            break;
        case Tool_Laser_Pointer:
            laser_pointer_tool(state, color);
            break;
        case Tool_Pixelate:
            pixelate_tool(state);
            break;
        case Tool_Color_Picker:
            color_picker_tool(state);
            break;
        case Tool_Line:
            line_tool(state, color);
            break;
        case Tool_Arrow:
            arrow_tool(state, color);
            break;
        case Tool_Bucket:
            bucket_tool(state, color);
            break;
        case Tool_Number:
            number_tool(state, color, false);
            break;
        case Tool_Grid:
            grid_tool(state, color);
            break;
        }
    }

    if (IsMouseButtonDown(MOUSE_BUTTON_MIDDLE)) move_tool(state);

    if (IsKeyDown(KEY_LEFT_CONTROL))
    {
        if (IsKeyPressed(KEY_Z))
        {
            if (IsKeyDown(KEY_LEFT_SHIFT))
                redo(state);
            else
                undo(state);
        }
        if (state->mode == Mode_Screenshot && IsKeyPressed(KEY_S))
        {
            Image screenshot = take_screenshot(state);
            save_screenshot(screenshot);
            UnloadImage(screenshot);
        }
        if (state->mode == Mode_Screenshot && IsKeyPressed(KEY_C))
        {
            Image screenshot = take_screenshot(state);
            copy_image(screenshot);
            UnloadImage(screenshot);
        }

        int* palette_idx = NULL;
        float* palette_timer = NULL;
        Color* tool_color = NULL;
        if (IsKeyDown(KEY_LEFT_SHIFT))
        {
            palette_idx = &state->palette_idx2;
            palette_timer = &state->palette_timer2;
            tool_color = &state->tool_color2;
        }
        else
        {
            palette_idx = &state->palette_idx;
            palette_timer = &state->palette_timer;
            tool_color = &state->tool_color;
        }
        if (IsKeyPressed(KEY_LEFT_BRACKET) || IsKeyPressed(KEY_Q))
        {
            (*palette_idx)--;
            if (*palette_idx < 0) *palette_idx = 0;
            *tool_color = PALETTE[*palette_idx];
            *palette_timer = POPUP_DURATION;
        }
        if (IsKeyPressed(KEY_RIGHT_BRACKET) || IsKeyPressed(KEY_W))
        {
            (*palette_idx)++;
            if (*palette_idx >= (int)PALETTE_SIZE) *palette_idx = PALETTE_SIZE - 1;
            *tool_color = PALETTE[*palette_idx];
            *palette_timer = POPUP_DURATION;
        }
        if (state->tool == Tool_Grid)
        {
            if (IsKeyDown(KEY_LEFT_ALT))
            {
                if (wheel > 0)
                    state->grid_rows++;
                else if (wheel < 0)
                    state->grid_rows--;
                if (state->grid_rows < 1) state->grid_rows = 1;
            }
            else
            {
                if (wheel > 0)
                    state->grid_cols++;
                else if (wheel < 0)
                    state->grid_cols--;
                if (state->grid_cols < 1) state->grid_cols = 1;
            }
        }
    }
    else
    {
        if (IsKeyPressed(RESET_KEY))
        {
            reset_camera(state);
            state->camera.zoom = 1.0F;
            state->tool_thickness = INITIAL_THICKNESS;
            state->number_font_size = DEFAULT_NUMBER_FONT_SIZE;
            state->tool_resize_timer = POPUP_DURATION;
            state->number = 1;
            state->grid_rows = 2;
            state->grid_cols = 2;
        }
        if (IsKeyPressed(SCREENSHOT_MODE_KEY))
        {
            state->mode = Mode_Screenshot;
            if (state->tool == Tool_Move) change_tool(state, Tool_Select);
        }
        if (IsKeyPressed(ZOOM_MODE_KEY))
        {
            state->mode = Mode_Zoom;
            if (state->tool == Tool_Select) change_tool(state, Tool_Move);
        }
        if (IsKeyPressed(SELECT_TOOL_KEY))
        {
            state->mode = Mode_Screenshot;
            change_tool(state, Tool_Select);
        }
        if (IsKeyPressed(MOVE_TOOL_KEY)) change_tool(state, Tool_Move);
        if (IsKeyPressed(PENCIL_TOOL_KEY)) change_tool(state, Tool_Pencil);
        if (IsKeyPressed(ERASER_TOOL_KEY)) change_tool(state, Tool_Eraser);
        if (IsKeyPressed(RECTANGLE_TOOL_KEY)) change_tool(state, Tool_Rectangle);
        if (IsKeyPressed(FRAME_TOOL_KEY)) change_tool(state, Tool_Frame);
        if (IsKeyPressed(ELLIPSE_TOOL_KEY)) change_tool(state, Tool_Ellipse);
        if (IsKeyPressed(DISC_TOOL_KEY)) change_tool(state, Tool_Disc);
        if (IsKeyPressed(LASER_POINTER_TOOL_KEY)) change_tool(state, Tool_Laser_Pointer);
        if (IsKeyPressed(PIXELATE_TOOL_KEY)) change_tool(state, Tool_Pixelate);
        if (IsKeyPressed(COLOR_PICKER_TOOL_KEY)) change_tool(state, Tool_Color_Picker);
        if (IsKeyPressed(LINE_TOOL_KEY)) change_tool(state, Tool_Line);
        if (IsKeyPressed(ARROW_TOOL_KEY)) change_tool(state, Tool_Arrow);
        if (IsKeyPressed(BUCKET_TOOL_KEY)) change_tool(state, Tool_Bucket);
        if (IsKeyPressed(NUMBER_TOOL_KEY)) change_tool(state, Tool_Number);
        if (IsKeyPressed(GRID_TOOL_KEY)) change_tool(state, Tool_Grid);
        if (IsKeyDown(DECREASE_TOOL_THICKNESS_KEY))
        {
            if (state->tool == Tool_Number)
            {
                state->number_font_size -= NUMBER_FONT_SIZE_SPEED * GetFrameTime();
                state->number_font_size = fmaxf(MIN_NUMBER_FONT_SIZE, state->number_font_size);
                state->tool_resize_timer = POPUP_DURATION;
            }
            else
            {
                state->tool_thickness -= THICKNESS_SPEED * GetFrameTime();
                state->tool_thickness = fmaxf(MIN_THICKNESS, state->tool_thickness);
                state->tool_resize_timer = POPUP_DURATION;
            }
        }
        if (IsKeyDown(INCREASE_TOOL_THICKNESS_KEY))
        {
            if (state->tool == Tool_Number)
            {
                state->number_font_size += NUMBER_FONT_SIZE_SPEED * GetFrameTime();
                state->number_font_size = fminf(MAX_NUMBER_FONT_SIZE, state->number_font_size);
                state->tool_resize_timer = POPUP_DURATION;
            }
            else
            {
                state->tool_thickness += THICKNESS_SPEED * GetFrameTime();
                state->tool_thickness = fminf(MAX_THICKNESS, state->tool_thickness);
                state->tool_resize_timer = POPUP_DURATION;
            }
        }
        if (IsKeyPressed(NUMBER_DECREASE_KEY)) state->number--;
        if (IsKeyPressed(NUMBER_INCREASE_KEY)) state->number++;
        if (state->mode == Mode_Screenshot && IsKeyPressed(ACCEPT_KEY))
        {
            Image screenshot = take_screenshot(state);
            save_screenshot(screenshot);
            copy_image(screenshot);
            UnloadImage(screenshot);
            state->loop = false;
        }
    }

    return true;
}

static bool draw_color_palette(int palette_idx, bool right)
{
    Rectangle bg_rec = (Rectangle){
        0,
        0,
        PADDING * 2 + FONT_SIZE * 2,
        PADDING + (FONT_SIZE + PADDING) * (int)(PALETTE_SIZE + 1 - palette_idx),
    };
    if (right) bg_rec.x = (float)GetRenderWidth() - bg_rec.width;
    if (palette_idx == 0) bg_rec.y += FONT_SIZE + PADDING;
    DrawRectangleRec(bg_rec, GRAY);

    float x = bg_rec.x + PADDING;
    float y = bg_rec.y + PADDING;
    for (int i = palette_idx - 1; i < (int)PALETTE_SIZE; i++)
    {
        if (i < 0) continue;

        Rectangle rec = (Rectangle){x, y, FONT_SIZE * 2, FONT_SIZE};
        DrawRectangleRec(rec, PALETTE[i]);
        if (i == palette_idx)
        {
            Vector2 vec1 = (Vector2){x + rec.width + PADDING, y + rec.height / 2};
            if (right) vec1.x = x - PADDING;

            Vector2 vec2 = vec1;
            if (right)
                vec2.x -= rec.height;
            else
                vec2.x += rec.height;
            vec2.y += rec.height / 2;

            Vector2 vec3 = vec1;
            if (right)
                vec3.x -= rec.height;
            else
                vec3.x += rec.height;
            vec3.y -= rec.height / 2;

            if (right)
                DrawTriangleLinesEx(vec3, vec2, vec1, 2, RAYWHITE);
            else
                DrawTriangleLinesEx(vec1, vec2, vec3, 2, RAYWHITE);
        }

        y += FONT_SIZE + PADDING;
    }

    return true;
}

static bool draw_info_overlay(State* state)
{
    CHECK_NULL(state);

    Vector2 v1 = (Vector2){0, (float)GetRenderHeight() - FONT_SIZE};
    Vector2 v2 = v1;
    v2.x += FONT_SIZE;
    Vector2 v3 = v2;
    v3.y += FONT_SIZE;
    Vector2 v4 = v3;
    v4.x -= FONT_SIZE;
    DrawTriangle(v4, v2, v1, state->tool_color);
    DrawTriangle(v4, v3, v2, state->tool_color2);

    const char* label = get_tool_string(state->tool);
    DrawText(label, FONT_SIZE + PADDING, GetRenderHeight() - FONT_SIZE, FONT_SIZE, WHITE);

#if INFO_SHOW_CANVAS_SIZE
    label = TextFormat("%dx%d", state->canvas.texture.width, state->canvas.texture.height);
    int width = MeasureText(label, FONT_SIZE);
    DrawText(label, GetRenderWidth() - width, GetRenderHeight() - FONT_SIZE, FONT_SIZE, WHITE);
#endif

    return true;
}

static void usage(const char* program)
{
    printf("Usage: %s [OPTION...]\n", program);
    printf("A simple zoomer/screenshotter app for Linux.\n");
    printf("\n");
    printf("-h, --help          Print this help message\n");
    printf("-s, --screenshot    Start in the screenshot mode (default)\n");
    printf("-z, --zoom          Start in the zoom mode\n");
}

int main(int argc, char* argv[])
{
    State state = state_new();

    unsigned int flags = 0;
    flags |= FLAG_VSYNC_HINT;
    flags |= FLAG_FULLSCREEN_MODE;
    flags |= FLAG_WINDOW_UNDECORATED;
    SetConfigFlags(flags);

    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "zoomshot");
    SetExitKey(REJECT_KEY);

    get_screen(&state);

    state.canvas = LoadRenderTexture(state.screenshot.width, state.screenshot.height);
    state.overlay = LoadRenderTexture(state.screenshot.width, state.screenshot.height);
    state.mask = LoadRenderTexture(state.screenshot.width, state.screenshot.height);
    save_action(&state);

    SetWindowState(FLAG_VSYNC_HINT);

    const char* program = nob_shift_args(&argc, &argv);
    while (argc)
    {
        const char* flag = nob_shift_args(&argc, &argv);
        if (strcmp(flag, "-h") == 0 || strcmp(flag, "--help") == 0)
        {
            usage(program);
            exit(0);
        }
        else if (strcmp(flag, "-s") == 0 || strcmp(flag, "--screenshot") == 0)
        {
            screenshot_mode(&state);
        }
        else if (strcmp(flag, "-z") == 0 || strcmp(flag, "--zoom") == 0)
        {
            zoom_mode(&state);
        }
        else
        {
            printf("Unknown flag: %s\n", flag);
            printf("\n");
            usage(program);
            exit(0);
        }
    }

    while (!WindowShouldClose() && state.loop)
    {
        Vector2 mouse_pos = GetMousePosition();
        Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state.camera);

        BeginDrawing();

        ClearBackground(BLACK);

        BeginTextureMode(state.mask);
        ClearBackground(BLANK);
        EndTextureMode();

        BeginMode2D(state.camera);

        DrawTexture(state.screenshot, 0, 0, WHITE);

        DrawTextureRec(state.canvas.texture,
                       (Rectangle){
                           0,
                           0,
                           (float)state.canvas.texture.width,
                           (float)-state.canvas.texture.height,
                       },
                       (Vector2){0, 0}, WHITE);

        DrawTextureRec(state.overlay.texture,
                       (Rectangle){
                           0,
                           0,
                           (float)state.overlay.texture.width,
                           (float)-state.overlay.texture.height,
                       },
                       (Vector2){0, 0}, WHITE);

        if (state.tool == Tool_Number) number_tool(&state, state.tool_color, true);

        EndMode2D();

        process_input(&state);

        if (state.mode == Mode_Screenshot)
        {
            BeginTextureMode(state.mask);

            DrawRectangle(0, 0, state.mask.texture.width, state.mask.texture.height,
                          SELECTION_COLOR);

            BeginBlendMode(BLEND_SUBTRACT_COLORS);
            DrawRectangleRec(fix_rec(state.selection), (Color){MAX_COLOR, MAX_COLOR, MAX_COLOR, 0});
            EndBlendMode();

            EndTextureMode();
        }

        state.last_mouse_pos = mouse_pos;

        BeginMode2D(state.camera);

        DrawTextureRec(state.mask.texture,
                       (Rectangle){
                           0,
                           0,
                           (float)state.mask.texture.width,
                           (float)-state.mask.texture.height,
                       },
                       (Vector2){0, 0}, WHITE);

        EndMode2D();

        if (state.palette_timer > 0)
        {
            draw_color_palette(state.palette_idx, false);
            state.palette_timer -= fminf(MAX_TIMER_STEP, GetFrameTime());
        }
        if (state.palette_timer2 > 0)
        {
            draw_color_palette(state.palette_idx2, true);
            state.palette_timer2 -= fminf(MAX_TIMER_STEP, GetFrameTime());
        }

#if INFO_TYPE == INFO_TYPE_POPUP
        if (state.info_overlay_timer > 0)
        {
            draw_info_overlay(&state);
            state.info_overlay_timer -= fminf(MAX_TIMER_STEP, GetFrameTime());
        }
#else
        draw_info_overlay(&state);
#endif

        if (state.tool == Tool_Color_Picker)
        {
            const char* label = NULL;
            if (state.color_picker_timer > 0)
            {
                label = "Copied!";
                state.color_picker_timer -= fminf(MAX_TIMER_STEP, GetFrameTime());
            }
            else
            {
                label = TextFormat("#%06x", ColorToInt(state.tool_color));
            }
            Rectangle copy_button = {0, 0, 0, FONT_SIZE};
            copy_button.width = (float)MeasureText(label, (int)copy_button.height);

            if (state.color_picker_timer <= 0 && CheckCollisionPointRec(mouse_pos, copy_button))
            {
                SetClipboardText(label);
                state.color_picker_timer = POPUP_DURATION;
            }

            DrawRectangleRec(copy_button, state.tool_color);
            DrawText(label, 0, 0, (int)copy_button.height, invert_color(state.tool_color));
        }

        if (state.tool_resize_timer > 0)
        {
            if (state.tool != Tool_Number)
            {
                BeginMode2D(state.camera);
                DrawCircleLinesV(mouse_world_pos, state.tool_thickness / 2, state.tool_color);
                EndMode2D();
            }

            if (state.tool == Tool_Number)
            {
                const char* label = TextFormat("Font size: %.1f", state.number_font_size);
                DrawText(label, 0, 0, FONT_SIZE, WHITE);
            }
            else
            {
                const char* label = TextFormat("Tool thickness: %.1f", state.tool_thickness);
                DrawText(label, 0, 0, FONT_SIZE, WHITE);
            }

            state.tool_resize_timer -= fminf(MAX_TIMER_STEP, GetFrameTime());
        }

        EndDrawing();
    }

    CloseWindow();

    return 0;
}
