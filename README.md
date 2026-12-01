# Block Buster

A classic brick-breaker arcade game built in C++ using **SFML 3.0.2** for the **CS1002 Programming Fundamentals (Fall 2026)** semester project at FAST-NUCES, Lahore.

---

## Team Members

* **Muhammad Abdullah Baig** (Team Lead) — `26L-2536`
* **Zunair Nasir** — `26L-2535`
* **Umar Farooq** — `26L-2531`
---

## Screenshot

![Block Buster Gameplay]
<img width="298" height="374" alt="Screenshot" src="https://github.com/user-attachments/assets/c65aa241-fa61-47f2-916c-1e7515f7ceac" />





---

## Features

* **Multi-Level Progression:** Loads 5 custom brick layouts dynamically from text files (`Levels/level1.txt` – `Levels/level5.txt`).
* **Multi-Hit Bricks & Scoring:** Color-coded brick durability (**Red** = 3 hits, **Yellow** = 2 hits, **Green** = 1 hit), awarding **10 points** per hit and **50 points** upon breaking a brick.
* **Precision Physics & Collision:** Two-step X/Y ball movement with 4-corner grid collision detection and angle-based paddle reflection.
* **Extra-Life Power-Up:** Broken bricks have a 1-in-5 chance to drop a falling extra-life bonus (`+1` life when caught by the paddle).
* **Save & Continue:** Press `Esc` mid-game to save your score, remaining lives, level, and brick layout to `savegame.txt`, and resume anytime via **Continue**.
* **High Score Tracking & Audio:** Persistent high-score leaderboard (`scores/scores.txt`) with background music and sound effects for paddle hits, brick breaks, life lost, and game over.

---

## Controls

| Screen / State | Key / Input | Action |
| :--- | :--- | :--- |
| **Main Menu** | `Left Click` | Select **Play**, **Continue**, **Scores**, **Levels**, or **Exit** |
| **Playing** | `Left Arrow` / `A` | Move paddle left |
| **Playing** | `Right Arrow` / `D` | Move paddle right |
| **Playing** | `Space` | Launch the ball from the paddle |
| **Playing** | `Esc` | Save current progress and return to Main Menu |
| **Scores / Levels** | `Esc` or `Exit` Button | Return to Main Menu |
| **Win / Game Over** | `Enter` | Return to Main Menu |

---

## How to Run the Game

### Prerequisites
* **Visual Studio 2022** (with Desktop Development with C++ workload)
* **SFML 3.0.2** (64-bit Visual C++ build)

### Steps to Build & Run
1. Clone this repository to your local machine:
   ```bash
   git clone <your-repository-url>
   ```
2. Open the `.sln` solution file in **Visual Studio 2022**.
3. Ensure the project configuration is set to **x64** and verify that SFML 3.0.2 `include` and `lib` paths are linked in Project Properties (and SFML `.dll` files are present in your output/working directory).
4. Make sure the following asset folders are located in your project's working directory:
   * `Levels/` (`level1.txt` through `level5.txt`)
   * `images/` (menu buttons, background, logo, and win dialog textures)
   * `Sounds/` (menu music and sound effects)
   * `scores/` (`scores.txt`)
5. Press **Ctrl + F5** (or click **Local Windows Debugger**) to build and launch **Block Buster**.
