import numpy as np

# Set random seed for reproducible training
np.random.seed(42)

# ==========================================
# STEP 1: FIXED MINIMAX DATASET GENERATOR
# ==========================================

def check_winner(board):
    win_combos = [
        [0, 1, 2], [3, 4, 5], [6, 7, 8], # Rows
        [0, 3, 6], [1, 4, 7], [2, 5, 8], # Columns
        [0, 4, 8], [2, 4, 6]             # Diagonals
    ]
    for combo in win_combos:
        s = board[combo[0]] + board[combo[1]] + board[combo[2]]
        if s == 3: return -1.0   # Human X won -> Bad for AI (-1.0)
        if s == -3: return 1.0   # AI O won -> Good for AI (+1.0)
    if 0 not in board: return 0.0 # Draw -> Neutral (0.0)
    return None # Game ongoing

def minimax(board, is_ai_turn):
    winner = check_winner(board)
    if winner is not None:
        return winner, None

    if is_ai_turn:
        best_score = -999.0
        best_move = -1
        for i in range(9):
            if board[i] == 0:
                board[i] = -1 # AI places O
                score, _ = minimax(board, False)
                board[i] = 0
                if score > best_score:
                    best_score = score
                    best_move = i
        return best_score, best_move
    else:
        best_score = 999.0
        best_move = -1
        for i in range(9):
            if board[i] == 0:
                board[i] = 1 # Human places X
                score, _ = minimax(board, True)
                board[i] = 0
                if score < best_score:
                    best_score = score
                    best_move = i
        return best_score, best_move

def generate_dataset():
    states = []
    targets = []

    def recurse(board, is_ai_turn):
        winner = check_winner(board)
        if winner is not None:
            return

        state_key = tuple(board)

        if is_ai_turn and state_key not in visited:
            visited.add(state_key)
            move_scores = np.full(9, -999.0)

            for i in range(9):
                if board[i] == 0:
                    board[i] = -1 # AI plays O
                    score, _ = minimax(board, False)
                    board[i] = 0
                    move_scores[i] = score # Direct utility for AI (+1 = Win, 0 = Draw, -1 = Loss)

            states.append(board.copy())
            targets.append(move_scores)

        for i in range(9):
            if board[i] == 0:
                board[i] = -1 if is_ai_turn else 1
                recurse(board, not is_ai_turn)
                board[i] = 0

    visited = set()
    recurse([0] * 9, is_ai_turn=False) # Human X starts
    return np.array(states), np.array(targets)

print("1. Generating Tic-Tac-Toe Dataset via Minimax...")
X_data, Y_data = generate_dataset()
print(f"Dataset generated: {len(X_data)} reachable AI states.")

# ==========================================
# STEP 2: PURE NUMPY NEURAL NETWORK (MLP)
# ==========================================

INPUT_DIM = 9
HIDDEN_DIM = 32
OUTPUT_DIM = 9

# He Initialization
W1 = np.random.randn(INPUT_DIM, HIDDEN_DIM) * np.sqrt(2.0 / INPUT_DIM)
b1 = np.zeros((1, HIDDEN_DIM))
W2 = np.random.randn(HIDDEN_DIM, OUTPUT_DIM) * np.sqrt(2.0 / HIDDEN_DIM)
b2 = np.zeros((1, OUTPUT_DIM))

def relu(x):
    return np.maximum(0, x)

def relu_derivative(x):
    return (x > 0).astype(float)

def masked_softmax(logits, mask):
    masked_logits = np.where(mask, logits, -1e9)
    exp_logits = np.exp(masked_logits - np.max(masked_logits, axis=1, keepdims=True))
    return exp_logits / np.sum(exp_logits, axis=1, keepdims=True)

def convert_targets_to_probabilities(Y_data, X_data):
    Y_probs = np.zeros_like(Y_data)
    for i in range(len(Y_data)):
        valid_mask = (X_data[i] == 0)
        scores = Y_data[i]

        valid_scores = np.where(valid_mask, scores, -999.0)
        max_score = np.max(valid_scores)

        best_moves_mask = (valid_scores == max_score) & valid_mask
        num_best_moves = np.sum(best_moves_mask)

        if num_best_moves > 0:
            Y_probs[i, best_moves_mask] = 1.0 / num_best_moves

    return Y_probs

Y_probs = convert_targets_to_probabilities(Y_data, X_data)
valid_masks = (X_data == 0)

learning_rate = 0.05
epochs = 1000
batch_size = 32
num_samples = len(X_data)

print("\n2. Training Refined Neural Network...")

