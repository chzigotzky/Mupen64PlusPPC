# mupen64plus + GLideN64 für 32-bit PowerPC Linux (ohne AltiVec)

Stand: 28.11.2026. Basis sind die aktuellen Upstream-Quellen:

| Repo | Commit |
|---|---|
| mupen64plus-core | daae68e |
| mupen64plus-ui-console | c8ac486 |
| mupen64plus-audio-sdl | 9fbc24c |
| mupen64plus-input-sdl | 842c39e |
| mupen64plus-rsp-hle | 4cdc305 |
| GLideN64 | a04081a |

## Bauen

### Nativ auf einer PPC32-Linux-Maschine

Nötige Pakete (Debian-Namen): `build-essential cmake pkg-config libsdl2-dev libpng-dev zlib1g-dev
libfreetype-dev libgl-dev libglu1-mesa-dev libminizip-dev libzstd-dev libsamplerate0-dev libspeexdsp-dev`

```bash
NATIVE=1 ./build-ppc32.sh
```

Das Ergebnis landet in `install/usr/local/...`.

### Void Linux PPC (glibc oder musl)

Abhängigkeiten installieren (als root):

```bash
xbps-install -S base-devel cmake pkg-config SDL2-devel libpng-devel zlib-devel freetype-devel MesaLib-devel glu-devel libzstd-devel libsamplerate-devel speexdsp-devel
```

Falls ein Paketname abweicht, hilft `xbps-query -Rs <name>`. Danach im entpackten Quellbaum:

```bash
NATIVE=1 ./build-ppc32.sh
```

Das Ergebnis landet in `install/usr/local/...`. Ins System installieren (als root):

```bash
NATIVE=1 PREFIX=/usr OUT=/ ./build-ppc32.sh
```

Optionen: `JOBS=4`, `PPC_CPU_FLAGS="-mcpu=e5500 -mno-altivec"` (X5000) bzw. `"-mcpu=7450 -mno-altivec"`.
Getestet ist der native Weg als Ersatz auf x86 mit glibc (Debian) und mit musl (Alpine), jeweils aus dem
Quellpaket heraus; minizip ist eingebaut, Vulkan ist aus.

### Cross-Build auf x86_64 mit Docker

```bash
./docker/run-in-container.sh            # alles
./docker/run-in-container.sh core       # nur ein Teil: core, rsp-hle, audio-sdl, input-sdl, ui-console, gliden64
```

Das Image `m64p-ppc32-cross` (Debian trixie, `gcc-powerpc-linux-gnu` 14.2 und ein Sysroot aus
debian-ports/unstable) wird mit `docker/setup-sysroot.sh` erzeugt (siehe Kopf der Datei).

**Achtung glibc:** Die Cross-Binaries sind gegen das Sysroot aus debian-ports/sid gelinkt.
libmupen64plus braucht glibc ≥ 2.43. Läuft auf der Zielmaschine eine ältere Distribution,
baust du dort am besten nativ.

### CPU-Flags

Standard ist `-mcpu=powerpc -mno-altivec -mabi=no-altivec`, also generischer 32-bit PowerPC ohne AltiVec.
Überschreibbar, z. B.:

```bash
PPC_CPU_FLAGS="-mcpu=e5500 -mno-altivec" NATIVE=1 ./build-ppc32.sh
PPC_CPU_FLAGS="-mcpu=7450 -mno-altivec" NATIVE=1 ./build-ppc32.sh
```

Für e500v1/v2 (SPE, keine klassische FPU) gilt das nicht. Dafür bräuchte man einen powerpcspe-Compiler.

## Änderungen (`patches/`)

- **Makefiles von core, rsp-hle, audio-sdl, input-sdl, ui-console:** Bei 32-bit PPC werden
  `PPC_CPU_FLAGS` (ohne AltiVec) automatisch gesetzt.
- **ui-console, audio-sdl, input-sdl:** PPC/PPC64 wird jetzt erkannt. Vorher fehlte bei ui-console
  `-DM64P_BIG_ENDIAN`, sodass Cheat-Codes auf Big-Endian falsch angewendet wurden.
