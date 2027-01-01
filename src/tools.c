#include "tools.h"
#include "config.h"
#include "nob.h"
#include "zoomshot.h"
#include <math.h>
#include <raylib.h>
#include <raymath.h>
#include <stddef.h>
#include <stdlib.h>

bool save_action(State* state)
{
    CHECK_NULL(state);

    state->history_head = (state->history_head + 1) % MAX_UNDO;

    if (state->history[state->history_head].data != NULL)
    {
        UnloadImage(state->history[state->history_head]);
    }

    state->history[state->history_head] = LoadImageFromTexture(state->canvas.texture);

    if (state->history_count < MAX_UNDO) state->history_count++;
    state->history_top = state->history_count;

    return true;
}

bool undo(State* state)
{
    CHECK_NULL(state);

    if (state->history_count <= 1) return true;
    state->history_head = (state->history_head - 1 + MAX_UNDO) % MAX_UNDO;
    state->history_count--;
    UpdateTexture(state->canvas.texture, state->history[state->history_head].data);

    return true;
}

bool redo(State* state)
{
    CHECK_NULL(state);

    if (state->history_count >= state->history_top) return true;
    state->history_head = (state->history_head + 1) % MAX_UNDO;
    state->history_count++;
    UpdateTexture(state->canvas.texture, state->history[state->history_head].data);

    return true;
}

bool zoom_tool(State* state)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);
    float wheel = GetMouseWheelMove();

    state->camera.target = mouse_world_pos;
    state->camera.offset = mouse_pos;
    state->camera.zoom *= powf(MOUSE_WHEEL_SENSITIVITY, wheel);
    if (state->camera.zoom < MIN_ZOOM) state->camera.zoom = MIN_ZOOM;

    return true;
}

bool move_tool(State* state)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();

    Vector2 delta = Vector2Subtract(mouse_pos, state->last_mouse_pos);
    state->camera.target.x -= delta.x / state->camera.zoom;
    state->camera.target.y -= delta.y / state->camera.zoom;

    return true;
}

bool pencil_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);
    Vector2 last_world_mouse = GetScreenToWorld2D(state->last_mouse_pos, state->camera);

    BeginTextureMode(state->canvas);

    DrawCircleV(last_world_mouse, state->tool_thickness / 2, color);
    DrawLineEx(last_world_mouse, current_world_mouse, state->tool_thickness, color);
    DrawCircleV(current_world_mouse, state->tool_thickness / 2, color);

    EndTextureMode();

    return true;
}

bool eraser_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);
    Vector2 last_world_mouse = GetScreenToWorld2D(state->last_mouse_pos, state->camera);

    Color eraser_color = (Color){MAX_COLOR, MAX_COLOR, MAX_COLOR, 0};
    BeginTextureMode(state->canvas);
    BeginBlendMode(BLEND_SUBTRACT_COLORS);
    DrawCircleV(last_world_mouse, state->tool_thickness / 2, eraser_color);
    DrawLineEx(last_world_mouse, current_world_mouse, state->tool_thickness, eraser_color);
    DrawCircleV(current_world_mouse, state->tool_thickness / 2, eraser_color);
    EndBlendMode();
    EndTextureMode();

    BeginMode2D(state->camera);
    DrawCircleLinesV(current_world_mouse, state->tool_thickness / 2, color);
    EndMode2D();

    return true;
}

bool rectangle_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle rec = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    rec = fix_rec(rec);
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        rec.width = fmaxf(rec.width, rec.height);
        rec.height = fmaxf(rec.width, rec.height);
    }
    DrawRectangleRec(rec, color);

    EndTextureMode();

    return true;
}

bool frame_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle rec = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    rec = fix_rec(rec);
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        rec.width = fmaxf(rec.width, rec.height);
        rec.height = fmaxf(rec.width, rec.height);
    }
    DrawRectangleLinesEx(rec, state->tool_thickness, color);

    EndTextureMode();

    return true;
}

bool ellipse_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle rec = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    rec = fix_rec(rec);
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        rec.width = fmaxf(rec.width, rec.height);
        rec.height = fmaxf(rec.width, rec.height);
    }
    DrawEllipse((int)(rec.x + rec.width / 2), (int)(rec.y + rec.height / 2), rec.width / 2,
                rec.height / 2, color);

    EndTextureMode();

    return true;
}

bool disc_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle rec = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    rec = fix_rec(rec);
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        rec.width = fmaxf(rec.width, rec.height);
        rec.height = fmaxf(rec.width, rec.height);
    }
    DrawEllipseLinesEx(
        (Vector2){
            rec.x + rec.width / 2,
            rec.y + rec.height / 2,
        },
        rec.width / 2, rec.height / 2, state->tool_thickness, color);

    EndTextureMode();

    return true;
}

