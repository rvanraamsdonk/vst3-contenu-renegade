# Editor design

The window is drawn at a base size of 1100 x 336 (432 with the keyboard) and scaled as a whole (Size, 75 to 200%).

- **Panel (y 40 to 336):** the 342A's layout and legends: CONTROLLERS, MODULATION, OSCILLATORS, FILTER with the
  CONTOUR GENERATOR above it, MIXER. Black textured panel, cream legends, blue slider caps, black knobs, lever switches.
  The Contenu ring mark sits where the original carries its logo; "RENEGADE" bottom left. The CONTOUR lamp glows amber.
- **Top bar (y 0 to 40):** the Contenu bar shared by all Contenu instruments, laid out per Origin's settings standard
  (`docs/settings-standard.md` in the Origin repo): badge, preset arrows, LCD readout (preset, last control moved),
  SAVE, KEYS, settings cog, the quiet "contenu" mark, menu.
- **Settings sheet (cog):** only what the instrument does not have. THIS PROGRAM (stored in presets): velocity to
  loudness, velocity to filter. INSTRUMENT (saved with the project): bend range, drift. Defaults leave the hardware's behaviour.
- **Menu:** delete preset, presets folder; Size; Audio and MIDI settings (standalone); Owner's manual, About. Nothing
  that has a key or a control on the panel.
- **About:** the kit's About box with "How this was made" (the story page) and the licences.
- **Keyboard:** five octaves, C1 to C6 (middle C is C3, as in Cubase), as the other Contenu instruments; KEYS shows it.

Colours and type come from the Contenu kit (`contenu/ui/Tokens.h`, `contenu/DESIGN.md`) plus the panel colours at the
top of `plugin/PluginEditor.cpp`. Check the editor without a host with `ui_snapshot` (scenes: default, keys, settings,
about, story).