- **`m64p_plugin.h` (core und GLideN64/src/inc): `BUTTONS`-Bitfeld für Big-Endian.** GCC legt
  Bitfelder auf BE ab dem MSB an. Dadurch lag X/Y-Achse auf den Bits der C-Tasten und Trigger, und
  der Analogstick hat Tasten „gedrückt“. Die Felder sind auf BE jetzt umgekehrt deklariert, damit
  die Bitpositionen in `Value` denen auf LE entsprechen.

## GLideN64 Big-Endian-Port

GLideN64 ist upstream nur für Little-Endian geschrieben. Für den Port gilt eine Regel: **Jeder Wert,
den das Plugin berechnet, ist auf Big-Endian identisch mit dem auf Little-Endian.** Korrigiert wird nur
an den Grenzen. Die Helfer stehen in `GLideN64/src/Types.h` (`GLIDEN64_BIG_ENDIAN` wird automatisch
aus `__BYTE_ORDER__` bzw. `M64P_BIG_ENDIAN` gesetzt):

| Grenze | Lösung |
|---|---|
| Byte/Halbwort-Zugriffe auf RDRAM, DMEM, ROM-Header (der Core speichert native 32-bit-Wörter) | `BYTE_XOR`, `HALF_XOR`, `HALFIDX_XOR` statt `^ 3`, `^ 2`, `^ 1` (254 Stellen); `LEIMG_XOR`/`leImg8/16()` für positionelle Zugriffe |
| Structs direkt über N64-Speicher (Vertex, Light, DKRTriangle, uObjBg/Sprite/Txtr/Mtx, Turbo3D, T3DUX, zSortVDest …) | Felder je 32-bit-Wort über `N64_WORD2/3/4()`, auf BE umgekehrt |
| Bitfeld-Unions (RDP OtherMode, Combiner-Mux, Tile clamp/mirror) | BE-Variante mit komplett umgekehrter Feldliste, `{h, l}` statt `{l, h}`: Bitpositionen und `u64` bleiben gleich |
| TMEM und andere Puffer in N64-Byte-Reihenfolge | Byte-Abbild wie auf LE: `UnswapCopyWrap` wird auf BE zur Kopie, u16/u32/u64-Zugriffe laufen über `LE16/LE32/LE64` |
| CRC über RDRAM für bekannte Werte (Microcode-Erkennung) | `CopyRdramToLEImage()` und dann CRC |
| Feste, „vorgedrehte“ Offsets statt XOR (`gSPViewport`: `address + 2` für N64-Offset 0) | auf echte N64-Offsets mit `HALF_XOR` umgeschrieben (vorher: verzerrtes Bild, Karts außerhalb des Bildes) |
| RGBA8-Pixel (u32, Rot im untersten Byte) ↔ OpenGL | im GL-Wrapper `GL_UNSIGNED_BYTE` → `GL_UNSIGNED_INT_8_8_8_8_REV` für `GL_RGBA`/`GL_BGRA` (Upload und `glReadPixels`) |
| Byteweise Float↔RGBA8-Konvertierung, `union RGBA` | Byte-Index `^ LEIMG_XOR` bzw. `N64_WORD4` |
| 16-bit-Texturformate (`5_5_5_1`, `4_4_4_4`): Mesa vertauscht auf BE Rot/Blau | auf BE standardmäßig alle Texturen als RGBA8 dekodieren |
| Controller-Status im Core (`game_controller.c`) | byteweise in den Joybus-Puffer statt nativem `uint32_t`-Store |

### Umgebungsvariablen (nur Big-Endian)

| Variable | Wirkung |
|---|---|
| `GLIDEN64_BE_FORCE32=0` | 16-Bit-Texturformate wieder benutzen (Standard: aus, wegen des Mesa-Fehlers) |
| `GLIDEN64_BE_RGBA=rev` (Standard) / `swap` / `off` | RGBA8-Uploads: `_REV`-Typ / Byte-Tausch auf der CPU / keine Umsetzung (Diagnose) |

GPUs mit nur OpenGL 3.1 laufen mit `MESA_GL_VERSION_OVERRIDE=3.3 MESA_GLSL_VERSION_OVERRIDE=330`.

### Selbsttest

```bash
docker run --rm --security-opt seccomp=unconfined -v "$PWD":/src -w /src m64p-ppc32-cross ./tests/run-endian-test.sh
```