bool laser_pointer_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);
    Vector2 last_world_mouse = GetScreenToWorld2D(state->last_mouse_pos, state->camera);

    BeginMode2D(state->camera);

    DrawCircleV(last_world_mouse, state->tool_thickness / 2, color);
    DrawLineEx(last_world_mouse, current_world_mouse, state->tool_thickness, color);
    DrawCircleV(current_world_mouse, state->tool_thickness / 2, color);

    EndMode2D();

    return true;
}

bool pixelate_tool(State* state)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle selection = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    selection = fix_rec(selection);
    srand(state->pixelate_seed);
    for (float y = selection.y; y < selection.y + selection.height; y += PIXELATE_SIZE)
    {
        float height = PIXELATE_SIZE;
        if (y + height > selection.y + selection.height)
            height = selection.y + selection.height - y;
        for (float x = selection.x; x < selection.x + selection.width; x += PIXELATE_SIZE)
        {
            float width = PIXELATE_SIZE;
            if (x + width > selection.x + selection.width)
                width = selection.x + selection.width - x;

            Rectangle rec = fix_rec((Rectangle){x, y, width, height});
            const int MAX_PIXELATE_COLOR_VALUE = 100;
            int color = rand() % MAX_PIXELATE_COLOR_VALUE;
            DrawRectangleRec(rec, (Color){color, color, color, MAX_COLOR});
        }
    }

    EndTextureMode();

    return true;
}

bool color_picker_tool(State* state)
{
    CHECK_NULL(state);

    if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT) || IsMouseButtonPressed(MOUSE_BUTTON_RIGHT))
    {
        Color* color =
            (int)IsMouseButtonPressed(MOUSE_BUTTON_LEFT) ? &state->tool_color : &state->tool_color2;

        Image image = LoadImageFromScreen();

        Vector2 mouse_pos = GetMousePosition();

        *color = GetImageColor(image, (int)mouse_pos.x, (int)mouse_pos.y);

        UnloadImage(image);
    }

    return true;
}

static Vector2 clamp_end_angle(Vector2 start, Vector2 end)
{
    Vector2 delta = Vector2Subtract(end, start);
    float angle = Vector2Angle((Vector2){0, -1}, Vector2Normalize(delta));

    const float FLOOR_RATIO = 2 * PI / 8;
    angle = floorf((angle + FLOOR_RATIO / 2) / FLOOR_RATIO) * FLOOR_RATIO;

    return Vector2Add(start, Vector2Rotate((Vector2){0, -Vector2Length(delta)}, angle));
}

bool line_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);

    Vector2 end = current_world_mouse;

    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        end = clamp_end_angle(state->tool_start, end);
    }

    BeginTextureMode(state->overlay);

    DrawCircleV(state->tool_start, state->tool_thickness / 2, color);
    DrawLineEx(state->tool_start, end, state->tool_thickness, color);
    DrawCircleV(end, state->tool_thickness / 2, color);

    EndTextureMode();

    return true;
}

bool arrow_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);

    Vector2 end = current_world_mouse;

    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        end = clamp_end_angle(state->tool_start, end);
    }

    BeginTextureMode(state->overlay);

    DrawCircleV(state->tool_start, state->tool_thickness / 2, color);
    DrawLineEx(state->tool_start, end, state->tool_thickness, color);
    DrawCircleV(end, state->tool_thickness / 2, color);

#if ARROW_INVERT
    Vector2 arrow_pivot = state->tool_start;
    float start_angle = 0;
#else
    Vector2 arrow_pivot = end;
    float start_angle = PI;
#endif

    float arrow_length =
        fminf(ARROW_LENGTH, Vector2Length(Vector2Subtract(end, state->tool_start)));
    Vector2 arrow_base =
        Vector2Scale(Vector2Normalize(Vector2Subtract(end, state->tool_start)), arrow_length);

    Vector2 arrow1 = Vector2Add(Vector2Rotate(arrow_base, start_angle - ARROW_ANGLE), arrow_pivot);
    DrawCircleV(arrow1, state->tool_thickness / 2, color);
    DrawLineEx(arrow1, arrow_pivot, state->tool_thickness, color);

    Vector2 arrow2 = Vector2Add(Vector2Rotate(arrow_base, start_angle + ARROW_ANGLE), arrow_pivot);
    DrawCircleV(arrow2, state->tool_thickness / 2, color);
    DrawLineEx(arrow2, arrow_pivot, state->tool_thickness, color);

    EndTextureMode();

    return true;
}

