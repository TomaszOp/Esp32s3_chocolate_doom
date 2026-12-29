# Silnik gry (Hexen, Heretic, Doom albo Strife) z niezmienionych zrodel chocolate-doom 3.1.1.
# Gre wybiera srodowisko w platformio.ini, przekazujac zmienna GAME.
# Pliki zalezne od SDL sa zastapione przez katalogi port/ i shim/.

set(CHOCOLATE "${CMAKE_CURRENT_LIST_DIR}/../../chocolate-doom-chocolate-doom-3.1.1")
set(ENGINE "${CHOCOLATE}/src")

if(NOT GAME)
    set(GAME hexen)
endif()

# Menu nie ma silnika gry, uzywa tylko game_port.h i odczytu z karty.
if(GAME STREQUAL "multiloader")
    idf_component_register(SRCS "port/file_read.c" INCLUDE_DIRS "port")
    return()
endif()

# Katalog silnika: Doom II, TNT, Plutonia, Freedoom i Hacx to ten sam silnik co Doom, z innym plikiem WAD.
set(GAME_ENGINE ${GAME})
if(GAME MATCHES "^(doom2|tnt|plutonia|freedoom1|freedoom2|hacx)$")
    set(GAME_ENGINE doom)
endif()

set(COMMON
    d_event d_iwad d_loop d_mode deh_str i_cdmus i_glob i_oplmusic i_timer
    m_argv m_bbox m_cheat m_config m_controls m_fixed m_misc memio midifile mus2mid
    net_client net_common net_io net_loop net_packet net_petname net_query
    net_server net_structrw aes_prng sha1 tables v_diskicon v_video
    w_checksum w_file w_main w_merge w_wad z_zone)

# Pliki poszczegolnych gier.
set(hexen_FILES
    a_action am_map ct_chat d_net f_finale g_game h2_main hexen_icon info
    in_lude m_random mn_menu p_acs p_anim p_ceilng p_doors p_enemy p_floor
    p_inter p_lights p_map p_maputl p_mobj p_plats p_pspr p_setup p_sight
    p_spec p_switch p_telept p_things p_tick p_user po_man r_bsp r_data
    r_draw r_main r_plane r_segs r_things s_sound sb_bar sc_man sn_sonix
    sounds st_start sv_save)

set(heretic_FILES
    am_map ct_chat d_main d_net deh_ammo deh_frame deh_htext deh_htic deh_sound
    deh_thing deh_weapon f_finale g_game in_lude info m_random mn_menu p_ceilng
    p_doors p_enemy p_floor p_inter p_lights p_map p_maputl p_mobj p_plats
    p_pspr p_saveg p_setup p_sight p_spec p_switch p_telept p_tick p_user r_bsp
    r_data r_draw r_main r_plane r_segs r_things s_sound sb_bar sounds)

set(doom_FILES
    am_map d_items d_main d_net deh_ammo deh_bexstr deh_cheat deh_doom deh_frame
    deh_misc deh_ptr deh_sound deh_thing deh_weapon doomdef doomstat dstrings
    f_finale f_wipe g_game hu_lib hu_stuff info m_menu m_random p_ceilng p_doors
    p_enemy p_floor p_inter p_lights p_map p_maputl p_mobj p_plats p_pspr
    p_saveg p_setup p_sight p_spec p_switch p_telept p_tick p_user r_bsp r_data
    r_draw r_main r_plane r_segs r_sky r_things s_sound sounds st_lib st_stuff
    statdump wi_stuff)

set(strife_FILES
    am_map d_items d_main d_net deh_ammo deh_cheat deh_frame deh_misc deh_ptr
    deh_sound deh_strife deh_thing deh_weapon doomdef doomstat dstrings
    f_finale f_wipe g_game hu_lib hu_stuff info m_menu m_random m_saves
    p_ceilng p_dialog p_doors p_enemy p_floor p_inter p_lights p_map p_maputl
    p_mobj p_plats p_pspr p_saveg p_setup p_sight p_spec p_switch p_telept
    p_tick p_user r_bsp r_data r_draw r_main r_plane r_segs r_sky r_things
    s_sound sounds st_lib st_stuff wi_stuff)

if(NOT DEFINED ${GAME_ENGINE}_FILES)
    message(FATAL_ERROR "Unknown game '${GAME}', see platformio.ini")
endif()

set(SOURCES
    "dbopl/dbopl.c"
    "port/file_read.c"
    "port/i_input_esp.c" "port/i_music_esp.c" "port/i_settings_esp.c" "port/i_sound_esp.c" "port/i_system_esp.c"
    "port/i_video_esp.c" "port/net_esp.c" "port/opl_esp.c" "port/w_file_esp.c"
    "${CHOCOLATE}/opl/opl_queue.c")
