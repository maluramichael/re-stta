# Fortschritt (erzeugt von `tools/progress.py`, nicht von Hand ändern)

Stand `nvidia`, Modul `StarshipTroopers.exe`. Grundlage: `progress/nvidia-StarshipTroopers-functions.csv`
(Funktionen laut Ghidra-Analyse, `ghidra/inventory.py`) und die Marker in `src/re/game/*.cpp`.

| | Anzahl | Anteil | Byte | Anteil |
|---|---:|---:|---:|---:|
| Funktionen gesamt | 3439 | | 818886 | |
| nachgebaut (`RE_HOOK`) | 79 | 2.30 % | 8658 | 1.06 % |
| benannt (Code oder Ghidra) | 147 | 4.27 % | | |
| CRT laut Function ID | 36 | 1.05 % | 2872 | 0.35 % |

`D3D.dll` (575 Funktionen laut Ghidra): eigene DLL (`src/d3d`), 3 von 74 Exporten nachgebaut (`SPPD_DriverInfo`, `SPPD_GUID`, `SPPD_GetRequirements`), die übrigen springen über Thunks in die Original-DLL (`D3D_orig.dll`).

## Namen aus dem Code

| Adresse | Name | Status | Byte | Datei |
|---|---|---|---:|---|
| `0x401000` | `drive_list_next` | nachgebaut | 43 | `src/re/game/cd.cpp` |
| `0x401030` | `install_option_read` | nachgebaut | 186 | `src/re/game/cd.cpp` |
| `0x4010f0` | `install_option_cdtexture` | nachgebaut | 112 | `src/re/game/renderer.cpp` |
| `0x401160` | `install_option_cdvideo` | nachgebaut | 97 | `src/re/game/cd.cpp` |
| `0x4011d0` | `install_option_cdsound` | nachgebaut | 97 | `src/re/game/cd.cpp` |
| `0x401240` | `install_option_cdmusic` | nachgebaut | 97 | `src/re/game/cd.cpp` |
| `0x4012b0` | `cd_check` | nachgebaut | 267 | `src/re/game/cd.cpp` |
| `0x4013c0` | `cd_missing_message` | nachgebaut | 21 | `src/re/game/cd.cpp` |
| `0x4013e0` | `driver_open` | nachgebaut | 239 | `src/re/game/renderer.cpp` |
| `0x401500` | `driver_enumerate` | original | 512 | `src/re/game/renderer.cpp` |
| `0x401730` | `locale_get_string` | nachgebaut | 16 | `src/re/game/locale.cpp` |
| `0x401740` | `locale_get_string_offset` | nachgebaut | 22 | `src/re/game/locale.cpp` |
| `0x401760` | `locale_set_language` | nachgebaut | 77 | `src/re/game/locale.cpp` |
| `0x4017b0` | `locale_current_index` | nachgebaut | 6 | `src/re/game/locale.cpp` |
| `0x4017c0` | `locale_entry` | nachgebaut | 13 | `src/re/game/locale.cpp` |
| `0x4017d0` | `locale_current` | nachgebaut | 15 | `src/re/game/locale.cpp` |
| `0x4017e0` | `locale_load` | nachgebaut | 190 | `src/re/game/locale.cpp` |
| `0x4018a0` | `locale_store_line` | nachgebaut | 111 | `src/re/game/locale.cpp` |
| `0x401910` | `locale_free` | nachgebaut | 80 | `src/re/game/locale.cpp` |
| `0x401960` | `locale_find_by_ext` | nachgebaut | 54 | `src/re/game/locale.cpp` |
| `0x401b10` | `game_winmain` | nachgebaut | 785 | `src/re/game/winmain.cpp` |
| `0x401e70` | `game_init` | nachgebaut | 364 | `src/re/game/init.cpp` |
| `0x401fe0` | `create_main_window` | nachgebaut | 287 | `src/re/game/window.cpp` |
| `0x402100` | `game_shutdown` | nachgebaut | 144 | `src/re/game/mainloop.cpp` |
| `0x4021b0` | `main_wndproc` | nachgebaut | 135 | `src/re/game/window.cpp` |
| `0x402240` | `game_frame` | nachgebaut | 452 | `src/re/game/mainloop.cpp` |
| `0x402450` | `display_get` | nachgebaut | 6 | `src/re/game/renderer.cpp` |
| `0x402460` | `renderer_table` | nachgebaut | 12 | `src/re/game/renderer.cpp` |
| `0x402f90` | `options_read` | nachgebaut | 61 | `src/re/game/options.cpp` |
| `0x402fd0` | `options_get` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x402fe0` | `options_apply` | nachgebaut | 64 | `src/re/game/options.cpp` |
| `0x403410` | `file_length` | nachgebaut | 51 | `src/re/game/files.cpp` |
| `0x403450` | `checksum_bytes` | nachgebaut | 27 | `src/re/game/files.cpp` |
| `0x403470` | `file_append_checksum` | nachgebaut | 220 | `src/re/game/files.cpp` |
| `0x403550` | `file_verify_checksum` | nachgebaut | 169 | `src/re/game/files.cpp` |
| `0x4037f0` | `file_exists` | nachgebaut | 40 | `src/re/game/files.cpp` |
| `0x403820` | `ini_read_section` | nachgebaut | 194 | `src/re/game/ini.cpp` |
| `0x404290` | `build_date` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x4042a0` | `build_time` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x4042b0` | `build_type` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x4042c0` | `build_version` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x4aff40` | `promote_table_load` | nachgebaut | 134 | `src/re/game/files.cpp` |
| `0x4f4130` | `sound_set_cd_path` | original | 24 | `src/re/game/cd.cpp` |
| `0x4f4150` | `music_set_cd_path` | original | 24 | `src/re/game/cd.cpp` |
| `0x52d0b0` | `video_set_cd_path` | original | 24 | `src/re/game/cd.cpp` |
| `0x5317f0` | `registry_read_struct` | original | 189 | `src/re/game/options.cpp` |
| `0x531a30` | `driver_load` | original | 283 | `src/re/game/renderer.cpp` |
| `0x531e00` | `bt_log` | nachgebaut | 81 | `src/re/game/btlog.cpp` |
| `0x531e60` | `bt_message` | nachgebaut | 94 | `src/re/game/btlog.cpp` |
| `0x531f30` | `bt_fatal` | nachgebaut | 82 | `src/re/game/btlog.cpp` |
| `0x531f90` | `log_path` | nachgebaut | 102 | `src/re/game/btlog.cpp` |
| `0x532000` | `log_create` | nachgebaut | 268 | `src/re/game/btlog.cpp` |
| `0x532110` | `log_open_append` | nachgebaut | 86 | `src/re/game/btlog.cpp` |
| `0x532170` | `log_close` | nachgebaut | 40 | `src/re/game/btlog.cpp` |
| `0x5321a0` | `log_write` | nachgebaut | 36 | `src/re/game/btlog.cpp` |
| `0x5321d0` | `log_printf` | nachgebaut | 51 | `src/re/game/btlog.cpp` |
| `0x532210` | `heap_init` | nachgebaut | 164 | `src/re/game/heap.cpp` |
| `0x5322c0` | `heap_reset` | nachgebaut | 47 | `src/re/game/heap.cpp` |
| `0x532310` | `heap_alloc` | nachgebaut | 203 | `src/re/game/heap.cpp` |
| `0x5323e0` | `heap_alloc_zero` | nachgebaut | 49 | `src/re/game/heap.cpp` |
| `0x532420` | `heap_free` | nachgebaut | 170 | `src/re/game/heap.cpp` |
| `0x532870` | `heap_pools_init` | original | 764 | `src/re/game/init.cpp` |
| `0x532b70` | `heap_pools_free` | original | 149 | `src/re/game/mainloop.cpp` |
| `0x532d80` | `input_set_exclusive` | nachgebaut | 10 | `src/re/game/winmain.cpp` |
| `0x532d90` | `input_create_all` | nachgebaut | 51 | `src/re/game/input_setup.cpp` |
| `0x532dd0` | `input_release_devices` | nachgebaut | 92 | `src/re/game/input_setup.cpp` |
| `0x532e30` | `input_read_devices` | original | 836 | `src/re/game/input.cpp` |
| `0x533180` | `input_create_mouse` | nachgebaut | 360 | `src/re/game/input.cpp` |
| `0x5332f0` | `input_create_keyboard` | nachgebaut | 398 | `src/re/game/input.cpp` |
| `0x533590` | `input_init` | nachgebaut | 67 | `src/re/game/input_setup.cpp` |
| `0x5335e0` | `input_shutdown` | nachgebaut | 127 | `src/re/game/input_setup.cpp` |
| `0x533660` | `input_poll` | nachgebaut | 200 | `src/re/game/input.cpp` |
| `0x533780` | `input_listener_free` | nachgebaut | 22 | `src/re/game/input_setup.cpp` |
| `0x5337a0` | `input_device_at` | nachgebaut | 12 | `src/re/game/input.cpp` |
| `0x5337f0` | `input_device_count` | nachgebaut | 6 | `src/re/game/input.cpp` |
| `0x533800` | `input_register_device` | nachgebaut | 23 | `src/re/game/input_setup.cpp` |
| `0x533910` | `engine_init` | nachgebaut | 394 | `src/re/game/init.cpp` |
| `0x533aa0` | `engine_shutdown` | nachgebaut | 31 | `src/re/game/mainloop.cpp` |
| `0x533ac0` | `set_instance` | nachgebaut | 10 | `src/re/game/window.cpp` |
| `0x533ad0` | `get_instance` | nachgebaut | 6 | `src/re/game/window.cpp` |
| `0x533ae0` | `set_main_window` | nachgebaut | 10 | `src/re/game/window.cpp` |
| `0x533af0` | `get_main_window` | nachgebaut | 6 | `src/re/game/window.cpp` |
| `0x533b00` | `app_set_active` | nachgebaut | 16 | `src/re/game/window.cpp` |
| `0x533b10` | `app_is_active` | nachgebaut | 6 | `src/re/game/input_setup.cpp` |
| `0x533b60` | `set_working_directory` | nachgebaut | 251 | `src/re/game/workdir.cpp` |
| `0x533f70` | `app_quit_requested` | nachgebaut | 6 | `src/re/game/winmain.cpp` |
| `0x533ff0` | `va_format` | nachgebaut | 34 | `src/re/game/winmain.cpp` |
| `0x534830` | `cpu_measure_tsc_rate` | nachgebaut | 129 | `src/re/game/profile.cpp` |
| `0x534c10` | `profile_checkpoint` | original | 175 | `src/re/game/init.cpp` |
| `0x5381c0` | `input_dispatch` | original | 43 | `src/re/game/input.cpp` |
| `0x53bf30` | `list_init` | original | 22 | `src/re/game/input_setup.cpp` |
| `0x53bf90` | `list_next` | original | 32 | `src/re/game/input.cpp` |
| `0x53c030` | `list_remove` | original | 30 | `src/re/game/input_setup.cpp` |
| `0x53c140` | `list_first` | original | 17 | `src/re/game/input.cpp` |
| `0x54ce20` | `dierr_string` | original | 26 | `src/re/game/input.cpp` |
| `0x54d5fe` | `crt_fclose` | original | 86 | `src/re/game/btlog.cpp` |
| `0x54d674` | `crt_fopen` | original | 19 | `src/re/game/btlog.cpp` |
| `0x54d687` | `crt_sprintf` | original | 82 | `src/re/game/locale.cpp` |
| `0x54d80d` | `crt_time` | original | 220 | `src/re/game/init.cpp` |
| `0x54d8e9` | `crt_fseek` | original | 140 | `src/re/game/files.cpp` |
| `0x54d975` | `crt_ftell` | original | 344 | `src/re/game/files.cpp` |
| `0x54dacd` | `crt_fwrite` | original | 266 | `src/re/game/files.cpp` |
| `0x54dbd7` | `crt_fread` | original | 232 | `src/re/game/files.cpp` |
| `0x54dcbf` | `crt_chmod` | original | 63 | `src/re/game/files.cpp` |
| `0x54e0b5` | `crt_srand` | original | 10 | `src/re/game/init.cpp` |
| `0x54e502` | `crt_fprintf` | original | 50 | `src/re/game/btlog.cpp` |
| `0x54e84a` | `crt_fscanf` | original | 22 | `src/re/game/files.cpp` |
| `0x54ed94` | `crt_abort` | original | 23 | `src/re/game/btlog.cpp` |
| `0x54edab` | `crt_fflush` | original | 59 | `src/re/game/btlog.cpp` |
| `0x559966` | `dinput_create_ex` | original | 6 | `src/re/game/input_setup.cpp` |
| `0x560b84` | `g_build_date` | global | - | `src/re/game/winmain.cpp` |
| `0x560b88` | `g_build_time` | global | - | `src/re/game/winmain.cpp` |
| `0x560b8c` | `g_build_type` | global | - | `src/re/game/winmain.cpp` |
| `0x560bb0` | `g_build_version` | global | - | `src/re/game/winmain.cpp` |
| `0x5ac3d0` | `g_locale_table` | global | - | `src/re/game/locale.cpp` |
| `0x5ac65c` | `g_input_exclusive` | global | - | `src/re/game/input.cpp` |
| `0x5ac968` | `g_app_active` | global | - | `src/re/game/input_setup.cpp` |
| `0x5b1770` | `g_cd_check_skip` | global | - | `src/re/game/cd.cpp` |
| `0x5b1774` | `g_cd_sound` | global | - | `src/re/game/cd.cpp` |
| `0x5b1778` | `g_cd_music` | global | - | `src/re/game/cd.cpp` |
| `0x5b177c` | `g_cd_video` | global | - | `src/re/game/cd.cpp` |
| `0x5b1780` | `g_cd_texture` | global | - | `src/re/game/renderer.cpp` |
| `0x5b1784` | `g_cd_found` | global | - | `src/re/game/cd.cpp` |
| `0x5b1788` | `g_cd_root` | global | - | `src/re/game/cd.cpp` |
| `0x5b1890` | `g_terrain_render` | global | - | `src/re/game/renderer.cpp` |
| `0x5b1894` | `g_terrain_render_setup` | global | - | `src/re/game/renderer.cpp` |
| `0x5b18a0` | `g_locale_index` | global | - | `src/re/game/locale.cpp` |
| `0x5b18a4` | `g_display` | global | - | `src/re/game/renderer.cpp` |
| `0x5b1b28` | `g_no_movies` | global | - | `src/re/game/winmain.cpp` |
| `0x5b1b2c` | `g_ini_max` | global | - | `src/re/game/ini.cpp` |
| `0x5b1ba8` | `g_ini_line` | global | - | `src/re/game/ini.cpp` |
| `0x5b1bac` | `g_ini_empty` | global | - | `src/re/game/ini.cpp` |
| `0x5baf2c` | `g_sound_device` | global | - | `src/re/game/winmain.cpp` |
| `0x5baf30` | `g_sound_software_only` | global | - | `src/re/game/options.cpp` |
| `0x5baf34` | `g_sound_enabled` | global | - | `src/re/game/winmain.cpp` |
| `0x5baf38` | `g_sound_latency` | global | - | `src/re/game/winmain.cpp` |
| `0x5bc0b8` | `g_log_path` | global | - | `src/re/game/btlog.cpp` |
| `0x5bc1bc` | `g_log_enabled` | global | - | `src/re/game/btlog.cpp` |
| `0x5bc1c0` | `g_log_file` | global | - | `src/re/game/btlog.cpp` |
| `0x5bc1c8` | `g_heap_tag` | global | - | `src/re/game/heap.cpp` |
| `0x5bc1dc` | `g_dinput` | global | - | `src/re/game/input.cpp` |
| `0x5bc1e0` | `g_devices` | global | - | `src/re/game/input.cpp` |
| `0x5bc1ec` | `g_device_count` | global | - | `src/re/game/input.cpp` |
| `0x5bc1f0` | `g_input_listeners` | global | - | `src/re/game/input.cpp` |
| `0x5bc310` | `g_engine_start_time` | global | - | `src/re/game/init.cpp` |
| `0x5bc420` | `g_va_buffer` | global | - | `src/re/game/winmain.cpp` |
| `0x5bc834` | `g_quit_requested` | global | - | `src/re/game/init.cpp` |
| `0x5bc838` | `g_instance` | global | - | `src/re/game/window.cpp` |
| `0x5bc83c` | `g_main_window` | global | - | `src/re/game/window.cpp` |
| `0x5bc840` | `g_working_dir` | global | - | `src/re/game/workdir.cpp` |
| `0x869d3c` | `g_main_heap` | global | - | `src/re/game/files.cpp` |
