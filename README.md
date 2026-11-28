# Text-based Restaurant Management Game

A console restaurant simulation written from scratch in C, with no third-party
dependencies. Single buildable file, ~960 lines.

Inspired by casual restaurant-management mobile games; all code and design are
original.

## What it does

You run a small street-food stall. Each day you have a fixed amount of time to
take orders, assemble food, and serve customers before they lose patience.

- **Burrito assembly** — a multi-step build: bread → toppings → roll → wrap → toast
- **Sides** — fries and cola, each with their own short assembly sequence
- **Inventory** — 7 ingredients and 3 packaging supplies, restocked between days
- **Customers** — random orders with patience countdowns; walking off loses the sale
- **Upgrades** — auto meat cutter, larger shop capacity, price modifiers
- **Multi-day loop** — money accumulates across days, upgrades persist

## Design notes

**Finite state machine.** The main loop is driven by a `GameState` enum
(`MAIN_MENU`, `PLAYING`, `UPGRADE_SHOP`, `GAME_OVER`). Food assembly has a second
state machine (`BurritoState`) so a partially built burrito is a representable,
inspectable state rather than a pile of booleans.

**Central state object.** All mutable state lives in a single `Game` struct passed
by pointer. There are no globals, which keeps the game state serialisable and
makes "reset" a matter of re-initialising one struct.

**Constraint-satisfied randomisation.** Customer orders are generated randomly but
guaranteed valid: every customer wants at least one item, and every burrito order
includes at least one topping. Without this, generated orders are occasionally
unservable.

## Build

```
gcc shawarma.c -o shawarma
./shawarma
```

Windows only (uses `<windows.h>` for `Sleep` and screen clearing). For Linux/macOS,
replace `Sleep(ms)` with `usleep(ms * 1000)` and rewrite `clear_screen()`.

## Known limitations

- Timing is driven by `Sleep()` inside the game loop, so the customer patience timer
  is tied to how fast the player types rather than wall-clock time.
- Mixed `scanf` / timed updates mean the input buffer can hold stray characters after
  a multi-character entry.
- Everything is in one file; splitting into `game.c`, `ui.c`, and `logic.c` would
  make the boundaries clearer.

## What I'd do next

1. Decouple the timer from the input loop (non-blocking input, real wall-clock ticks)
2. Split into modules and add a small test harness for the order-validation logic
3. Persist game state to disk so a session can resume
