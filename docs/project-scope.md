# 🎯 Project Objective

> **Implement a digital version of the game Coup**, playable locally, with a 2D graphical interface rendered in **Vulkan**, focusing on:

- rule correctness,
- visual clarity,
- clean architecture,
- technical demonstration of the graphics pipeline.

No online multiplayer.

---

# 🧩 Functional Scope

## 1️⃣ Platform

- Desktop (Linux / Windows / macOS)
- Keyboard + mouse
- Fixed window (e.g., 1280×720)

---

## 2️⃣ Number of Players

**MVP**

- 2 to 4 players
- Hotseat mode (turns taken on the same PC)

**Non-MVP (Out of Scope)**

- Online
- Matchmaking

---

## 3️⃣ Game Rules (Base)

### ✔️ Included in MVP

Directly from the manual:

#### General Actions

- Income (+1 coin)
- Foreign Aid (+2 coins, blockable by the Duke)
- Coup (7 coins, mandatory with 10+)

#### Character Actions

- Duke – Tax
- Assassin – Assassinate
- Captain – Steal
- Ambassador – Exchange

#### Counter Actions

- Duke blocks Foreign Aid
- Contessa blocks Assassination
- Captain / Ambassador blocks Stealing

#### Challenges

- Challenging actions
- Challenging blocks
- Loss of influence
- Swapping the card after a successful challenge

#### End Game

- Last player with influence wins

---

### ❌ Non-MVP (Out of Scope)

- Inquisitor
- 7+ player variants
- Alternative rules (Call the Coup)

---

## 4️⃣ Game Flow (Key Functionality)

Well-defined states:

1. Action selection
2. Challenge window
3. Blocking window
4. Resolution
5. Visual update
6. Next player

Nothing happens "automatically" without clear UI.

---

## 5️⃣ Interface (UI / UX)

### ✔️ MVP

- Cards as 2D sprites
- Visible coins
- Individual player areas
- Active player highlight
- Buttons for:
- Available actions
- Challenge
- Block

- Status messages ("Player X challenged")

### ❌ Non-MVP (Out of Scope)

- Complex animations
- Drag & drop
- Sounds
- Particles

---

## 6️⃣ Rendering (Vulkan)

### ✔️ MVP

- 2D Rendering
- Textured quads
- Single graphics pipeline
- Simple shaders (vertex + fragment)
- Orthographic camera
- Card and coin sprites

### ❌ Non-MVP (Out of Scope)

- 3D
- Lighting
- Post-processing
- Compute shaders

---

## 7️⃣ Code Architecture

### ✔️ MVP

- Clear separation:
- Engine (Vulkan, window, render)
- Game logic (Coup rules)
- UI

- State machine for the game
- Readable code

---

## 8️⃣ Persistence

**MVP**

- None
- Game starts and ends in the same session

---

## 9️⃣ Visual Content

### ✔️ MVP

- Simple art:
- Cards (can be placeholders)
- Coin icons

- Rendered text (bitmap or sprite font)

---

# 📦 What we will NOT do (conscious decision)

❌ Online Multiplayer
❌ Chat
❌ User Accounts
❌ Save / Load
❌ Replays
❌ Advanced AI

These decisions **save your semester**.

---

# 🧪 Success Criteria

The project is considered **successful** if:

- A full match of Coup can be played
- The rules function correctly
- The interface makes it clear what is happening
- Everything is rendered using Vulkan
- You can explain the following in the video:
- pipeline
- shaders
- game logic

---
