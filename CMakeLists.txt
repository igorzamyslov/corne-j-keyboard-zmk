# Copyright (c) 2025 The ZMK Contributors
# SPDX-License-Identifier: MIT

# Built into the app target so the ZMK include paths are available.
target_sources_ifdef(CONFIG_GAMING_LEDS app PRIVATE src/gaming_leds.c)
# Key behaviors only run on the central (left) half, like ZMK's own.
if((NOT CONFIG_ZMK_SPLIT) OR CONFIG_ZMK_SPLIT_ROLE_CENTRAL)
  # Must link before ZMK's own sources so its listener runs before hid_listener;
  # module sources are added to the app target first.
  target_sources_ifdef(CONFIG_KEY_PACER app PRIVATE src/key_pacer.c)
  target_sources(app PRIVATE src/layer_latch.c)
endif()
