# Thunee for PSP — C++ starter project

This project is a first playable framework for PSP 2000/3000 using PSPSDK.

## Build
Run `make` in a PSPSDK environment. The output is `EBOOT.PBP`.

## Controls
- D-pad Left/Right: select a card
- Cross: start a hand / play selected card
- Triangle: instructions
- Circle: back or exit

## Important status
This is **not yet a complete traditional Thunee implementation**. It has a 24-card deck, four hands, random trump, basic AI card selection, card-point counting and a last-trick bonus. Bidding, Jodi/Thunee calls, proper clockwise trick leadership, partnership scoring rules and full match progression still need to be implemented and tested. Do not treat the current scoring as tournament-accurate.
