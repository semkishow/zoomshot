#ifndef CONFIG_H_
#define CONFIG_H_

#define WINDOW_WIDTH  1280
#define WINDOW_HEIGHT 720

#define CAPTURE_METHOD_PORTAL 0
#define CAPTURE_METHOD_GRIM   1 // Works only on wlroots
#define CAPTURE_METHOD        CAPTURE_METHOD_GRIM

#define MAX_UNDO 50

#define MOUSE_WHEEL_SENSITIVITY 1.1
#define INITIAL_ZOOM            2.0f
#define MIN_ZOOM                0.05f

#define DEFAULT_PALETTE_COLOR_IDX  2
#define DEFAULT_PALETTE_COLOR_IDX2 1
#define INITIAL_THICKNESS          3
#define DEFAULT_NUMBER_FONT_SIZE   48
#define THICKNESS_SPEED            10
#define NUMBER_FONT_SIZE_SPEED     20
#define MIN_THICKNESS              1
#define MAX_THICKNESS              100
#define MIN_NUMBER_FONT_SIZE       1
#define MAX_NUMBER_FONT_SIZE       1024
#define FONT_SIZE                  30
#define PADDING                    7
#define POPUP_DURATION             1
#define MAX_TIMER_STEP             0.16F

#define SELECTION_COLOR             ColorAlpha(GRAY, 0.75F)
#define PIXELATE_SIZE               5
#define COLOR_PICKER_POPUP_DURATION 1
#define ARROW_ANGLE                 20 * 3.14f / 180
#define ARROW_LENGTH                30
#define ARROW_INVERT                0

#define TIME_FORMAT     "%Y-%m-%d_%H:%M:%S"
// %s is replaced with time in TIME_FORMAT format. SCREENSHOT_PATH is prefixed with $HOME/ on save
#define SCREENSHOT_PATH "Pictures/Screenshots/%s.png"

#define RESET_KEY                   KEY_ZERO
#define SCREENSHOT_MODE_KEY         KEY_S
#define ZOOM_MODE_KEY               KEY_Z
#define SELECT_TOOL_KEY             KEY_V
#define MOVE_TOOL_KEY               KEY_M
#define PENCIL_TOOL_KEY             KEY_P
#define ERASER_TOOL_KEY             KEY_E
#define RECTANGLE_TOOL_KEY          KEY_R
#define FRAME_TOOL_KEY              KEY_F
#define ELLIPSE_TOOL_KEY            KEY_S
#define DISC_TOOL_KEY               KEY_D
#define LASER_POINTER_TOOL_KEY      KEY_I
#define PIXELATE_TOOL_KEY           KEY_X
#define COLOR_PICKER_TOOL_KEY       KEY_C
#define LINE_TOOL_KEY               KEY_L
#define ARROW_TOOL_KEY              KEY_A
#define BUCKET_TOOL_KEY             KEY_B
#define NUMBER_TOOL_KEY             KEY_N
#define GRID_TOOL_KEY               KEY_G
#define DECREASE_TOOL_THICKNESS_KEY KEY_LEFT_BRACKET
#define INCREASE_TOOL_THICKNESS_KEY KEY_RIGHT_BRACKET
#define NUMBER_DECREASE_KEY         KEY_MINUS
#define NUMBER_INCREASE_KEY         KEY_EQUAL
#define ACCEPT_KEY                  KEY_ENTER
#define REJECT_KEY                  KEY_ESCAPE

#endif // CONFIG_H_
