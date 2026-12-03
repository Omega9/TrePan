# TrePan — design brief

A document for whoever produces the artwork for TrePan, human or model.
Nothing here is final code: it describes what the interface must end up looking
like so that the C++ side can reproduce it faithfully.

---

## 1. Concept

**Name.** TrePan is named after the trepan — the surgical drill used to open the
skull. The name is also a pun: the plugin "drills into" your signal, adding
tremolo, panning and a Doppler pitch shift.

**Theme.** Medical equipment that outlived its ward. Not sterile, not clinical,
not a shiny hospital product. Think of an instrument cabinet in an abandoned
surgery: enamel gone ivory and yellow, chromium plating pitted and dulled,
labels typed on a machine that has long since died. The tool still works, it has
just been left unattended for a very long time.

**Mood keywords.** Antiseptic turned sepia. Cold steel with warm decay. Focused,
not noisy. Restrained wear — patina, not ruin.

**Material vocabulary.** The instrument is a skull drill, so its residue is
part of the motif. Dried blood, dried brain and cerebrospinal fluid, mucus
residue, bone dust, bone shavings, bone shards and fragmentary bone edges are
all appropriate **as surface detail**: a stain on an enamel plate, dust in a
seam, a faint smudge near a knob, a chipped bone-coloured insert, a shaving
curled at a panel corner. They are texture, not subject matter.

**What to avoid.** No gore as a focal point, no open wounds, no skulls as
graphic elements, no red splashes across the layout. No crosses or medical
symbols like the rod of Asclepius. No cartoonish "sci-fi lab". No neon, no
glass-frosted cards, no gradient mesh. Nothing that would make the plugin
unusable in a serious session: the interface stays calm and legible even with
biological residue present.

**Generator policy.** Biological detail is permitted but optional. If the policy
of the image model forbids blood, brain tissue or mucus, generate the same
compositions without it — patina, bone dust and shavings carry the concept on
their own. Each texture prompt in section 6 therefore has a "clean variant"

---

## 2. Logo

The symbol is a **trepan burr**: a short cylindrical bit with a cross-shaped
handle and a tapered, fluted tip, drawn in side view.

Requirements:

- Reads correctly at **32 x 32 px** in a plugin list and at **220 x 220 px**
  on the About card.
- Monochrome-capable: must survive being flattened to one colour for the
  title-bar and for the VST3 store listing.
- Silhouette is more important than detail. At small sizes it should be
  distinguishable by the cross handle alone.
- Style: engraved or etched line, consistent stroke width, slight bevel so it
  reads as metal, not as a flat icon.
- Optional variants worth generating: outline only, filled, and with a subtle
  rust bloom along one edge.

Suggested compositions: bit vertical, handle at the top, or bit tilted 30°
clockwise as if resting on a table.

---

## 3. Palette

> **State of the code.** The palette below is the target. As of 1.2.0 the
> implementation still uses a cold blue-grey scheme; switching `tmTheme` to
> these values is the first step of the graphics pass and is done separately.

Doubles as the reference for `tmTheme` in `Source/LookAndFeel.h`, so the values
below are the ones the code will use.

| Token | Hex | Use |
|---|---|---|
| `bg` | `#171410` | Window background, deep warm black-brown |
| `panel` | `#211c15` | Section and bottom-panel plates, aged enamel |
| `panelHi` | `#2a241b` | Raised elements: combos, dice button, About card |
| `stroke` | `#3d3426` | Hairline borders, panel edges, dividing lines |
| `text` | `#e8dcc0` | Primary text, labels under knobs, values |
| `textDim` | `#9a8a6c` | Secondary text, captions, units |
| `tremColor` | `#c8a24a` | Tremolo accent — brass |
| `panColor` | `#8fa9a0` | Auto-Pan accent — oxidised steel |
| `dopColor` | `#a4705a` | Doppler accent — dried blood on tissue paper |
| `warn` | `#c8553d` | Warnings, clipping |
| `grime` | `#141109` at 4–8 % alpha | Patina overlays, edge dirt |
| `residue` | `#5c3b2e` at 6–12 % alpha | Dried biological stains on panels |
| `bone` | `#cdbf9c` | Bone dust, shavings, chipped inserts |

