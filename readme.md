# Bagel Game Overview

## a platformer about bagel.

* custom engine in C++
* build system is CMake

## To-Do List:

### Goals for baseline functionality

The following are what I want to implement before working on player movement and physics:

* ~~main loop~~
* ~~input~~
* ~~textures/atlas~~
* ~~animation - Aseprite~~
* ~~camera~~
* ~~tile collision~~
* ~~LDtk level loading~~
* ~~tile layer rendering:~~
  * ~~Draw LDtk tile and auto-layers from their tileset with visible-range culling.~~
* ~~Asset manager:~~
  * ~~A central cache for textures, atlases, and sounds keyed by path, owning their lifetimes.~~
* ~~Entities and components~~
  * ~~A transform with previous and current position (for interpolation)~~
  * ~~sprite plus animator~~
  * ~~collider~~
* ~~Debug tooling - Dear ImGui overlay~~
  * ~~collision box visualization~~
  * ~~frame-time display~~
  * ~~pause/frame-step~~
    * ~~frame step will be very helpful for tuning jumps~~
* ~~Scene/state stack~~
  * ~~Title~~
  * ~~gameplay~~
  * ~~pause~~
  * ~~fades between them~~
* Audio - miniaudio wrapper
  * pooled SFX
  * looping music with crossfade
  * volume buses
* Text and UI
  * SDL3_ttf or a bitmap font
  * basic menu and HUD widgets
* Room/world manager - the core metroidvania system
  * Neighbor room loading
  * transitions
  * persistent world flags
    * abilities
    * opened doors
    * collected items
* Settings and saves - JSON files
  * rebinding
  * volume
  * fullscreen
  * save slots

<img src="assets/bagel.png" style="max-width: 200px;max-height:200px" alt="bagel"/>
