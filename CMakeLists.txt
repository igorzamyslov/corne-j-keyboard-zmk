# Copyright (c) 2025 The ZMK Contributors
# SPDX-License-Identifier: MIT

# Built into the app target so the ZMK include paths are available.
target_sources_ifdef(CONFIG_GAMING_LEDS app PRIVATE src/gaming_leds.c)
# Key behaviors only run on the central (left) half, like ZMK's own.
if((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  target_sources(app PRIVATE src/tap_gap.c)
endif()
