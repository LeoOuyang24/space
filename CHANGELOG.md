# Changelog

## TODO
* TODO: Make right click more intuitive/obvious
* TODO: Make ESCAPE open a pause menu
* TODO: reverse gravity is cool, planets need some kind of particle effect pushing away to very obviously show where the field is strong, its not intuitive like normal gravity
* TODO: Make layers have predetermined depths as opposed to hard calculated depths
* Make terrain not appear darker when camera is further away due to CameraMoveRegion
* Improve communication where players are supposed to go
* Add tutorial puzzle explaining creeping
  * Add creeping to allow better aiming
* Maybe change the controls to WASD

## 12/6/2026 Existential Crisis Update
Did a bunch of messing around for this update, searching for what I want the future of the game to be. As a result this update adds a bunch of shit that I doubt will see the light of day
* Added Terrain Modifification
  * Enabled with #define ENABLE_MODIFY_TERRAIN
  * Player will have the ability to fill up a terrain bar and draw terrain.
  * Somewhat laggy as gravity field modifications are expensive
* Added Fuel/Air
  * Enabled with #define ENABLE_FUEL
  * Basically kills the player if they move around too much while a meter goes down
  * Idea was to shorten levels to extremely small platforming puzzles where the player has to get to the end with as much fuel as possible/as many collectibles as possible
  * Still has some potential
* Added some critters
  * Crawler: will wander around aimlessly unless the player gets too close, at which point it'll face the player and freeze, if the player approaches it'll back away
    * Idea: BEEG crawler that needs to be fed a hopper to progress. Make crawlers attempt to catch hoppers
  * Hopper: Hops around aimlessly, will somewhat attempt to hop away from the player
  * Boid: A flying creature that flies in the air via extremely fast hops. Somewhat chaotic currently
  * Vine: An object that is composed of many VineNodes. They attach in a chain and have some chain physics when the player collides. Currently doesn't impact the player at all.
* `toString` conversions now take const references
* `GrapplePoint` is my attempt to implement pendulum physics, the player can left click it to swing on it
  * Works, but somewhat hard to predict due to the gravity fields.
* `GrabPoint` is basically a mario galaxy pull star but way more dynamic. You get a force applied to you every frame so the further away you are the further it launches you
* Added `GetSet` which allows a getter-setter for serializing/deserializing objects
* Reworked layer 1 of World 0. WIP. Hoping to make the area more open
  * I think I will put off working on world 1 for a while and focus on making world 0 more interesting.

## 10/9/2026 Been Too Damn Long Update
* Made some Terrain functions `const`
  * This required me to remove lazy removal of invalid planet pointers
* Objects now will not stick to terrain if they have a certain amount of total force on them. This creates a "bouncing" behavior if an object collides with terrain very hard. 

## 9/7/2026 Gravity Refactor
* Added a global frame counter (how did this not already exist?)
* Made in-air decelleration frame time based
* Refactored gravity to no longer rely on ray-casting, instead adding a block creates a gravity field around that block

## 8/12/2026 Granular Map
* Added granular terrain estimate that drastically improves perforamnce on terrain ray casting

## Post-Mia Release
* Possibly? fixed bug where you can continuously hop on circle objects
* Terrain is now much darker when in the background to differentiate between background and current level objects.