Der Test baut N64-Speicher so auf wie der Core und prüft gegen absolute N64-Werte: XOR-Makros,
alle Overlay-Structs, die Bitfeld-Unions, `UnswapCopyWrap`, `CopyRdramToLEImage`, TMEM über
`LE16/32/64`, `BUTTONS` und den Pixel-Union. Ergebnis: 128/128 auf x86_64 und 128/128 auf PPC32
(qemu-ppc). Das Image braucht dafür `qemu-user` und `g++` (in `m64p-ppc32-cross` enthalten).

## Rice-Video-Plugin (Big-Endian-Port)

Rice braucht nur OpenGL 2.x bzw. einen 3.2-Compatibility-Kontext und läuft deshalb auf r600/Cayman
**ohne** `MESA_*_OVERRIDE`. Start mit `--gfx mupen64plus-video-rice`.

Rice hält RDRAM-Daten, Paletten und Texturquellen im Wortlayout des Cores und arbeitet mit XOR-Swizzles.
Die Helfer stehen in `mupen64plus-video-rice/src/RiceEndian.h`:

| Grenze | Lösung |
|---|---|
| XOR-Zugriffe auf RDRAM/DMEM/Paletten | `BYTE_XOR`/`HALF_XOR`/`HALFIDX_XOR`; in den Textur-Konvertern `BXOR()`/`HXOR()`/`HIXOR()` um die `nFiddle`-Werte (Zeilen-Swizzle `0x4` bleibt erhalten) |
| GBI-Befehle als Bitfeld-Structs (`UcodeDefs.h`, 22 Structs), S2DEX-Objekte, Vertex-Formate, `SpriteStruct`, `RDP_OtherMode` | BE-Variante mit umgekehrten Feldern je 32-bit-Wort, erzeugt mit `tests/gen_be_structs.py` |
| Host-Unions ARGB-u32 ↔ Bytes (`TLITVERTEX`, `LITVERTEX`, `EXTERNAL_VERTEX`, `Light`), Alpha-Byte von `g_dwVtxDifColor` | ebenfalls umgekehrt bzw. `^ LEIMG_XOR` |
| `RDP_BlenderSetting` (Cast auf `uint16`) | Felder ohne Auffüllung umgekehrt |
| ROM-Header, INI-Schlüssel | auf BE kein Byte-Tausch des Headers; CRC für den INI-Schlüssel wie auf LE |
| Microcode-Erkennung (CRC) | CRC über das LE-Byte-Abbild |
| `char` ist auf PPC unsigned | alle PPC-Builds mit `-fsigned-char` (Vertex-Normalen, Licht-Richtungen) |
| Textur-Upload | war schon wertbasiert (`GL_BGRA` + `GL_UNSIGNED_INT_8_8_8_8_REV`, intern 32 Bit) |
| FullTMEM-Emulation | auf BE abgeschaltet (nicht portiert) |
| Konverter, die Pixel byteweise bauen (`ConvertIA4/IA8/IA16/I4/I8`) | Schreiben über `leImg8()`: gleiches u32-ARGB wie auf LE |
| RGBA 4/8 Bit ohne Palette (`ConvertCI4/CI8`, TLUT aus) | wird als Intensität dekodiert wie bei GLideN64; vorher blieb die Textur uninitialisiert (auch auf x86) |
| Absturz beim Vergrößern des Fensters (alle Plattformen) | Combiner löst das gebundene Programm vor dem Löschen; `UpdateFrame` reaktiviert nur gültige Programme; `DrawFrameBuffer` hat ein eigenes Kopier-Programm (`m_copyProgram`) |

**Neu in Rice (alle Plattformen): Framebuffer-Effekte unter OpenGL.** Bisher hat Rice unter OpenGL
jede Framebuffer-Emulation ignoriert; die Backend-Funktionen waren leer. Jetzt umgesetzt:

| INI-Wert (`RiceVideoLinux.ini`, intern −1) | Modus | Umsetzung |
|---|---|---|
| `RenderToTexture=3` | Nebenpuffer als Textur | Framebuffer-Objekt in Fenstergröße, Inhalt nach dem Zeichnen in die Rice-Textur |
| `RenderToTexture=4/5` | zusätzlich zurück in den RDRAM | `glReadPixels` + `CopyBufferToRDRAM` |
| `FrameBufferEmulation=3` | Back-Buffer als Textur | `CopyBackBufferToRenderTexture` per `glReadPixels` |
| `FrameBufferEmulation=4/5` | Back-Buffer zurück in den RDRAM | `StoreBackBufferToRDRAM` per `glReadPixels` |

