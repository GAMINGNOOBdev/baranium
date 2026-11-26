# Changelog

> [!NOTE]
> Only changes from v2025.6.14 and above will be noted.
> Sadly since I forgot to really add any changelogs prior to the v2025.6.14 release.

## v2025.6.14

## Additions
- Added functionality to more precise internal types (i.e. uint64, int64, etc.)
- Added variable assignment though expressions
- Added timestamps to log outputs
- Added functional break and continue statements
- Renamed some old type names to keep a consistent naming scheme

## Fixes
- Improved logging system
- Variable arithmetics now function properly (negative number addition now works correctly)
- Overall code cleanups

## v2025.6.29

## Fixes
- Fixed string comparisons not working
- Some very small memory usage improvements for strings

## v2026.6.22

## Additions
- Project manager now can chain commands (i.e. `barrel build run` will run `build` and then `run`, works with any cmd)

## Fixes
- Project manager now no longer crashes due to invalid pointers

## v2026.11.14

## Additions
- initial architecture for arrays and later on structs

## Fixes
- idk man a bunch of stuff
- scopes work properly
- shadowing for variables
- actually working arithmetics and token parsing (yea fr this time.)
- compiler works
- arrays dont yet so pls gimme a bit

## v2026.11.26

## Additions
- added (currently non functional) array example

## Fixes
- GLOBAL VARIABLES GET INITIALIZED EVEN WITH EXTENSIONS NOW
- improved project manager command daisy-chaining
- automatic lib updates on build
- fixed config parsing
- better exit fail codes for all
- removed unused/scrapped %% array length operator
