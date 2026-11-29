/*
 * Scripted input plugin for reproducible test runs (x86 vs PPC).
 *
 * M64P_INPUT_SCRIPT="from-to:BUTTONS,..." holds the buttons of controller 1
 * while the poll counter (calls of GetKeys for controller 1, about one per
 * frame) is in [from, to]. Buttons: A B Z START L R DU DD DL DR CU CD CL CR,
 * combined with '+', e.g. "400-406:START,520-526:A,600-606:DR".
 * M64P_INPUT_TRACE=1 prints the poll counter every 50 polls.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define M64P_PLUGIN_PROTOTYPES 1
#include "m64p_types.h"
#include "m64p_plugin.h"

#define MAX_STEPS 256
static struct { unsigned from, to, value; } steps[MAX_STEPS];
static int numSteps = 0;
static unsigned polls = 0;
static int trace = 0;

static unsigned button_bits(const char *name)
{
    static const struct { const char *n; unsigned v; } map[] = {
        {"DR", 0x0001}, {"DL", 0x0002}, {"DD", 0x0004}, {"DU", 0x0008},
        {"START", 0x0010}, {"Z", 0x0020}, {"B", 0x0040}, {"A", 0x0080},
        {"CR", 0x0100}, {"CL", 0x0200}, {"CD", 0x0400}, {"CU", 0x0800},
        {"R", 0x1000}, {"L", 0x2000},
    };
    for (unsigned i = 0; i < sizeof(map) / sizeof(map[0]); i++)
        if (strcmp(map[i].n, name) == 0)
            return map[i].v;
    fprintf(stderr, "input-script: unknown button '%s'\n", name);
    return 0;
}

static void parse_script(void)
{
    const char *env = getenv("M64P_INPUT_SCRIPT");
    trace = getenv("M64P_INPUT_TRACE") != NULL;
    if (env == NULL)
        return;
    char *copy = strdup(env), *save = NULL;
    for (char *tok = strtok_r(copy, ",", &save); tok && numSteps < MAX_STEPS; tok = strtok_r(NULL, ",", &save)) {
        unsigned from, to;
        char buttons[128];
        if (sscanf(tok, "%u-%u:%127s", &from, &to, buttons) != 3)
            continue;
        unsigned value = 0;
        char *s2 = NULL;
        for (char *b = strtok_r(buttons, "+", &s2); b; b = strtok_r(NULL, "+", &s2))
            value |= button_bits(b);
        steps[numSteps].from = from;
        steps[numSteps].to = to;
        steps[numSteps].value = value;
        numSteps++;
    }
    free(copy);
}

EXPORT m64p_error CALL PluginStartup(m64p_dynlib_handle CoreLibHandle, void *Context,
                                     void (*DebugCallback)(void *, int, const char *))
{
    parse_script();
    return M64ERR_SUCCESS;
}

EXPORT m64p_error CALL PluginShutdown(void) { return M64ERR_SUCCESS; }

EXPORT m64p_error CALL PluginGetVersion(m64p_plugin_type *PluginType, int *PluginVersion,
                                        int *APIVersion, const char **PluginNamePtr, int *Capabilities)
{
    if (PluginType) *PluginType = M64PLUGIN_INPUT;
    if (PluginVersion) *PluginVersion = 0x010000;
    if (APIVersion) *APIVersion = 0x020100;
    if (PluginNamePtr) *PluginNamePtr = "Scripted input (tests)";
    if (Capabilities) *Capabilities = 0;
    return M64ERR_SUCCESS;
}

EXPORT void CALL InitiateControllers(CONTROL_INFO ControlInfo)
{
    for (int i = 0; i < 4; i++) {
        ControlInfo.Controls[i].Present = (i == 0);
        ControlInfo.Controls[i].RawData = 0;
        ControlInfo.Controls[i].Plugin = PLUGIN_NONE;
    }
}

EXPORT void CALL GetKeys(int Control, BUTTONS *Keys)
{
    Keys->Value = 0;
    if (Control != 0)
        return;
    polls++;
    for (int i = 0; i < numSteps; i++)
        if (polls >= steps[i].from && polls <= steps[i].to)
            Keys->Value |= steps[i].value;
    if (trace && polls % 50 == 0)
        fprintf(stderr, "input-script: poll %u\n", polls);
}

EXPORT void CALL ControllerCommand(int Control, unsigned char *Command) {}
EXPORT void CALL ReadController(int Control, unsigned char *Command) {}
EXPORT int CALL RomOpen(void) { polls = 0; return 1; }
EXPORT void CALL RomClosed(void) {}
EXPORT void CALL SDL_KeyDown(int keymod, int keysym) {}
EXPORT void CALL SDL_KeyUp(int keymod, int keysym) {}