Accents are deliberately desaturated. The whole interface should look like
something printed on yellowed paper, not lit by LEDs.

---

## 4. Layout and sizes

Base window is **1000 x 700**, resizable from **900 x 620** to **1800 x 1100**.
All measurements are in pixels at 100 % scale; everything is laid out
proportionally, so artwork must be provided for 100 %, 150 % and 200 %.

This is the layout implemented in `Source/PluginEditor.cpp` as of version 1.2.0.
It is the reference the artwork must fit, not a proposal.

```
+-------------------------------------------------------------+
| Header 58 px: logo + title                                 |
+-------------------------------------------------------------+
| Shared stage, 150-260 px (40 % of free height): dot + path    |
+------------------------------------------+------------------+
| TREMOLO          | AUTO-PAN         | DOPPLER    (3 columns)|
| up to 352 px     |                  |                        |
+------------------------------------------+------------------+
| Bottom panel 92 px: WET DRY IN OUT | meter | Reset / Edge   |
+-------------------------------------------------------------+
```

Key element sizes:

| Element | Size | Notes |
|---|---|---|
| Rotary knob (large) | 68–92 px | Depth, Rate, Phase, Width, Center, Pan Law, Position |
| Rotary knob (compact) | 54 px inside an 86 px column | WET, DRY, IN, OUT |
| Toggle | 40 x 22 px | Module ON, Free/Beat |
| Combo box row | full column width, 25 px | Waveform, Stereo, Mode, Retrigger, Edge |
| Level meter | 22 px wide | Two vertical bars |
| Dice button | 36 x 36 px | Header, right edge |
| Title | 34 pt bold | Clickable, opens the About overlay |
| About card | 420 x 210 px | Centred overlay, closes on click |
| Per-module LFO view | 40 px tall | Inside each module column |
| Status strip | 4 px | Above each module column, lit when the module is on |

---

### Behaviour the artwork must respect

- All three modules start **disabled**; the interface must look correct in the
  fully idle state, not only when lit.
- Beat divisions run from **8/1** (slowest) to **1/128** (fastest); `1/1` is the
  default. The Rate knob is a rotary control with no printed scale.
- The stage dot moves horizontally with Auto-Pan, brightens with Tremolo and
  changes **size** with Doppler (larger while the source approaches). Its path
  line follows the Pan Law setting.
- The About overlay shows: Version, Author, Website (a link), Framework,
  Vibes. Its artwork is one plate plus text; no icons inside the card.

---

## 5. Element treatments

**Panel.** Aged enamel plate: base `panel`, subtle vertical gradient, lighter
top edge, a one-pixel `stroke` border, and a faint grime wash near the bottom
corners. Optional: a single dried stain in `residue` off-centre and a thin
drift of bone dust along the lower seam. No gloss, no reflections.

**Knob.** Three parts, each drawn separately:

- **Track**: an arc, `stroke` colour, 2–3 px, ends at 7 o'clock and 5 o'clock.
- **Pointer**: a short line from the centre outward, `text` colour.
- **Body**: a recessed disc, darker than the panel, with a narrow highlighted
  rim on the upper-left and a soft shadow on the lower-right. Metal, not glass.

Accent arc (the filled portion) uses the accent colour of that knob's module.
Aging: a slight unevenness in the rim, as if the chrome wore through.

**Toggle.** A rocker switch in a recessed slot. ON state: the rocker is pressed
to the right and the accent LED next to it is lit dimly, not brightly.

**Combo box.** A label-plate style: flat dark plate, hairline border, small
triangle arrow on the right, text in `text`. Popup: `panel` background with
`panelHi` highlight row.

**Level meter.** Two thin vertical bars with an etched scale. Green to amber to
`warn`; the bar itself should look like a mechanical needle slot, not a modern
LED ladder.

**Stage (the visualiser).** A dark glass viewport set into the panel: faint
grid lines, L / C / R captions in `textDim`. The path line is a thin stroke in
the module colour, the dot is a small circular object with a glow only when
its Tremolo level is high.

**Tooltip.** A small paper label: `panelHi` background, hairline border, 11 px
text, no shadow or fade.

