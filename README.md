# Stash Bag for Kerosene

A story-mode add-on for [Kerosene](https://github.com/ACDevkit/Kerosene). Add marked bills, jewelry or drugs to a stash bag that Jason or Lucia is carrying on Xbox game build **1.0.2.1**. The bag must already contain the loot you want to increase.

## Download and install

[Download Stash Bag v0.2.1](https://github.com/Maxello1/kerosene-stash-bag/releases/download/v0.2.1/StashBag-v0.2.1.zip) · [Repository copy](https://raw.githubusercontent.com/Maxello1/kerosene-stash-bag/main/downloads/StashBag-v0.2.1.zip)

1. Close the game and extract the ZIP.
2. Drag the included `mods` folder into your VODKA or Larp folder. Check that `StashBag.asi` is beside `Kerosene.asi`. Replace the existing `StashBag.asi` if you're updating.
3. Start the game, open Kerosene (**F4** by default) and choose **Addons → Stash Bag**.

## Use the add-on

Choose **Inspect Equipped Bag** to count all the loot in your bag. Add **1, 10, 50, 100, or 1,000** units at a time. In a mixed bag, the add-on increases only the existing type with the lowest item ID. It checks the same bag again and reports how many units the game added. The dollar value depends on the loot.

The add actions carry Kerosene's **EXP** badge. Enable **Experimental Options** in Kerosene if the rows are locked. To uninstall, close the game and remove `StashBag.asi`.

## Build from source

Install the Visual Studio **Desktop development with C++** workload and clone [Kerosene v0.13.5-alpha](https://github.com/ACDevkit/Kerosene/tree/v0.13.5-alpha). Put this directory next to the `Kerosene` checkout, or set `KEROSENE_SDK` to the checkout's root. The build also works from `examples\stash-bag-addon` within Kerosene.

```bat
build.cmd
build.cmd test
```

The first command builds `build\StashBag.asi`. The second checks menu quantities, bag selection, and full and partial additions without launching the game.

## Verification

Version 0.2.1 was built with Kerosene 0.13.5-alpha and ViceHook 0.15.0. It includes a [Workshop manifest](https://kerosene.gg/docs/addons/) and keeps API 1.1 as the minimum. The packaged add-on loaded in a test harness using API 1.1, 1.2 and 1.3. Simulated inventory tests cover Jason and Lucia, all five marked-bill IDs in Kerosene's catalog, jewelry, drugs, mixed bags and split stacks. In-game confirmation of marked bills and drugs is still pending.

The add-on uses the game's inventory transaction and checks the executable signatures for build 1.0.2.1 before submitting it. [VISE's inventory notes](https://github.com/letilav0/VISE/blob/main/docs/re-deep/inventory-weapons-combat-1.0.2.1.md) describe the inventory API used to locate carried items.