for epoch in range(1, epochs + 1):
    indices = np.arange(num_samples)
    np.random.shuffle(indices)

    X_sh = X_data[indices]
    Y_sh = Y_probs[indices]
    M_sh = valid_masks[indices]

    total_loss = 0.0

    for i in range(0, num_samples, batch_size):
        X_b = X_sh[i:i + batch_size]
        Y_b = Y_sh[i:i + batch_size]
        M_b = M_sh[i:i + batch_size]

        # Forward Pass
        Z1 = np.dot(X_b, W1) + b1
        A1 = relu(Z1)
        Z2 = np.dot(A1, W2) + b2

        probs = masked_softmax(Z2, M_b)

        loss = -np.mean(np.sum(Y_b * np.log(probs + 1e-8), axis=1))
        total_loss += loss * len(X_b)

        # Backpropagation
        dZ2 = (probs - Y_b) / len(X_b)

        dW2 = np.dot(A1.T, dZ2)
        db2 = np.sum(dZ2, axis=0, keepdims=True)

        dA1 = np.dot(dZ2, W2.T)
        dZ1 = dA1 * relu_derivative(Z1)

        dW1 = np.dot(X_b.T, dZ1)
        db1 = np.sum(dZ1, axis=0, keepdims=True)

        W2 -= learning_rate * dW2
        b2 -= learning_rate * db2
        W1 -= learning_rate * dW1
        b1 -= learning_rate * db1

    if epoch % 100 == 0 or epoch == epochs:
        avg_loss = total_loss / num_samples
        print(f"Epoch {epoch:4d}/{epochs} | Loss: {avg_loss:.5f}")

# ==========================================
# VERIFICATION LOOP
# ==========================================
correct_moves = 0
total_states = len(X_data)

for i in range(total_states):
    x = X_data[i:i+1]

    z1 = np.dot(x, W1) + b1
    a1 = relu(z1)
    z2 = np.dot(a1, W2) + b2

    mask = (x[0] == 0)
    scores = np.where(mask, z2[0], -1e9)

    chosen_move = np.argmax(scores)

    if Y_probs[i, chosen_move] > 0:
        correct_moves += 1

accuracy = (correct_moves / total_states) * 100
print(f"\nModel Optimal Move Accuracy: {accuracy:.2f}%")

# ==========================================
# STEP 3: EXPORT WEIGHTS TO JACK CLASS
# ==========================================

def export_jack_class(W1, b1, W2, b2, scale_factor=100):
    W1_int = np.round(W1 * scale_factor).astype(int).flatten()
    b1_int = np.round(b1 * scale_factor).astype(int).flatten()
    W2_int = np.round(W2 * scale_factor).astype(int).flatten()
    b2_int = np.round(b2 * scale_factor).astype(int).flatten()

    jack_code = []
    jack_code.append("// Auto-generated by NumPy Training Pipeline")
    jack_code.append("class Weights {")

    # W1 Array
    jack_code.append("    function Array getW1() {")
    jack_code.append("        var Array w;")
    jack_code.append(f"        let w = Array.new({len(W1_int)});")
    for idx, val in enumerate(W1_int):
        jack_code.append(f"        let w[{idx}] = {val};")
    jack_code.append("        return w;")
    jack_code.append("    }")

    # B1 Array
    jack_code.append("    function Array getB1() {")
    jack_code.append("        var Array b;")
    jack_code.append(f"        let b = Array.new({len(b1_int)});")
    for idx, val in enumerate(b1_int):
        jack_code.append(f"        let b[{idx}] = {val};")
    jack_code.append("        return b;")
    jack_code.append("    }")

    # W2 Array
    jack_code.append("    function Array getW2() {")
    jack_code.append("        var Array w;")
    jack_code.append(f"        let w = Array.new({len(W2_int)});")
    for idx, val in enumerate(W2_int):
        jack_code.append(f"        let w[{idx}] = {val};")
    jack_code.append("        return w;")
    jack_code.append("    }")

    # B2 Array
    jack_code.append("    function Array getB2() {")
    jack_code.append("        var Array b;")
    jack_code.append(f"        let b = Array.new({len(b2_int)});")
    for idx, val in enumerate(b2_int):
        jack_code.append(f"        let b[{idx}] = {val};")
    jack_code.append("        return b;")
    jack_code.append("    }")

    jack_code.append("}")
    return "\n".join(jack_code)

print("\n3. Quantizing weights & exporting Weights.jack...")
jack_source = export_jack_class(W1, b1, W2, b2, scale_factor=100)

with open("Weights.jack", "w") as f:
    f.write(jack_source)

print("Success! Created 'Weights.jack' file ready for Nand2Tetris.")
