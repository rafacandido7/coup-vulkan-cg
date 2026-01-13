# ✅ Project To-Do — _Coup (Vulkan Edition)_

core → project foundation (configs and utils, everything can use core)
game → Coup rules
presentation → translates /game rules into visual events
engine → how to draw and animate things
assets → visual data (textures, fonts)
shaders → GPU programs
ui → buttons and overlays
external → third-party libraries

## Phase 0 — Project Setup

-   [x] Create Git repository
-   [x] Define language (C++)
-   [x] Setup CMake build system
-   [x] Add third-party libraries:

    -   GLFW (window & input)
    -   glm (math)
    -   stb_image (textures)

-   [x] Define project folder structure
-   [x] Verify build pipeline (empty window)

---

## Phase 1 — Vulkan Core Initialization

-   [x] Create Vulkan instance
-   [x] Create window surface (GLFW)
-   [x] Select physical device
-   [x] Create logical device and queues
-   [x] Create swapchain
-   [x] Create image views
-   [x] Create render pass
-   [x] Create framebuffers
-   [x] Create command pool
-   [x] Allocate command buffers
-   [x] Create synchronization objects (semaphores & fences)

**Checkpoint:** window opens and clears with a solid color ✅ DONE

---

## Phase 2 — 2D Graphics Pipeline

-   [x] Define orthographic projection
-   [x] Create quad vertex buffer
-   [x] Create index buffer
-   [x] Create uniform buffers (projection matrix)
-   [x] Create descriptor set layout
-   [x] Create descriptor pool
-   [x] Create graphics pipeline
-   [x] Write shaders:

    -   Vertex shader (position + UV)
    -   Fragment shader (texture sampling)

-   [x] Compile shaders to SPIR-V

**Checkpoint:** render a white quad on screen ✅ DONE

---

## Phase 3 — Textures & Sprites

-   [x] Load textures using stb_image
-   [x] Create Vulkan image resources
-   [x] Create image views
-   [x] Create texture sampler
-   [x] Update descriptor sets
-   [x] Render textured sprites
-   [x] Implement basic sprite system (position, scale)

**Checkpoint:** render a card sprite ✅ DONE

---

## Phase 4 — Basic UI System

-   [x] Implement mouse input handling
-   [x] Implement clickable buttons
-   [x] Highlight active player
-   [x] Render text (bitmap font / sprite atlas)
-   [x] Display game status messages
-   [x] Define fixed table layout (player areas)

**Checkpoint:** interact with UI buttons ✅ DONE

---

## Phase 5 — Game Data Model

-   [x] Define card types (Duke, Assassin, Captain, Ambassador, Contessa)
-   [x] Implement Card structure (type, revealed state)
-   [x] Implement Player structure (influences, coins, alive)
-   [ ] Implement Deck management (shuffle, draw, return card)
-   [x] Implement coin system
-   [x] Initialize game state (players, deck, coins)

**Checkpoint:** correct initial game setup ✅ MOSTLY DONE (missing Deck management for card swapping)

---

## Phase 6 — Game State Machine

-   [x] Define game phases:

    -   TurnStart
    -   WaitingAction
    -   WaitingBlock
    -   WaitingChallenge
    -   RevealCard
    -   Resolving
    -   GameOver

-   [x] Implement state transitions
-   [x] Track current player
-   [x] Handle turn progression
-   [x] Pause game logic during modal states

**Checkpoint:** full turn flow without rules ✅ DONE

---

## Phase 6.5 — Challenge & Card Reveal System

-   [x] Detect action challenges
-   [x] Identify challenged player
-   [x] Identify required card type
-   [x] Transition to `RevealCard` phase
-   [x] Render revealed card (center overlay)
-   [x] Display challenge result message
-   [x] Block background input
-   [x] Wait for user confirmation
-   [~] Apply challenge outcome:

    -   [ ] If successful: return card to deck, shuffle, draw replacement
    -   [x] If failed: mark card as revealed and remove influence

**Checkpoint:** visible card reveal during challenges ✅ MOSTLY DONE (missing card swap system on successful challenge)

---

## Phase 7 — Game Rules Implementation

### General Actions

-   [x] Income (+1 coin)
-   [x] Foreign Aid (+2 coins, blockable by Duke)
-   [~] Coup (7 coins, mandatory at 10+) — implemented but missing mandatory rule at 10 coins

### Character Actions

-   [ ] Duke — Tax (+3 coins)
-   [ ] Assassin — Assassinate (3 coins, kill target)
-   [ ] Captain — Steal (take 2 coins from target)
-   [ ] Ambassador — Exchange (draw 2, return 2)

### Counteractions & Challenges