---

## 6. Prompts

Each prompt is self-contained. Send them one at a time, keep the same seed where
the generator allows it.

### 6.1 Logo — primary

> Vector-style logo for a music plugin called TrePan. The symbol is a surgical
> trepan drill burr in side view: a short cylindrical bit with a cross-shaped
> handle at the top and a tapered fluted tip pointing down. Engraved line art
> with a subtle metal bevel, drawn in ink and graphite on aged ivory paper.
> Muted brass and cold steel edges, light patina, no background clutter. Reads
> clearly as a small icon, silhouette-first, no text, flat off-white background,
> centered, square composition, high contrast for use at 32 px.

### 6.2 Logo — variants

> The same trepan drill burr logo, three variants on one sheet: outline only,
> solid silhouette, and a lightly rusted version with oxidation along the upper
> edge. Monochrome-safe, same stroke weight, same silhouette. No text, white
> background, arranged in a row with equal spacing.

### 6.3 Full interface reference

> UI design for a professional audio plugin, 1000 by 700 pixels, landscape
> proportions, dark aged medical aesthetic. Deep warm black-brown background,
> aged ivory enamel panels with a faint vertical gradient, hairline borders.
> Three vertical module columns titled TREMOLO, AUTO-PAN, DOPPLER, each with a
> row of circular rotary knobs with thin arcs and short pointers, small toggle
> switches, and dark dropdown plates. Above the columns a wide dark glass
> viewport with faint grid and L / C / R captions. Below, a bottom bar with four
> compact knobs labelled WET DRY IN OUT, a pair of thin vertical level meters,
> and three small controls. Header shows a small engraved trepan dagger icon and
> the word TrePan in a bold serif. Restrained patina, slight grime in panel
> corners, no neon, no gloss, no blood, calm and legible. Flat front elevation,
> no perspective, no shadows cast outside the panels.

### 6.4 Component sheet

> Sheet of isolated UI components for the dark aged-medical audio plugin above,
> arranged on a neutral background: one large rotary knob (92 px) with recessed
> metal disc, thin arc track and short pointer; one compact rotary knob (54 px);
> one rocker toggle switch 40 by 22 px in OFF state and one in ON state with a
> dim amber indicator; one dropdown plate with hairline border and small
> triangle; one thin vertical level meter bar with etched scale; one small round
> dice button 36 px; one 420 by 210 px About plate with an empty text area. Same palette and lighting throughout, material is worn
> chrome and aged enamel, consistent stroke weight, no text labels.

### 6.5 Residue and bone overlays (optional)

> Sheet of subtle seamless overlay textures for the aged-medical plugin: dried
> blood stains and smear edges, dried brain and mucus film, fine bone dust,
> bone shavings and small bone shards with fractured edges. Very low contrast,
> desaturated brown and ochre, made to sit at 6 to 12 percent opacity over dark
> enamel. No gore as a focal point, no splashes across the frame, texture study
> only, neutral background.

> Clean variant of the same sheet if biological matter is not permitted:
> patina, dust, bone dust and fractured edges only.

### 6.6 Texture assets

> Seamless tileable textures, four separate sheets, neutral and subtle: aged
> enamel with fine crazing cracks in ivory, patina on chromium plating,
> fine dust and paper fibre on off-white paper, and faint dried-out ink
> smudges. All desaturated, low contrast, no objects, suitable for overlaid
> grime layers at 4 to 10 percent opacity.

> Clean variant of the sheet above if biological residue is not permissible:
> the same four textures without stains.

---

## 7. What the code needs back

To translate the artwork faithfully the implementation needs, for each asset:

- a PNG with an alpha channel;
- 100 %, 150 % and 200 % scale;
- names matching the table in section 4 (`knob_large`, `knob_compact`,
  `toggle_off`, `toggle_on`, `dice`, `logo`), so they drop onto the code
  without edits.

Everything that can be drawn with vector paths should stay vector — knobs,
toggles and the stage grid are all parameterised, and a bitmap for them would
blur on a HiDPI display. PNGs are only required for textures, the logo and
any element where a hand-drawn edge matters.
