cd install/usr/local/

MESA_GL_VERSION_OVERRIDE=3.3 MESA_GLSL_VERSION_OVERRIDE=330 LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-GLideN64 --emumode 1 <rom_file> 

LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-rice --emumode 1 <rom_file>

With dynarec:

MESA_GL_VERSION_OVERRIDE=3.3 MESA_GLSL_VERSION_OVERRIDE=330 LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-GLideN64 --emumode 2 <rom_file> 

LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-rice --emumode 2 <rom_file>

For Void PPC:

SDL_AUDIODRIVER=alsa LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-rice --emumode 2 --set "Audio-SDL[RESAMPLE]=trivial" --set "Audio-SDL[PRIMARY_BUFFER_TARGET]=8192" --set "Audio-SDL[PRIMARY_BUFFER_SIZE]=32768" --set "Audio-SDL[SECONDARY_BUFFER_SIZE]=4096" <rom file>

MESA_GL_VERSION_OVERRIDE=3.3 MESA_GLSL_VERSION_OVERRIDE=330 SDL_AUDIODRIVER=alsa LD_LIBRARY_PATH=lib ./bin/mupen64plus --corelib lib/libmupen64plus.so.2.0.0 --plugindir lib/mupen64plus --datadir share/mupen64plus --gfx mupen64plus-video-GLideN64 --emumode 2 --set "Audio-SDL[RESAMPLE]=trivial" --set "Audio-SDL[PRIMARY_BUFFER_TARGET]=8192" --set "Audio-SDL[PRIMARY_BUFFER_SIZE]=32768" --set "Audio-SDL[SECONDARY_BUFFER_SIZE]=4096" <rom file> 