-   [~] Implement valid blocks (Duke blocking ForeignAid is partially implemented)
-   [x] Allow challenges to actions
-   [x] Allow challenges to blocks
-   [x] Handle influence loss
-   [ ] Enforce mandatory Coup rule (10+ coins)
-   [ ] Contessa blocks Assassinate
-   [ ] Captain/Ambassador blocks Steal
-   [ ] Proper card verification on challenge (currently simplified)

**Checkpoint:** rules fully match Coup rulebook ⚠️ IN PROGRESS (base working, missing character actions and complete counteractions)

---

## ⚡ NEXT PRIORITIES (in order of importance)

### 🔴 CRITICAL - Complete Base Rules

1. **Implement Deck Management System**

    - [ ] Create Deck structure (15 cards: 3 of each type)
    - [ ] Implement shuffle
    - [ ] Implement draw (take card from deck)
    - [ ] Implement return card (return card to deck)
    - [ ] Use deck in game initialization (distribute cards from deck)
    - [ ] Implement card swap after successful challenge

2. **Implement Character Actions**

    - [ ] Duke — Tax (+3 coins)
    - [ ] Assassin — Assassinate (3 coins, choose target, target loses influence)
    - [ ] Captain — Steal (steal 2 coins from target)
    - [ ] Ambassador — Exchange (swap cards with deck)

3. **Complete Block System**

    - [ ] Contessa blocks Assassinate
    - [ ] Captain/Ambassador blocks Steal
    - [ ] Correctly verify which card is needed for each block

4. **Implement Mandatory Rules**
    - [ ] Mandatory Coup at 10+ coins (disable other actions)
    - [ ] Validate if player has correct card on challenge (not just assume)

### 🟡 IMPORTANT - UI/UX

5. **Improve Text System**

    - [ ] Implement real text rendering (not just colored placeholders)
    - [ ] Show game state messages clearly
    - [ ] Show who is waiting for decision

6. **Buttons for New Actions**
    - [ ] Add buttons for Tax, Assassinate, Steal, Exchange
    - [ ] Update layout to accommodate new buttons
    - [ ] Add target selection for Assassinate and Steal

### 🟢 OPTIONAL - Polish

7. **Card Verification System**
    - [ ] On challenge, automatically verify if player has the card
    - [ ] Show correct result based on actual cards
    - [ ] Prevent impossible bluffs (player without alive cards)

---

## Phase 8 — Gameplay Testing & Polishing

-   [ ] Play full matches
-   [ ] Test edge cases (coin limits, double loss)
-   [ ] Test player elimination
-   [ ] Fix state inconsistencies
-   [ ] Ensure no deadlocks or soft locks
-   [ ] Test all character actions
-   [ ] Test all blocks and challenges
-   [ ] Test deck management (shuffle, draw, return)

---

## Phase 9 — Delivery & Presentation

-   [ ] Clean up repository
-   [ ] Write README:

    -   Project description
    -   Technologies used
    -   Build & run instructions
    -   Controls explanation

-   [ ] Prepare screencast script
-   [ ] Record video:

    -   Vulkan pipeline overview
    -   Shader explanation
    -   Gameplay demonstration
    -   Show all game rules working

-   [ ] Submit project before deadline

---

## 📌 Major Milestones

-   ✅ Vulkan window working
-   ✅ Quad rendering
-   ✅ Sprite rendering
-   ✅ Interactive UI (mouse input, buttons, layouts)
-   ✅ Turn flow implemented (state machine working)
-   ✅ Challenge with card reveal (modal, overlay, input blocked)
-   ⚠️ Basic game loop working (Income, ForeignAid, Coup functional)
-   ⏳ Character actions implementation (next critical step)
-   ⏳ Deck management system (required for Ambassador and challenges)
-   ⏳ Full counteractions (all blocks)
-   ⏳ Full playable match with all rules
-   ⏳ Testing & polish
-   ⏳ Final delivery

---

## 📊 Overall Project Status

**Estimated Progress: ~65%**

### ✅ Completed

-   Complete Vulkan 2D engine and functional
-   Sprite and texture rendering system
-   UI system with mouse input and clickable buttons
-   Game state machine working
-   Turn and progression system
-   Basic actions (Income, ForeignAid, Coup)
-   Challenge and card reveal system
-   Action history system
-   Visual timer for decisions
-   Fixed player layout (N/S/E/W)
-   Simple bots for testing

### ⚠️ In Progress / Incomplete

-   Deck management (critical for Ambassador and card swapping)
-   Character actions (Tax, Assassinate, Steal, Exchange)
-   Complete block system (Contessa, Captain/Ambassador)
-   Correct card validation in challenges
-   Mandatory Coup rule at 10 coins
-   Real text rendering (currently using colored placeholders)

### ❌ Not Started

-   Complete testing of all rules
-   Final polish
-   Documentation (detailed README)
-   Presentation video

---

## 🔧 Technical Notes / Implementation Details

### Main Files