## HOTFIX 7/31/2026
* [Issue 26](https://github.com/LeoOuyang24/space/issues/26): Made explicit serialize functions for both LargePushBot and BigGearReceiver
  * Still don't have an easy workaround for child classes
* [Issue 24](https://github.com/LeoOuyang24/space/issues/24): Replaced ObjectLookup lookup functionality with std::enable_shared_from_this
  * Still kept ObjectLookup but as a unordered_set just to track global shared_ptrs.
* Fixed a bug where spawning an object on collide would still invalidate iterators

## 7/25/2026 GRAAH RELEASE #2!!!
* Make ALT-TAB works now
* Made SphereTerrain actaully render something
* Fixed a bug where terrain could be bounced off based on when it was added to storage
  * Objects in layers are now stored via a vector. This means that they are always added in the same order from the order they were spawned in
  * Possibly related TODO: Fix being able to walk off terrain
* Portals now render by passing raw texture coordinates, eliminating the need of a render texture.
* Portals now correctly show the transition between terrains.
* There is now an implementation to render objects between layers
  * `Orient::getZ` has been added as a source of truth for an object's z coordinate
  * I have not bothered to fully use it everywhere, I'll do it as it comes up
  * In order to solve the z sorting issue, the current layer will not render until all objects (really just the player) with a z higher than the layer is rendered. This causes a minor overhead as we have to iterate through all objects twice.
* Reworked Sequencers completely:
  * `Sequencer` is now a struct that is basically a linked list
    * The Nodes are `SequenceNode`, formerly `RunThis`, which are now private in `Sequencer`. 
      * They are still basically glorified wrappers to functions EXCEPT they contain a smart pointer to the next node.
    * `Sequencer` has a smart pointer to the start node and a weak pointer to the end node.
    * Users only ever mess with `Sequencer`; `Sequencer` is meant to be concatenated with itself to build long sequences.
    * `Sequencer` has `add` and `parallel` methods, which both return the calling `Sequencer`, allowing for long chains building sequences.
      * `add` appends to the `Sequencer`
      * `parallel` adds a function to the end node, or appends if the `Sequencer` is empty
    * When a function is done, the `Sequencer`'s head is set equal to the next node in the sequence. If there are no other shared pointers pointing to the previous node, it is deleted via `shared_ptr` dark arts. 
      * Due to how this works, when the last node is popped, the whole sequence becomes empty.
  * The global `Sequences` has been changed to mostly mirror these changes
* Removed the glowstone and replaced it with just a big gear, wasn't too happy with how it looked.
* Added Andrew's music
* Added another secret to layer 1 (couldn't help it)
  * Added `ArrowSign`
* Fixed an optimization issue where world 1 was laggy af on full screen. This was due to applying the outlineshader and to every layer every frame.
  * Instead, we now apply the shader once when the terrain image is loaded
  * Sadly, this does mean debug-generated terrain has no outline
* Fixed a bug where std::vector::iterators were being invalidated
* Added a visual for big gear receiver

## 6/22/2026 Messing Around, Finalizing Levels
* Added `Disintegrate` a `CircleTerrain` that disappears for a time when stepped on. Currently unused
* Added `BigGear`, a larger, carryable gear that needs to be carried to a receiver
* Added the `ObjReceiver`, an object that does something when receiving an object, basically a generalized `BarrelReceiver`
  * Added `BigGearReceiver`
* `LaserBeamer` now saves its starting location, preventing them from wandering every time we save
* Made some slightly better docs for `accessSetter`
* `GravityStream` and `GravitySwitch` have been reworked (again)
  * `GravitySwitch` is no longer used
  * `GravityStream` is now a constant stream of force that moves a player in a specific direction. 
* Added the `HOLE` block type, which has 20% more gravity. Currently unused
* Added `onDeserialize`, a function to be called specifically when an object is added in the editor 
* Removed some of the barrel tossing puzzles. They honestly feel lame af.
* Added a convenience portal to layer 4
* Finished levels for demo

## 5/26/2026 World Map UI Updates
* World Map now has a gradient ellipse for each level
  * It actually looks kinda like how I want it to look now, as opposed to a placeholder
* `StateLoader` class was added to keep track of the Game's state. This is useful because we don't ALWAYS want to render the player and the level
  * Might remove later? It kind of overlaps with `Interface`. One or the other will probably go in a future update

## 5/17/2026 Multhreading 
* When loading a world, loading is now multhreaded
  * Each layer is loaded independently into a preload stated called a PreLayer by a thread
  * Then on the main thread, each PreLayer is sequentially loaded.
  * Loading a world now goes from about 6 seconds to a little more than 1
  * A lot of lag still comes from having a lot of objects resolve physics at the beginning of a level's load
  * Loading objects in a thread prevents FrameBuffers from being made, which notably messes with Portal rendering, which is broken rn

## 5/10/2026 World Map and Level Resize
* Levels are now 3000x3000
* when in the air, only the top 75% of the player can collide with the ground, this prevents jumps from getting cut early
* GravitySwitch now applies a very strong gravitational force in one direction as opposed to flipping gravity
* Halved the strength of anti gravity
* Adjusted Level 0-1 slightly to make room for the lifepod
  * Added the lifepod object, currently unused
* Added the battery you can take out of the rover
* Added a super ass version of the world map
  * You can now swap to world 1 via it
* GlobalTerrain now reuses RenderTextures when loading textures
* Terrain now has only a 3000x3000 texture as opposed to 9000x9000. When drawn, the blocks are drawn 3 times bigger to compensate
* Outlines of terrain are now generated by shader.

## 4/19/2026, Signals Update 
* Added the `signals` system, which allows for level configs to trigger C++ code via strings
* Fixed a bug causing parallel horizontal lines to count as intersecting when they were not on the same `y`
* Added rectangular moving terrain (their collision is ass around the corners)
* Removed the `pointInRectAngle` function (literally never used and has a confusing name)

## 4/11/2026 
* Removed Barrel's Factory to prevent it from being saved in EDITOR mode.
* Improved Circle Collider's collision with terrain
* Aiming now draws an arrow
* Massively overhauled the Camera:
  * The Camera is no longer owned by Globals::Game, and instead is managed by GameCamera, a wrapper class, which Globals::Game has an instance of.
  * GameCamera has a unique queue system for queuing up camera movements for smooth transitions. `GameCamera::startQueue` will cause all camera movement options to be "queued up" in Sequences. `GameCamera::stopQueue` stop the queueing. Until all queued function calls are finished, no other camera movement is allowed.
  * This implementation has these advantages:
    * Allows for very obvious camera control. The `start/stopQueue` functions clearly delineate not only when control is grabbed but also the order in which the camera will move.
    * Allows Camera state to be checked when a movement is done, as opposed to when the sequence is made.
  * This implentation has some disadvantages:
    * Respecting the "lock" is entirely up to the developer. Any functions that may change the state need to have a big `if` at the beginning checking for lock status. Same with `queueing` status.
    * The way the whole thing works is a little unintuitive. When a camera needs to do a transition, it has to push to the front of the sequence a series of `RunThis`. However, when queueing up actions, every function call is pushed to the back. If a function wants to call a function that does a transition and add to that transition, any transition additions have to be done in reverse order.
    * Reliance on lambda captures means that if `GameCamera` goes out of scope before `Sequences`, there may be memory issues. This is unlikely, however, as `GameCamera` is only owned by the global singleton.
* Refactored `lineBlockIntersect` and `lineTerrainIntersect` to be more flexible
  * Player now only counts as `onGround` if on solid ground, all other objects can be on any non-air surface
* `Generic Spawner` now only spawns objects after first interaction
* Added a section to layer 1 of world 1 with some terrain pod stuff

## 3/24/2026 (andrew-music-demo)
* Changed how moveFunc works:
  * MoveFunc now supports being used by all classes, as opposed to just MovingTerrain
  * MoveFunc now operates not on an ever increasing counter but rather a set number of frames (kind of like how spritesheet animations loop)
* Project has been slightly reconfigured to support the move to VSCode, o7 Code::Blocks
* Added Andrew's music!! And the blank version when turned off
* Temporarily made it so the rover spawns at teh beginning for easy debugging
* Changed world 0 layer 1's layout slightly to make a gear easier to get, due to the physics changes (still way too hard lmao)
* Brought back the player facing the direction of gravity, except its the direction of terrain now

## 3/18/2026:
* Added destroy lasers and the big gravity room
* Added down gravity and point gravity

## 3/4/2026:
* Added a very cute push bot, and its big brotehr
* Added support for water, though no player-specific controls
* Added the glowstone, which spawns a portal upon being pushed by a pushbot.
* Removed angle being determined by gravity
* Invalid sprites now have an "error" sprite as opposed to a warning message
* Improved how to add new factories
* Player can slow down in the air by pressing backwards 

## 2/17/2026:
* Removed non-freefall gravity being different from freefall gravity
  * Freefall now instead determines whether or not the player faces the direction of gravity. 
  * All 360 degrees of gravity will be accounted for, regardless of freefall status
  * Freefall is now no longer a result of not being affected by ground gravity, and instead is a player-unique mechanic
    * Player is significantly more likely to leave planet gravity when in freefall
    * Freefall is automatically turned on when long jumping and boosting and lasts until landing
* Jumping normally now causes the player to face in the direction of gravity, making sticking to planets easier
* Added barrels and the ability to throw them
* Added death animation
* improved controls when in the air
* Added moving terrain!
* lasers!

## 1/21/2026:

* Self destruct now ticks down as opposed to going down straight to 0. 
* Removed running and increased time it takes to reach max speed
* Can no longer change facing while in the air, moving against the direction of facing will not slow air force
* Added a (slightly better) visual indicator for boosting
* Added laser beamer
* Added World loading
* woo 2026!

## 12/31/2025 (mvp-12-31-2025):

* Fixed minor bug with self-destruct UI not showing up

## 12/30/2025 (mia-test-12-30-2025):

* Added music
* Created Sound Library for sounds
* Added help text for resetting and interacting with objects
* Getting stuck in freefall will now eventually tell the player to press Z
* Added main menu
  * Hitting play plays a zoom out "cutscene"
  * Moved level 1 stuff around to better suit the cutscene
* Added a tutorial sign for boosting
* Added a (very bad) sprite for when boosting
* Added indicator to right-click to read signs
* Sprites no longer messes with pointers, no need!
* Added animations, and the ability to switch between them
  * Currently only applied to Rover

## 12/25/2025:

* Added respawning and resetting objects that were collected in the air
* Made terrain detection more accurate
  * Whether a block at a point is of a certain type now is now dependeng on not only itself, but also its neighbors, if the given point is on an edge
* Terrain is now rendered before entities as a temporary workaround to the depth problem
* Added boosting
* Added levels 2 and 3

## 12/17/2025:

* Levels now load player position on the 2nd line
* Added collectibles:
  * Added interface counter for collectibles
* Portal now has a gray tint if locked
* Portal locked conditions have been added, and can be deserialized/serialized
* Added Antigravity and support for more than just binary blocks
* Added long jump
* Added signs and their serializations
* Layer 1 is now fully playable!
* Turned on Antialiasing
* New background! based off a radial way of generating background stars

## 11/28/2025:

* Fixed some bugs with friction not actually affecting the individual forces
* Moving against the edge of the screen bounces players in the opposite direction, like a pong paddle
* Player movement is now a force, to make it consistent with the aforementioned behavior
* Some player movement tweeks
* Gravity affect radius is now affected by whether object is in freefall or not.
* Gravity is now a constant value
