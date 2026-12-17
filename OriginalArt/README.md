# OriginalArt

Regenerated 2026-12-16 from BumbleTales-1 `ART` (original iPhone 1 size),
replicating the layout of BumbleTalesRemastered `Assets/Graphics/Textures`
(which was converted from `ARTHD`, the Lanczos3-upscaled art).

- 155 WebPs, same relative paths as Textures, exactly half the dimensions.
- 53 stills, 87 sprite-sheet animations, 15 merged from separate files
  (CharTale01-13 from CharTaleNN-1/2/3, Splash from Splash1/2,
  InfoHelp from InfoHelp1-4).
- Frame selection matched pixel-for-pixel against the ARTHD sheets,
  including non-sequential selections: BuildingHUDAnim1-6 skip cells
  (e.g. Anim1 uses cells 0,2,3,4,5,6,8,9,10,11,12,13 of 30),
  ResourceBar2 ends on cell 38 of 39, StarHUDAnim uses
  0,1,2,6,7,8,9,10,11,12,19 of 20.
- Durations and loop counts copied as-is from Textures (preview-only;
  real frame rates live in game JSON). Identical consecutive frames are
  preserved, not coalesced.
- Lossless WebP, exact=1 (RGB under transparent pixels preserved).
- 49 ARTHD sources were never converted and stay dropped (REF images,
  icons, small variants, unused art). See retouched.json for the list.
- Flag: some ARTHD art differs from a plain Lanczos3 upscale of ART
  beyond filtering, notably MenuBG/Splash/InfoBG/OptionsBase and other
  backgrounds, which are ~15% brighter in ARTHD. AI-upscaling OriginalArt
  will not reproduce those HD-era tweaks. Full list in retouched.json.

Scripts: generate.py (mapping + generation), verify.py (structure check
against Textures: frame counts, durations, loops, half dimensions).
report.json has the per-file mapping.
