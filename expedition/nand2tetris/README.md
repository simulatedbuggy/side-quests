# Nand2Tetris — From NAND Gates to Compiler, Neural Net & OS

**Status:** 11 / 12 Chapters Complete · Paused inside Chapter 12 OS  
**Languages:** HDL · Hack Assembly · C++17 · Jack · Python (NumPy)

Full bottom-up computer architecture & compiler build covering **Nand2Tetris Part 1 & Part 2**:

| Chapter | Component | Implementation | Status |
|---|---|---|---|
| **01** | Boolean Logic | `Not`, `And`, `Or`, `Xor`, `Mux`, `DMux`, 16-bit & multi-way variants (`01/*.hdl`) | Complete |
| **02** | Arithmetic & ALU | `HalfAdder`, `FullAdder`, `Add16`, `Inc16`, `ALU` (`02/*.hdl`) | Complete |
| **03** | Sequential Memory | `Bit`, `Register`, `RAM8`–`RAM16K`, Program Counter `PC` (`03/*.hdl`) | Complete |
| **04** | Machine Language | `Mult.asm`, `Fill.asm` (`04/`) | Complete |
| **05** | Computer Architecture | `Memory.hdl`, `CPU.hdl`, `Computer.hdl` (`05/`) | Complete |
| **06** | Hack Assembler | C++ Assembler (`Parser`, `Code`, `SymbolTable`) (`06/`) | Complete |
| **07–08** | VM Translator | C++ Stack-VM-to-Hack translator (`Parser`, `CodeWriter`) (`07/`, `08/`) | Complete |
| **09** | Jack Applications | **Minimax-trained Tic-Tac-Toe Neural Net in Jack** (`training.py` → `Weights.jack` + `NeuralNet.jack` + `Game.jack`), `TypingTest.jack`, `Canvas.jack` | Complete |
| **10** | Syntax Analyzer | C++ `JackTokenizer`, `CompilationEngine`, `JackAnalyzer` (`10/`) | Complete |
| **11** | Jack Compiler | C++ Jack-to-VM compiler with `SymbolTable` & `VMWriter`, verified on `TestComplex.jack` → `TestComplex.vm` (`11/`) | Complete |
| **12** | Jack OS | Implemented `Memory.jack` (94-line heap free-list `init`/`alloc`/`deAlloc`); remaining 7 OS modules (`Array`, `Keyboard`, `Math`, `Output`, `Screen`, `String`, `Sys`) are stubbed | Paused (1/8 OS modules) |

## Highlight: Neural Network Tic-Tac-Toe on the 16-bit Hack Platform

`training.py` generates a minimax Tic-Tac-Toe dataset, trains a 2-layer neural network in NumPy, quantizes the weights to integers, and exports `09/Weights.jack` (640 lines), which `09/NeuralNet.jack` evaluates directly on the Hack VM inside `09/Game.jack`.
