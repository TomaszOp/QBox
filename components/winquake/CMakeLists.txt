# Oryginalny kod id Software (src/) + warstwa ESP32 (port/)

set(engine
    chase cl_demo cl_input cl_main cl_parse cl_tent cmd common console crc cvar
    draw d_edge d_fill d_init d_modech d_part d_polyse d_scan d_sky d_sprite
    d_surf d_vars d_zpoint
    host host_cmd keys mathlib menu model
    net_loop net_main net_none net_vcr nonintel
    pr_cmds pr_edict pr_exec
    r_aclip r_alias r_bsp r_draw r_edge r_efrag r_light r_main r_misc r_part
    r_sky r_sprite r_surf r_vars
    sbar screen snd_dma snd_mem snd_mix
    sv_main sv_move sv_phys sv_user view wad world zone cd_null)
list(TRANSFORM engine PREPEND "src/")
list(TRANSFORM engine APPEND ".c")

idf_component_register(
    SRCS ${engine}
         "port/sys_esp32.c" "port/vid_esp32.c" "port/snd_esp32.c" "port/in_esp32.c"
    INCLUDE_DIRS "include"
    PRIV_INCLUDE_DIRS "src" "port"
    PRIV_REQUIRES board
    LDFRAGMENTS "linker.lf")

target_compile_options(${COMPONENT_LIB} PRIVATE
    -std=gnu89                      # kod z 1996 r.
    -fpermissive                    # GCC 14 traktuje stare rzutowania jako bledy
    -w
    -fcommon
    -fsigned-char                   # na Xtensie char jest domyslnie bez znaku, na x86 ze znakiem
    -fno-strict-aliasing
    -fwrapv
    -fsingle-precision-constant     # FPU liczy tylko float, double jest programowe
    # Bez spacji po -include: rozdzielona opcje PlatformIO gubi bez bledu
    "-include${CMAKE_CURRENT_SOURCE_DIR}/port/compat.h")

# Najgoretsze petle z -O3 (pomysl z github.com/recrof/Quake-ESP32S3)
set_source_files_properties("src/d_scan.c" "src/d_polyse.c" PROPERTIES COMPILE_OPTIONS "-O3")
