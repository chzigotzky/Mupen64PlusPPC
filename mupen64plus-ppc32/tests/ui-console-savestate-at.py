# Test-only change for the x86 reference build: M64P_TEST_SAVESTATE_AT=<frame> and
# M64P_TEST_SAVESTATE_FILE=<path> save a savestate at that frame (needs --testshots).
import sys
p = sys.argv[1]
s = open(p).read()
old = '''static void FrameCallback(unsigned int FrameIndex)
{'''
new = '''static void FrameCallback(unsigned int FrameIndex)
{
    {
        const char *at = getenv("M64P_TEST_SAVESTATE_AT");
        const char *file = getenv("M64P_TEST_SAVESTATE_FILE");
        if (at != NULL && file != NULL && (unsigned int) atoi(at) == FrameIndex)
            (*CoreDoCommand)(M64CMD_STATE_SAVE, 1, (void *) file);
    }'''
assert s.count(old) == 1
open(p, 'w').write(s.replace(old, new))
