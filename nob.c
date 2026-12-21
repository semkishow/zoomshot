#define NOB_IMPLEMENTATION
#define NOB_EXPERIMENTAL_DELETE_OLD
#define NOB_WARN_DEPRECATED
#include "nob.h"
#include "include/config.h"
#include <stddef.h>

typedef struct
{
    char* items;
    size_t count;
    size_t capacity;
} Strings;

static const char* const RAYLIB_MODULES[] = {
    "rglfw", "rshapes", "rtextures", "rcore", "rmodels", "rtext",
};

static bool raylib(Nob_Cmd* cmd, Nob_Procs* procs)
{
    size_t mark = nob_temp_save();
    for (size_t i = 0; i < NOB_ARRAY_LEN(RAYLIB_MODULES); i++)
    {
        const char* src = nob_temp_sprintf("thirdparty/raylib-v6.2/src/%s.c", RAYLIB_MODULES[i]);
        const char* dest = nob_temp_sprintf("%s.o", RAYLIB_MODULES[i]);
        if (!nob_needs_rebuild1(dest, src)) continue;

        nob_cc(cmd);
        nob_cmd_append(cmd, "-Ithirdparty/raylib-v6.2/src",
                       "-Ithirdparty/raylib-v6.2/src/external/glfw/include");
        nob_cmd_append(cmd, "-D_DEFAULT_SOURCE", "-DPLATFORM_DESKTOP_GLFW",
                       "-DGRAPHICS_API_OPENGL_33", "-D_GLFW_X11", "-DSUPPORT_FILEFORMAT_JPG=1");
        nob_cmd_append(cmd, "-c", src);
        if (!nob_cmd_run(cmd, .async = procs)) return false;
    }
    nob_temp_rewind(mark);
    return true;
}

#if CAPTURE_METHOD == CAPTURE_METHOD_PORTAL
#define LIBPORTAL_FLAGS_PATH "libportal-flags.txt"
static bool libportal(Nob_Cmd* cmd)
{
    bool result = true;

    Nob_Cmd portal_cmd = {0};

    nob_cmd_append(&portal_cmd, "pkg-config", "--cflags", "--libs", "libportal", "glib-2.0");
    if (!nob_cmd_run(&portal_cmd, .stdout_path = LIBPORTAL_FLAGS_PATH)) return_defer(false);

    Nob_String_Builder flags = {0};
    nob_read_entire_file(LIBPORTAL_FLAGS_PATH, &flags);
    Nob_String_View flags_sv = nob_sb_to_sv(flags);
    flags_sv = nob_sv_trim(flags_sv);
    size_t mark = nob_temp_save();
    while (flags_sv.count > 0)
    {
        Nob_String_View flag = nob_sv_chop_by_delim(&flags_sv, ' ');
        nob_cmd_append(cmd, nob_temp_sv_to_cstr(flag));
    }
    nob_temp_rewind(mark);

    nob_delete_file(LIBPORTAL_FLAGS_PATH);

defer:
    nob_cmd_free((void*)portal_cmd);
    nob_sb_free(flags);
    return result;
}
#endif

int main(int argc, char* argv[])
{
    NOB_GO_REBUILD_URSELF_PLUS(argc, argv, "include/config.h");

    Nob_Cmd cmd = {0};
    Nob_Procs procs = {0};

    raylib(&cmd, &procs);
    if (!nob_procs_flush(&procs)) return 1;

    size_t mark = nob_temp_save();

    nob_cmd_append(&cmd, "cc");
    nob_cmd_append(&cmd, "-Wall", "-Wextra");
    nob_cmd_append(&cmd, "-I.", "-Iinclude", "-Ithirdparty/raylib-v6.2/src");
    nob_cmd_append(&cmd, "-o", "zoomshot");
    for (size_t i = 0; i < NOB_ARRAY_LEN(RAYLIB_MODULES); i++)
    {
        nob_cmd_append(&cmd, nob_temp_sprintf("%s.o", RAYLIB_MODULES[i]));
    }
    nob_cmd_append(&cmd, "src/main.c", "src/screenshot.c", "src/tools.c");
#if CAPTURE_METHOD == CAPTURE_METHOD_PORTAL
    if (!libportal(&cmd)) return 1;
#endif
    nob_cmd_append(&cmd, "-lm", "-lX11");
    if (!nob_cmd_run(&cmd, .async = &procs)) return 1;
    if (!nob_procs_flush(&procs)) return 1;

    nob_temp_rewind(mark);

    return 0;
}
