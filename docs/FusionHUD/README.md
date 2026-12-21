# WRF 2.0 R23 - Fusion HUD integration

The optional callback is now named `root.FusionHUD.itemRequirements()`. Its arguments and return fields are unchanged. Update both the plugin and the UI caller together. The inventory R06 overlay uses a separate patch after this integration.

## Source integration

Use the default-package class in `as3/WRFRequirements.as`. The attached patch script identifies exact bytecode anchors for the earlier CSF build. These are the equivalent source edits in `FusionItemCondition`. The local names below describe the existing values.

1. In `Tick`, immediately after obtaining the optional itemCardRows array, call `extra = WRFRequirements.rows(_code, extra, node)`. After the existing `Set(health, node, extra)`, call `WRFRequirements.sync(_menu, node)`.
2. At the end of `AfterCardRedraw`, call `WRFRequirements.sync(_menu, node)` after the existing conditional Set. A first pass can run before the damage holder exists.
3. In `Set`, use `WRFRequirements.cacheValue(item)` for the value portion of each extra row's cache key. This includes the icon, level, eligibility and icon availability for WRF rows. Other rows retain their string value.
4. At the end of `Render`, call `WRFRequirements.display(_extra, extraEntries, _rows, conditionClip, dpsClip, pitch)`. Here extraEntries contains the rendered extra clips in input order. The helper places the row below condition or at the top when condition is absent. It moves following clips by one pitch and preserves right alignment. Keep the existing clip cleanup when rebuilding the card.

## Interface

WRF binds `root.FusionHUD.itemRequirements()` when the Pip-Boy opens. It reads the current selection through Fusion HUD's pipboySelection API and verifies the stack and extra-data identity. No arguments are required. The helper skips inline tabs and clears its previous selection before polling.

- Missing callback or empty result leaves the original extra rows in place.
- Optional `cells` contains one or two objects with `tag` (string), `level` (number) and `unmet` (boolean). Skill comes first, then strength. An ammunition card can supply only a strength cell. The label uses the game's `$REQUIRES` string.
- The helper tries `listIcon("fhl:" + tag, 0, -1)`, then the corresponding fhg glyph and finally a built-in drawing. No external icon files are bundled.
- Optional `damage` contains six final rounded values indexed by damageType minus one. A negative entry requests the native base value times `factor`. This factor already includes the WRF skill and optional CSF condition multipliers. Apply it only to missing entries. Keep native InfoObj values unchanged to avoid compounding on redraw.
- The display helper checks the selected node, damage holder and field count before updating Value_tf. FusionDps uses the sum of the displayed damage values and the existing fire rate convention. The reference SWF targets the current holder structure and icon frames. Prefer a direct damage renderer hook if your branch exposes one.

## Reproduce the reference build

Start with `Interface/Fusion/PipboyTabs.swf` from my earlier CSF R100b review archive. Copy it to `base.swf` beside this README. The script checks the input hash before patching. The CSF panel source here is unchanged from R100b.

Tested with Apache Flex 4.16.1, playerglobal 11.0, JDK 21, FFDec 26.5.0 and Python 3. Set PLAYERGLOBAL_HOME to the parent directory of the 11.0 folder. Run from this directory using the FFDec installation's own ffdec.jar and libraries.

```text
mxmlc -target-player=11.0 -swf-version=13 -static-link-runtime-shared-libraries=true -output=row.swf -source-path+=as3 -includes=WRFRequirements as3/CSFJuryPanel.as
python scripts/patch-requirements.py base.swf rebuilt.swf /path/to/ffdec.jar row.swf
```

Compare the exported WRFRequirements, FusionItemCondition and CSFJuryPanel classes. Compiler metadata can differ between builds. The reference input SHA-256 is `360eb3f6d48437416daab8927a4701e0fad596631809a25d1d477f009891b830`. The optional local inventory overlay is applied separately after this step.

## Validation

R23 was built with the public HUD headers at 840301941372e431c7031aba7b524e3d2f7ef0fb. Compared with the previous combined inventory R06 build, the FFDec exports of FusionInventoryList, FusionProviderInv, FusionItemCondition and CSFJuryPanel match. WRFRequirements differs only in the callback name. Testing with a matching official HUD release is pending.

Suggested checks after merging include opening the inventory without WRF, switching between stacks of the same form, checking one and two requirement cells, selecting ammunition, and reopening the CSF panel. Check that the original card returns on a non-weapon selection.

The reference SWF contains Fusion HUD work by Bryant-21 and contributors. WRF and CSF additions are supplied by h_wushen under GPL-3.0-only. The attached license covers the project additions. This archive is for integration review.