Mario Kart 64 nutzt `3/3` (Fahrerauswahl). Abschalten: `RenderToTexture = 1` bzw. `FrameBufferSetting = 1`
in `[Video-Rice]`. `RICE_FB_DEBUG=1` zeigt die aktiven Modi und jede Kopie auf stderr. Das Zurücklesen
hält die GPU kurz an und kann Bildrate kosten.

Differential-Test aller 397 Overlay-Felder (x86_64 und PPC32 via qemu, zwei Speichermuster):

```bash
docker run --rm --security-opt seccomp=unconfined -v "$PWD":/src -w /src m64p-ppc32-cross ./tests/run-rice-layout-test.sh
```

Ergebnis: `IDENTICAL: 764 field values`.

**Laufzeitvergleich x86 ↔ PPC (qemu).** `tests/run-shots.sh` startet Mupen64Plus ohne X (SDL offscreen,
Mesa Software-GL) mit dem Skript-Eingabe-Plugin `tests/input-script` und `--testshots`. PPC-Binaries laufen
unter `qemu-ppc` mit dem Root-Dateisystem aus dem Image `m64p-ppc-run`. Ein Savestate von x86
(`M64P_TEST_SAVESTATE_AT`) bringt PPC schnell an die interessante Stelle. Mit `RICE_TX_DEBUG=1` gibt Rice
für jede umgewandelte Textur eine Prüfsumme aus. Mario Kart 64, Fahrerauswahl und Rennen: alle Prüfsummen
identisch.

## Glide64mk2-Video-Plugin (Big-Endian-Port)

Start mit `--gfx mupen64plus-video-glide64mk2`, in GTK64 über den Reiter Plugins. Einzeln bauen:
`NATIVE=1 ./build-ppc32.sh video-glide64mk2`. `MESA_*_OVERRIDE` sollte nicht nötig sein (OpenGL 2.x).

| Grenze | Lösung |
|---|---|
| Texturlader und -konverter (aus x86-Assembler entstanden) | `TMEM32`/`LE32`/`TEX2X16`/`TEX4X8`/`IA2X16` in `src/Glide64/Util.h`; Texturen liegen als native 8/16/32-Bit-Texel vor |
| Structs und feste Byte-Offsets über RDRAM (Diddy Kong Racing, Perfect Dark, ZSort, Turbo3D, Texrect-Erkennung) | BE-Varianten bzw. `BYTEADDR`/`SHORTADDR` |
| Blender-Bitfeld (Nebel), eingebaute Schrift und Cursor | BE-Variante bzw. `LE32` |
| 16-Bit-Texturformate: Mesa vertauscht auf BE Rot/Blau | alle Texturen werden als RGBA8 hochgeladen |
| `char` ist auf PPC unsigned | `-fsigned-char` |

GlideHQ (Texturfilter, Hi-Res-Texturpakete) ist nicht portiert und wird mit `HIRES=0` weggelassen.
Geprüft mit Mario Kart 64 (Titel, Fahrerauswahl, Rennen) im Vergleich zu x86. Die Microcodes von Diddy Kong
Racing, Perfect Dark, ZSort und Turbo3D sind umgestellt, aber ohne passendes Spiel nicht getestet.

## Dynamischer Recompiler (experimentell)

Für 32-bit PowerPC gibt es ein neues Backend für den `new_dynarec` (Ari64) in
`mupen64plus-core/src/device/r4300/new_dynarec/ppc/` (Entwurf und Stand: `ppc/DESIGN.md`).
Ohne Option bleibt alles wie bisher (Interpreter). Einschalten beim Bauen:

```
NATIVE=1 PPC_DYNAREC=1 ./build-ppc32.sh core
```

(bei einem schon vorhandenen Interpreter-Build vorher `make -C mupen64plus-core/projects/unix clean`).
Starten mit `--emumode 2`, zurück zum Interpreter mit `--emumode 1`.

- Nur klassischer PowerPC-Befehlssatz (kein AltiVec, kein `isel`): läuft auf G3, G4, e300, e500mc und e5500.
- Ganzzahl-Befehle, Speicherzugriffe, Sprünge, MULT/DIV und COP0 werden direkt in PPC-Code übersetzt.
  FPU-Befehle, 64-Bit-MULT/DIV und SWL/SWR/SDL/SDR laufen vorerst über C-Hilfsfunktionen.