typedef struct
{
    int x, y;
} IntVec2;

typedef struct
{
    IntVec2* items;
    size_t count;
    size_t capacity;
} IntPoints;

static bool bucket_fill(State* state, Color color, Image* image, int x, int y)
{
    CHECK_NULL(state);
    CHECK_NULL(image);

    IntPoints points = {0};
    size_t offset = 0;

    Color start_color = GetImageColor(*image, x, y);

    if (ColorIsEqual(start_color, color)) return true;

    nob_da_append(&points, ((IntVec2){x, y}));

    const IntVec2 DIRECTIONS[] = {{-1, 0}, {1, 0}, {0, -1}, {0, 1}};
    while (offset < points.count)
    {
        IntVec2 point = points.items[offset];
        offset++;

        if (!ColorIsEqual(GetImageColor(*image, point.x, point.y), start_color)) continue;

        ImageDrawPixel(image, point.x, point.y, color);

        for (size_t i = 0; i < NOB_ARRAY_LEN(DIRECTIONS); i++)
        {
            int nx = point.x + DIRECTIONS[i].x;
            int ny = point.y + DIRECTIONS[i].y;
            if (nx < 0 || nx >= image->width || ny < 0 || ny >= image->height) continue;

            nob_da_append(&points, ((IntVec2){nx, ny}));
        }
    }

    NOB_FREE(points.items);

    return true;
}

bool bucket_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);

    Image image = LoadImageFromTexture(state->canvas.texture);
    ImageFlipVertical(&image);

    bucket_fill(state, color, &image, (int)current_world_mouse.x, (int)current_world_mouse.y);

    Texture texture = LoadTextureFromImage(image);

    BeginTextureMode(state->overlay);
    DrawTexture(texture, 0, 0, WHITE);
    EndTextureMode();

    UnloadTexture(texture);
    UnloadImage(image);

    return true;
}

bool number_tool(State* state, Color color, bool overlay)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 current_world_mouse = GetScreenToWorld2D(mouse_pos, state->camera);

    const char* label = TextFormat("%d", state->number);
    int width = MeasureText(label, (int)state->number_font_size);

    if (overlay && IsKeyDown(KEY_LEFT_SHIFT)) color.a /= 2;

    if (!overlay) BeginTextureMode(state->overlay);
    DrawText(label, (int)(current_world_mouse.x - (float)width / 2),
             (int)(current_world_mouse.y - state->number_font_size / 2),
             (int)state->number_font_size, color);
    if (!overlay) EndTextureMode();

    return true;
}

bool grid_tool(State* state, Color color)
{
    CHECK_NULL(state);

    Vector2 mouse_pos = GetMousePosition();
    Vector2 mouse_world_pos = GetScreenToWorld2D(mouse_pos, state->camera);

    BeginTextureMode(state->overlay);

    Rectangle rec = {
        state->tool_start.x,
        state->tool_start.y,
        mouse_world_pos.x - state->tool_start.x,
        mouse_world_pos.y - state->tool_start.y,
    };
    rec = fix_rec(rec);
    if (IsKeyDown(KEY_LEFT_SHIFT))
    {
        if (IsKeyDown(KEY_LEFT_CONTROL))
        {
            rec.width /= (float)state->grid_cols;
            rec.height /= (float)state->grid_rows;
        }
        rec.width = fmaxf(rec.width, rec.height);
        rec.height = fmaxf(rec.width, rec.height);
        if (IsKeyDown(KEY_LEFT_CONTROL))
        {
            rec.width *= (float)state->grid_cols;
            rec.height *= (float)state->grid_rows;
        }
    }
    for (int y = 0; y < state->grid_rows; y++)
    {
        for (int x = 0; x < state->grid_cols; x++)
        {
            Rectangle draw_rec = rec;
            draw_rec.width /= (float)state->grid_cols;
            draw_rec.height /= (float)state->grid_rows;
            draw_rec.x +=
                draw_rec.width * (float)x - state->tool_thickness / (float)state->grid_cols;
            draw_rec.y +=
                draw_rec.height * (float)y - state->tool_thickness / (float)state->grid_rows;
            draw_rec.width += state->tool_thickness / (float)state->grid_cols;
            draw_rec.height += state->tool_thickness / (float)state->grid_rows;
            DrawRectangleLinesEx(draw_rec, state->tool_thickness, color);
        }
    }

    EndTextureMode();

    return true;
}
