# Side-Quests

A curated engineering lab of side-quests — deep systems builds from first principles, working hardware/mobile prototypes, and exploratory architecture specs.

> Larger standalone builds live in their own repositories (see [Standalone Projects](#standalone-projects) below).

---

## Structure

* **[`expedition/`](expedition/)** — Deep technical journeys built from first principles up.
* **[`collectibles/`](collectibles/)** — Compact, working apps and hardware prototypes.
* **[`f-around-f-out/`](f-around-f-out/)** — Exploratory rabbit holes, system specs, and product experiments.

---

## Side-Quests Index

| Quest | Wing | Stack | Status | Key Highlight |
|---|---|---|---|---|
| [Nand2Tetris (Ch 01–12)](expedition/nand2tetris) | `expedition` | HDL · C++17 · Jack · Python | **11/12 Ch + Custom NN** | Full Hack hardware + C++ Assembler/VM/Compiler + Python-trained Tic-Tac-Toe Neural Net in Jack + `Memory.jack` |
| [BLE HID Trackpad](collectibles/ble-hid-trackpad) | `collectibles` | Android (Kotlin) · BLE HID | **Working Prototype** | Composite Mouse+Keyboard `BluetoothHidDevice` with 60 FPS sub-pixel accumulator & Termux bridge |
| [InvoiceScanner](collectibles/invoice-scanner) | `collectibles` | React Native · Expo · TS | **Working Prototype** | Simulated barcode checkout querying live product metadata from OpenFoodFacts API |
| [iamRiyal / HumanVault](f-around-f-out/iamriyal) | `f-around-f-out` | zkTLS · Noir/Circom · Architecture | **Architecture & MVP Specs** | Client-side zero-knowledge proof-of-humanity & anti-Sybil nullifier system briefs |

---

## Spotlights

### 1. Nand2Tetris — Hardware, C++ Compiler & Jack Neural Net ([`expedition/nand2tetris`](expedition/nand2tetris))
Built the entire Nand2Tetris stack from `Nand` gates up through a full C++17 Jack-to-VM compiler (`JackTokenizer`, `SymbolTable`, `VMWriter`, `CompilationEngine`), plus a custom **minimax-trained Tic-Tac-Toe neural network** quantized in Python ([`training.py`](expedition/nand2tetris/training.py)) and running natively in Jack ([`NeuralNet.jack`](expedition/nand2tetris/09/NeuralNet.jack)), and started the Chapter 12 OS with a free-list heap allocator ([`Memory.jack`](expedition/nand2tetris/12/Memory.jack)).

### 2. Android Bluetooth HID Trackpad & Keyboard ([`collectibles/ble-hid-trackpad`](collectibles/ble-hid-trackpad))
Turns a landscape Android phone into a driverless Bluetooth HID Mouse + Keyboard via custom composite HID descriptors (`BluetoothController.kt`), sub-pixel remainder tracking at 60 FPS (`MainActivity.kt`), and a Termux intent bridge (`TermuxReceiver.kt`).

![HID Emulator](collectibles/ble-hid-trackpad/assets/hid-emulator.png)

### 3. InvoiceScanner ([`collectibles/invoice-scanner`](collectibles/invoice-scanner))
Expo React Native prototype fetching real product names, brands, and thumbnails from the OpenFoodFacts API on simulated barcode scans with running cart totals.

### 4. iamRiyal / HumanVault ([`f-around-f-out/iamriyal`](f-around-f-out/iamriyal))
Product, market, and technical architecture exploration for proving human uniqueness client-side via 3-party MPC-TLS (`TLSNotary`), client-side ZK proving, and domain-scoped anti-Sybil nullifiers.

---

## Standalone Projects

Full-scale builds live in dedicated repositories under [`simulatedbuggy`](https://github.com/simulatedbuggy):

| Project | Domain | Repo |
|---|---|---|
| **Kerasonos** | 3D Corneal Optics & Retinal PSF Ray-Tracer (Python) | [`simulatedbuggy/kerasonos`](https://github.com/simulatedbuggy/kerasonos) |
| **OmniStrand** | Rare-Disease Genomic Explorer & WebMCP Prototype (React 19 / TS) | [`simulatedbuggy/omnistrand`](https://github.com/simulatedbuggy/omnistrand) |
| **MVA Hackathon 2026** | WGS *BUB1B* Variant Analysis & PyMOL Structural Proof | `simulatedbuggy/mva-hackathon-2026` *(private)* |
| **LibreVerse** | Privacy-First Multi-Format Reader & Android App (React / Capacitor) | `simulatedbuggy/libreverse` *(private)* |