-   `src/game/GameState.hpp/cpp` - Pure game logic (state machine, rules)
-   `src/game/SceneCoup.hpp/cpp` - UI + logic integration (1066 lines)
-   `src/engine/vulkan/*` - Vulkan rendering engine
-   `assets/textures/cards/*` - Card and UI sprites

### Current Phase System

```
TurnStart → startAction() →
  ↓
WaitingBlock (if action can be blocked) →
  ↓
WaitingChallenge (if blocked or action is challengeable) →
  ↓
RevealCard (if challenged) →
  ↓
Resolving (apply final effect) →
  ↓
TurnStart (next player)
```

### Implemented Actions

-   `ActionType::Income` - always resolves without block/challenge
-   `ActionType::ForeignAid` - can be blocked by Duke, resolved
-   `ActionType::Coup` - always resolves without block/challenge, requires target

### Missing Actions (need to add to enum)

-   `ActionType::Tax` - Duke, +3 coins
-   `ActionType::Assassinate` - Assassin, 3 coins, requires target
-   `ActionType::Steal` - Captain, steal 2 coins, requires target
-   `ActionType::Exchange` - Ambassador, swap cards with deck

### Challenge System

-   `challengeAction()` - challenge player action
-   `challengeBlock()` - challenge block
-   `resolveChallenge()` - resolve challenge (verify card)
-   **MISSING**: card swap system when challenge fails for challenger

### Block System

-   `blockAction()` - player declares block
-   `getBlockingCardType()` - returns card needed to block
-   **IMPLEMENTED**: Duke blocks ForeignAid
-   **MISSING**: Contessa blocks Assassinate, Captain/Ambassador blocks Steal

### Deck Management (DOES NOT EXIST YET)

Need to implement:

-   `std::vector<CardType> deck` in GameState
-   `initDeck()` - create deck with 3 of each card (15 total)
-   `shuffleDeck()` - shuffle
-   `drawCard()` - take card from top
-   `returnCard()` - return card to deck
-   Modify `initNewGame()` to distribute cards from deck
-   Implement card swap in `resolveChallenge()` when actor had card

### UI/Input

-   Mouse input: `win.getMousePosFb()`, `win.mousePressed()`
-   Keyboard: 1=Income, 2=ForeignAid, 3=Coup (target mode), C=Challenge, B=Block, Q/E=Select card, R=Reset, T=Toggle auto-skip, F=Fast-forward
-   Buttons: Auto, Income, Aid, Coup, Challenge, Block
-   **MISSING**: buttons for Tax, Assassinate, Steal, Exchange

### Decision Timer

-   10 seconds to block/challenge
-   Visual countdown with progress bar and hourglass
-   Auto-advance if time runs out (doesn't block/challenge)

### Bot AI

-   Simple: if >=7 coins does Coup, otherwise alternates Income/ForeignAid
-   Doesn't block or challenge (always passes)
-   **MISSING**: improve AI to use character actions

---

## 📝 Suggested Next Steps

1. **Implement Deck first** - foundation for everything
2. **Add Tax (Duke)** - simplest, no target or block needed
3. **Add Assassinate** - similar to Coup + Contessa block
4. **Add Steal** - requires target coins validation
5. **Add Exchange** - most complex, requires UI to choose cards
6. **Test extensively** - all combinations of actions/blocks/challenges
7. **Polish UI** - real text, clear messages, visual feedback
8. **Prepare presentation** - document, record video

---

## 🎮 Current Controls

### Keyboard

-   **1** - Income action
-   **2** - Foreign Aid action
-   **3** - Enter Coup target mode
-   **C** - Challenge action/block
-   **B** - Block action
-   **Q/E** - Select card (left/right)
-   **SPACE** - Lose influence (debug)
-   **R** - Reset game
-   **T** - Toggle auto-skip bots
-   **F** - Fast-forward to local player turn
-   **ESC** - Cancel target mode
-   **UP/DOWN** - Scroll history

### Mouse

-   **Click buttons** - Execute actions
-   **Click player area** - Select target (in target mode)
-   **Hover** - Visual feedback on buttons

---

## 🎯 Implementation Order Recommendation

### Week 1: Foundation

1. Implement Deck Management System
2. Add Tax action (Duke)
3. Update bot AI to use Tax

### Week 2: Core Actions

4. Add Assassinate action (Assassin)
5. Implement Contessa block for Assassinate
6. Add Steal action (Captain)
7. Implement Captain/Ambassador block for Steal

### Week 3: Complex Features

8. Add Exchange action (Ambassador)
9. Implement card selection UI for Exchange
10. Complete card verification in challenges
11. Implement mandatory Coup at 10+ coins

### Week 4: Polish & Testing

12. Implement real text rendering
13. Add buttons for all character actions
14. Test all rule combinations
15. Fix bugs and edge cases
16. Polish UI/UX

### Week 5: Delivery

17. Write complete README
18. Record demonstration video
19. Final testing
20. Submit project