foreach(name ${COMMON})
    list(APPEND SOURCES "${ENGINE}/${name}.c")
endforeach()
foreach(name ${${GAME_ENGINE}_FILES})
    list(APPEND SOURCES "${ENGINE}/${GAME_ENGINE}/${name}.c")
endforeach()

# Niektore widoki we Freedoom maja wiecej plaszczyzn podlog i sufitow, niz pozwala oryginalny Doom, i gra
# konczylaby sie bledem "no more visplanes". W Hacx jest ich do 120 na 128, a w Strife do 169 na 200, wiec
# te gry tez dostaja zapas. Zrodla zostaja niezmienione, wyzszy limit dostaje kopia pliku.
if(GAME MATCHES "^(freedoom1|freedoom2|hacx|strife)$")
    file(READ "${ENGINE}/${GAME_ENGINE}/r_plane.c" R_PLANE)
    string(REGEX REPLACE "(#define MAXVISPLANES[ \t]+)[0-9]+" "\\1384" R_PLANE_COPY "${R_PLANE}")
    if(R_PLANE_COPY STREQUAL R_PLANE)
        message(FATAL_ERROR "MAXVISPLANES not found in r_plane.c")
    endif()
    file(WRITE "${CMAKE_CURRENT_BINARY_DIR}/more_visplanes/r_plane.c" "${R_PLANE_COPY}")
    list(REMOVE_ITEM SOURCES "${ENGINE}/${GAME_ENGINE}/r_plane.c")
    list(APPEND SOURCES "${CMAKE_CURRENT_BINARY_DIR}/more_visplanes/r_plane.c")
endif()
if(NOT GAME_ENGINE STREQUAL "hexen")
    list(APPEND SOURCES "port/${GAME_ENGINE}_esp.c")
    foreach(name deh_io deh_main deh_mapping deh_text)
        list(APPEND SOURCES "${ENGINE}/${name}.c")
    endforeach()
endif()

idf_component_register(
    SRCS ${SOURCES}
    INCLUDE_DIRS "port"
    PRIV_INCLUDE_DIRS "shim" "dbopl" "${ENGINE}" "${ENGINE}/${GAME_ENGINE}" "${CHOCOLATE}/opl"
    LDFRAGMENTS "linker.lf")

# Kod z lat 1993-1995: ostrzezenia nie sa tu pomocne.
target_compile_options(${COMPONENT_LIB} PRIVATE -O2 -w)

# Pliki tymczasowe muzyki sa w pamieci, patrz port/i_music_esp.c.
set_source_files_properties("${ENGINE}/i_oplmusic.c" "${ENGINE}/midifile.c" PROPERTIES COMPILE_DEFINITIONS
    "M_TempFile=Music_TempFile;M_WriteFile=Music_WriteFile;M_fopen=Music_fopen;M_remove=Music_remove;I_Realloc=Music_Realloc")

# Heretic, Doom i Strife zmieniaja niektore tabele, patrz port/heretic_esp.c, port/doom_esp.c i
# port/strife_esp.c.
if(GAME_ENGINE STREQUAL "heretic")
    set_source_files_properties("${ENGINE}/heretic/info.c" PROPERTIES COMPILE_DEFINITIONS "mobjinfo=mobjinfo_flash")
elseif(GAME_ENGINE MATCHES "^(doom|strife)$")
    set_source_files_properties("${ENGINE}/${GAME_ENGINE}/info.c" PROPERTIES COMPILE_DEFINITIONS
        "states=states_flash;mobjinfo=mobjinfo_flash")
endif()
if(GAME_ENGINE STREQUAL "strife")
    # Skrypty rozmow moga lezec we flash, wiec nie wolno ich zwalniac przez Z_Free().
    set_source_files_properties("${ENGINE}/strife/p_dialog.c" PROPERTIES COMPILE_DEFINITIONS "Z_Free=Strife_FreeLump")
    # Silnik nie zwalnia obrazow przejscia miedzy ekranami. Na PC to nie szkodzi, tu po kilkunastu
    # przejsciach zabrakloby pamieci.
    set_source_files_properties("${ENGINE}/strife/f_wipe.c" PROPERTIES COMPILE_DEFINITIONS "Z_Malloc=Strife_WipeMalloc")
endif()

# Podmiana W_AddFile, patrz port/w_file_esp.c.
target_link_options(${COMPONENT_LIB} INTERFACE "-Wl,--wrap=W_AddFile")