- Getestet unter qemu-ppc: Mario Kart 64 bootet; die Bilder in Frame 30, 90 und 200 sind identisch mit
  der x86-Referenz (x86_64-new_dynarec). Auf echter Hardware noch nicht getestet.
- Fehlersuche: `ND_TRACE=<datei>` schreibt Kompilierungen, Interrupts und MFC0/MTC0 mit Registerprüfsummen
  (Vergleich mit x86: `tests/diff-trace.sh`).

## GTK64 – grafische Oberfläche (GTK2)

`gtk64/` enthält **GTK64** (Mupen64Plus-GTK2 0.1), einen Launcher für Mupen64Plus. `build-ppc32.sh` baut
ihn automatisch mit, wenn die GTK2-Entwicklungsdateien installiert sind (Debian: `libgtk2.0-dev`,
Void: `gtk+-devel`); sonst wird er übersprungen. Einzeln: `NATIVE=1 ./build-ppc32.sh gtk64`.
Er wird nach `bin/gtk64` installiert, dazu ein Menüeintrag `share/applications/gtk64.desktop`.

- **Hauptfenster:** Liste der ROMs (`.z64`, `.n64`, `.v64`, `.rom`, `.zip`) aus den ROM-Verzeichnissen,
  mit Namen aus der Mupen64Plus-Spieledatenbank, Land und Größe. Starten per Doppelklick, Enter oder „Start“.
- **File:** Open ROM ..., Refresh List (F5), Settings ..., Quit. **Help:** Show Last Log, About GTK64.
- **Settings:** Paths (Programm, optional Kern-Bibliothek, Plugins, Data, ROM Directories), Emulation
  (Pure/Cached Interpreter, Dynamic Recompiler), Graphics (Fullscreen, Resolution), Plugins (Video, Audio,
  Input, RSP), Sound (`SDL_AUDIODRIVER`, Resampler, Puffergrößen).
- Mit GLideN64 als Video-Plugin setzt GTK64 automatisch `MESA_GL_VERSION_OVERRIDE=3.3` und
  `MESA_GLSL_VERSION_OVERRIDE=330`.
- Das Logo (`gtk64/gtk64.png`) ist eingebettet (`gtk64_logo.h`, neu erzeugen mit `make -C gtk64 logo`) und
  wird nach `share/pixmaps/gtk64.png` installiert.
- Liegt `gtk64` im selben `bin/` wie `mupen64plus`, sind die Pfade beim ersten Start schon richtig gesetzt.
  Voreinstellungen: Dynamic Recompiler, Rice, `alsa`, `trivial`, 8192/32768/4096.
- Einstellungen: `~/.config/gtk64/gtk64.conf`, Ausgabe des letzten Laufs: `~/.config/gtk64/last-run.log`.

## Offene Punkte

- **Hardwaretest läuft:** Mario Kart 64 startet auf PPC32 (Mint PPC) mit korrekten Farben. Die Bedienung
  per Tastatur wird nach dem Controller-Fix noch geprüft.
- **Nur Desktop-OpenGL.** Unter OpenGL ES auf Big-Endian gibt es kein `GL_UNSIGNED_INT_8_8_8_8_REV`.
  Das Plugin schreibt dann eine Warnung ins Log, und die Farben stimmen nicht.
- **GLideNHQ ist nicht portiert:** Hi-Res-Texturpakete, Texture-Enhancement/-Filter, Textur-Dumps
  und der Hi-Res-Cache. Diese Optionen bitte ausgeschaltet lassen.
- Die seltenen Microcodes (Indiana Jones/Battle for Naboo `F5Indi_Naboo`, Rogue Squadron `F5Rogue`,
  BOSS `ZSortBOSS`, `T3DUX`) sind sorgfältig, aber nur nach Code-Lektüre umgestellt.
- Binäre Caches (Shader-Cache, Hi-Res-Cache) sind nicht zwischen LE- und BE-Rechnern austauschbar.
- Rice: Hi-Res-Texturpakete, Textur-Dumps und FullTMEM sind auf BE nicht geprüft bzw. abgeschaltet.
- Rice: Framebuffer-Effekte unter OpenGL sind neu und nur mit Mario Kart 64 angetestet.
