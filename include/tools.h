#ifndef TOOLS_H_
#define TOOLS_H_

#include "zoomshot.h"
#include <raylib.h>

bool save_action(State* state);
bool undo(State* state);
bool redo(State* state);

bool zoom_tool(State* state);
bool move_tool(State* state);
bool pencil_tool(State* state, Color color);
bool eraser_tool(State* state, Color color);
bool rectangle_tool(State* state, Color color);
bool frame_tool(State* state, Color color);
bool ellipse_tool(State* state, Color color);
bool disc_tool(State* state, Color color);
bool laser_pointer_tool(State* state, Color color);
bool pixelate_tool(State* state);
bool color_picker_tool(State* state);
bool line_tool(State* state, Color color);
bool arrow_tool(State* state, Color color);
bool bucket_tool(State* state, Color color);
bool number_tool(State* state, Color color, bool overlay);
bool grid_tool(State* state, Color color);

#endif // TOOLS_H_
