cmake_minimum_required(VERSION 3.14)
project(SFEditor C)

option(USE_OPTIONAL "Enable the _Optional qualifier" OFF)
option(USE_FORTIFY "Enable Fortify memory-allocation checking" OFF)
option(PER_VIEW_SELECT "Keep a separate selection in each editing window" ON)
option(ENABLE_CLANG_TIDY "Run clang-tidy during compilation" OFF)
option(WARNINGS_AS_ERRORS "Treat compiler warnings as errors" OFF)

include(FetchContent)

FetchContent_Declare(strb GIT_REPOSITORY https://github.com/chrisbazley/strb_t.git GIT_TAG main)

# Match SFEditor's use of the pseudo interfaces, including Fortify I/O.
set(CBLIB_USE_CBDEBUG ON)

FetchContent_Declare(CBUtil GIT_REPOSITORY https://github.com/chrisbazley/CBUtilLib.git GIT_TAG main)
FetchContent_Declare(CB GIT_REPOSITORY https://github.com/chrisbazley/CBLibrary.git GIT_TAG 99f6b8cb7e01814e14180c342c1ba47754464557)
FetchContent_Declare(CBDebug GIT_REPOSITORY https://github.com/chrisbazley/CBDebugLib.git GIT_TAG main)
FetchContent_Declare(CBPseudo GIT_REPOSITORY https://github.com/chrisbazley/CBPseudoLib.git GIT_TAG fd18b2bd6c3337e85359d4c380fe8a813d464ca7)
FetchContent_Declare(OptionalAcornC GIT_REPOSITORY https://github.com/chrisbazley/OptionalAcornC.git GIT_TAG e74d4fcd3af38bdeda762efe6ee79a824c3add61)
FetchContent_Declare(GKey GIT_REPOSITORY https://github.com/chrisbazley/GKeyLib.git GIT_TAG main)
FetchContent_Declare(CBOS GIT_REPOSITORY https://github.com/chrisbazley/CBOSLib.git GIT_TAG bdd7ac0edbdfb3dde7d3e7ae543a71f6b8081abb)
FetchContent_Declare(SF3K GIT_REPOSITORY https://github.com/chrisbazley/SF3KLib.git GIT_TAG main)

FetchContent_MakeAvailable(strb CBUtil CB CBOS GKey CBDebug CBPseudo SF3K OptionalAcornC)
# Apply the existing fault-injection allocator to strb's character storage too.
if(USE_FORTIFY)
    target_link_libraries(strb PRIVATE Fortify)
    if(MSVC)
        target_compile_options(strb PRIVATE /FIfortify.h)
    else()
        target_compile_options(strb PRIVATE -include fortify.h)
    endif()
endif()

if(USE_OPTIONAL)
    include(CheckCSourceCompiles)
    check_c_source_compiles("_Optional int *p; int main(void) { return p != 0; }"
        HAVE_C_OPTIONAL_QUALIFIER)
    if(NOT HAVE_C_OPTIONAL_QUALIFIER)
        message(FATAL_ERROR "USE_OPTIONAL requires compiler support for _Optional")
    endif()

    add_compile_definitions(USE_OPTIONAL)

    if(CMAKE_GENERATOR STREQUAL "Xcode")
        set(CMAKE_XCODE_ATTRIBUTE_RUN_CLANG_STATIC_ANALYZER "YES")
        set(CMAKE_XCODE_ATTRIBUTE_CLANG_ANALYZER_OTHER_FLAGS
            "-analyzer-checker optionality,core -analyzer-max-loop 32")
    endif()
endif()

if(USE_FORTIFY)
    FetchContent_Declare(Fortify
        GIT_REPOSITORY https://github.com/chrisbazley/Fortify.git
        GIT_TAG main
    )

    FetchContent_MakeAvailable(Fortify)
    link_libraries(Fortify)
endif()

set(CMAKE_C_STANDARD 99)
set(CMAKE_XCODE_ATTRIBUTE_RUN_CLANG_STATIC_ANALYZER "YES")

if(MSVC)
    # MSVC equivalent of -Wall -Wextra is /W4
    add_compile_options(/W4 /wd4200 /wd4996 /wd4130 /wd4100 /wd4505)
else()
    # For GCC and Clang
    add_compile_options(-Wall -Wextra -Wsign-compare
        -Wno-unused-function -Wno-unused-parameter -pedantic)
endif()

if(WARNINGS_AS_ERRORS AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(MSVC)
        add_compile_options(/WX)
    else()
        add_compile_options(-Werror)
        if(USE_OPTIONAL)
            add_compile_options(-Werror=null-to-nonoptional)
        endif()
    endif()
endif()

if(ENABLE_CLANG_TIDY AND CMAKE_SOURCE_DIR STREQUAL PROJECT_SOURCE_DIR)
    if(NOT CMAKE_C_COMPILER_ID MATCHES "Clang|AppleClang")
        message(FATAL_ERROR "ENABLE_CLANG_TIDY requires Clang")
    endif()

    find_program(CLANG_TIDY_EXE
        NAMES clang-tidy
        HINTS "/opt/homebrew/opt/llvm/bin"
    )

    if(NOT CLANG_TIDY_EXE)
        message(FATAL_ERROR
            "ENABLE_CLANG_TIDY is ON, but clang-tidy was not found")
    endif()

    set(CMAKE_C_CLANG_TIDY
        "${CLANG_TIDY_EXE}"
        "--checks=-*,clang-analyzer-*,-clang-analyzer-security.insecureAPI.*"
        "--warnings-as-errors=clang-analyzer-*"
    )

    message(STATUS "clang-tidy: ${CLANG_TIDY_EXE}")
    message(STATUS "_Optional static analysis enabled")
endif()

file(GLOB HEADER_FILES CONFIGURE_DEPENDS "*.h")

set(SOURCES
    PolyCol.c
    HillCol.c
    MapCoord.c
    Vertex.c
    Config.c
    IbarMenu.c
    AppIcon.c
    MapsMenu.c
    Session.c
    Main.c
    PreQuit.c
    Utils.c
    DataUtils.c
    FilePaths.c
    FileScan.c
    BriefDbox.c
    GraphicsData.c
    MapMode.c
    ObjectsMode.c
    ShipsMode.c
    StatusBar.c
    DCS_dialogue.c
    MapToolbar.c
    ConfigBrush.c
    ConfigFill.c
    ConfigWand.c
    NewTransfer.c
    DrawTiles.c
    TransMenu.c
    Palette.c
    RenameTrans.c
    GraphicsFiles.c
    FilesMenus.c
    PathUtils.c
    MissOpts.c
    MissType.c
    FailThresh.c
    GroundLaser.c
    EditMenu.c
    MissFiles.c
    MapFiles.c
    SFFileInfo.c
    SFSaveAs.c
    Revert.c
    MainMenu.c
    ZoomMenu.c
    ToolMenu.c
    ModeMenu.c
    EffectMenu.c
    MPropDbox.c
    Plot.c
    ShipsMenu.c
    FPerfDbox.c
    BPerfDbox.c
    UtilsMenu.c
    ORDMenu.c
    SaveMap.c
    SaveMiss.c
    RenameMiss.c
    RenameMap.c
    EMHMenu.c
    RenMissMenu.c
    PlotMenu.c
    TransMenu2.c
    TransInfo.c
    SnakesMenu.c
    TilesMenu.c
    ObjGfxMesh.c
    ObjGfxRead.c
    MapTex.c
    SpecialShip.c
    ObjectsEdit.c
    MTransfersPalette.c
    TilesPalette.c
    MSnakesPalette.c
    Picker.c
    MapTexBitm.c
    MapTexDraw.c
    GridCol.c
    BackCol.c
    MSnakes.c
    MapAnims.c
    MapEdit.c
    MTransfers.c
    Smooth.c
    SmoothUI.c
    EditWin.c
    MapEditSel.c
    MapEditChg.c
    GfxConfig.c
    SprMem.c
    Desktop.c
    Shapes.c
    Mission.c
    CoarseCoord.c
    Briefing.c
    Text.c
    Filenames.c
    Clouds.c
    Ships.c
    Paths.c
    Triggers.c
    Infos.c
    Defenc.c
    Player.c
    FPerf.c
    BPerf.c
    Pyram.c
    PerfMenu.c
    DFile.c
    Map.c
    Obj.c
    ParseArgs.c
    SFInit.c
    FSMenu.c
    ObjVertex.c
    ObjPolygon.c
    Editor.c
    ObjEditChg.c
    ObjsPalette.c
    ObjEditSel.c
    LayersMenu.c
    Snakes.c
    OSnakes.c
    OSnakesPalette.c
    ObjGfx.c
    DFileUtils.c
    SelCol.c
    DrawCloud.c
    OTransfers.c
    DrawObjs.c
    OPropDbox.c
    ConfigDbox.c
    GhostCol.c
    DrawTrig.c
    Hill.c
    OrientMenu.c
    ObjLayout.c
    MapLayout.c
    InfoMode.c
    SelBitmask.c
    IPropDbox.c
    InfoEditChg.c
    DrawInfo.c
    DrawInfos.c
    ITransfers.c
    InfoEdit.c
    MapAreaCol.c
    IPalette.c
    Goto.c
)

add_library(SFEditor ${SOURCES} ${HEADER_FILES})

target_link_libraries(SFEditor PUBLIC
    strb
    CB
    CBDebug
    CBPseudo
    OptionalAcornC
    SF3K
)

target_compile_definitions(SFEditor PRIVATE
    $<$<CONFIG:Debug>:DEBUG_OUTPUT>
)

# Session.h and SessionData.h depend on the same setting as the library.
target_compile_definitions(SFEditor PUBLIC
    PER_VIEW_SELECT=$<BOOL:${PER_VIEW_SELECT}>
)

message(STATUS "SFEditor per-view selection: ${PER_VIEW_SELECT}")

string(TOUPPER "${CMAKE_SYSTEM_NAME}" SYSTEM_NAME_UPPER)

if(SYSTEM_NAME_UPPER STREQUAL "RISCOS")
  # RISC OS: The only platform where it links and runs
  add_executable(SFEditorApp Main.c)
else()
  # Other platforms: Compile only (no linking) to catch errors
  add_library(SFEditorApp OBJECT Main.c)
endif()

target_link_libraries(SFEditorApp PRIVATE
    strb
    SFEditor
)

include(CTest)

if(IS_DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/tests")
  add_subdirectory(tests)
endif()

