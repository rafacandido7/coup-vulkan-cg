# Coup - Vulkan 2D Card Game

A complete implementation of the **Coup** card game using the **Vulkan** graphics API. This project was developed as a final exam for the Computer Graphics course at Roma Tre University.

## 👥 Team Members

-   **Rafael Candido**
-   **Lucas Tourinho**

## 📝 Description

This project is a fully functional digital version of the popular bluffing card game **Coup**, built from scratch using modern graphics programming techniques. The game features:

### Graphics & Rendering

-   Custom **Vulkan graphics pipeline** with vertex and fragment shaders
-   **2D sprite rendering system** with texture support
-   Efficient **batch rendering** for optimal GPU performance
-   **Swapchain management** with proper synchronization
-   **Descriptor sets** for texture binding

### Visual Effects

-   **Coin particle effects** when players gain money
-   **Blood splash animations** for assassinations and coups
-   **Sword slash animation** for dramatic impact
-   **Parallax card hover effect** with dynamic shadows
-   **Hourglass timer animation** for action windows

### Gameplay Features

-   Complete Coup game rules implementation
-   **4 players**: 1 human + 3 AI bots
-   All game actions: Income, Foreign Aid, Tax, Steal, Assassinate, Coup, Exchange
-   Challenge and Block mechanics
-   Card reveal system for challenges
-   Ambassador exchange selection UI

### User Interface

-   Interactive action buttons with hover effects
-   Turn indicator system
-   Player card display with selection highlighting
-   Coin display for each player
-   Win/Lose screens

## 🛠️ Technologies

-   **C++20** - Modern C++ features
-   **Vulkan SDK** - Graphics API
-   **GLFW** - Window management and input
-   **stb_image** - Image loading
-   **GLSL** - Shader programming

## 📋 Prerequisites

Before building the project, ensure you have the following installed:

### macOS

```bash
# Install Homebrew if not already installed
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"

# Install GLFW
brew install glfw

# Install Vulkan SDK from https://vulkan.lunarg.com/sdk/home
# After installation, the SDK should be at ~/VulkanSDK/<version>/macOS
```

### Linux (Ubuntu/Debian)

```bash
# Install dependencies
sudo apt-get update
sudo apt-get install -y libglfw3-dev vulkan-sdk glslc
```

### Windows

1. Download and install [Vulkan SDK](https://vulkan.lunarg.com/sdk/home)
2. Download and install [GLFW](https://www.glfw.org/download.html)
3. Ensure both are in your system PATH

## 🚀 Building the Project

### Clone the Repository

```bash
git clone https://github.com/rafacandido7/coup-vulkan-cg.git
cd coup-vulkan-cg
```

### Build on macOS/Linux

```bash
# Clean and build
make clean
make -j8

# Or simply
make
```

### Run the Game

```bash
./bin/coup
```

## 🎮 How to Play

### Mouse

-   **Click** on action buttons to perform actions
-   **Click** on players to select targets
-   **Hover** over your cards to see parallax effect

### Game Rules

1. Each player starts with **2 coins** and **2 cards**
2. On your turn, you must take **one action**
3. If you have **10+ coins**, you **must** coup
4. Actions can be **challenged** or **blocked** by other players
5. If challenged, you must reveal a card to prove you have the required role
6. Lose both cards and you're **eliminated**
7. **Last player standing wins!**

### Card Abilities

| Card           | Action                | Block                |
| -------------- | --------------------- | -------------------- |
| **Duke**       | Tax (+3 coins)        | Blocks Foreign Aid   |
| **Assassin**   | Assassinate (costs 3) | -                    |
| **Captain**    | Steal (2 coins)       | Blocks Stealing      |
| **Ambassador** | Exchange cards        | Blocks Stealing      |
| **Contessa**   | -                     | Blocks Assassination |

## 📁 Project Structure

```
coup-vulkan/
├── assets/
│   └── textures/        # Game textures (cards, UI, buttons)
├── shaders/
│   ├── sprite.vert      # Vertex shader for sprites
│   ├── sprite.frag      # Fragment shader for sprites
│   └── compiled/        # Compiled SPIR-V shaders
├── src/
│   ├── core/            # Core utilities (logging, stb_image)
│   ├── engine/
│   │   ├── vulkan/      # Vulkan rendering (context, pipeline, textures)
│   │   ├── renderer/    # Sprite rendering system
│   │   └── window/      # GLFW window management
│   └── game/            # Game logic (SceneCoup, GameState)
├── external/
│   └── stb/             # stb_image header library
├── Makefile
└── README.md
```

---

**Roma Tre University** - Computer Graphics Final Exam - 25/26
