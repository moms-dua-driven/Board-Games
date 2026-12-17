const boardElement = document.getElementById("board");
const boardWrapElement = document.querySelector(".board-wrap");
const menuOverlay = document.getElementById("menuOverlay");
const setupOverlay = document.getElementById("setupOverlay");
const resultOverlay = document.getElementById("resultOverlay");
const numberOverlay = document.getElementById("numberOverlay");
const logList = document.getElementById("logList");

const games = {
  connect4: { title: "Connect Four", rows: 6, cols: 7, mode: "gravity", win: 4, symbol: ["X", "O"] },
  xo: { title: "Classic X-O", rows: 3, cols: 3, win: 3, symbol: ["X", "O"] },
  infinity: { title: "Infinity X-O", rows: 3, cols: 3, win: 3, symbol: ["X", "O"], infinity: true },
  sus: { title: "SUS", rows: 3, cols: 3, win: 3, symbol: ["S", "U"], scoreMode: "sus" },
  numerical: { title: "Numerical X-O", rows: 3, cols: 3, win: 3, numerical: true, symbol: ["Odd", "Even"] },
  khamsa: { title: "Khamsa", rows: 5, cols: 5, win: 3, symbol: ["X", "O"], scoreMode: "khamsa" },
  word: { title: "Word Tic-Tac-Toe", rows: 3, cols: 3, win: 3, word: true, symbol: ["1", "2"] },
  misere: { title: "Misère X-O", rows: 3, cols: 3, win: 3, misere: true, symbol: ["X", "O"] },
  pyramid: { title: "Pyramid X-O", rows: 3, cols: 5, win: 3, pyramid: true, symbol: ["X", "O"] },
  memory: { title: "Memory X-O", rows: 3, cols: 3, win: 3, memory: true, symbol: ["X", "O"] }
};

let selectedGame = "connect4";
let state = createState();
let players = [
  { name: "Player X", type: "human", symbol: "X" },
  { name: "Player O", type: "smart", symbol: "O" }
];
let aiTimer = null;
let wordLetter = "A";
let pendingNumberMove = null;
let wordDictionary = new Set(window.wordTicTacToeDictionary || ["CAT", "DOG", "SUN", "CAR", "BAT", "NET", "EGO", "RED"]);
let qtController = null;
let nativeState = null;
let nativeBridgeActive = false;
let nativeBridgePending = false;
let pendingNativeGameStart = false;

async function loadWordDictionary() {
  try {
    let response = await fetch("./dic.txt");
    if (!response.ok) response = await fetch("../dic.txt");
    if (!response.ok) return;
    const text = await response.text();
    wordDictionary = new Set(text
      .split(/\r?\n/)
      .map(word => word.trim().toUpperCase())
      .filter(word => /^[A-Z]{3}$/.test(word)));
  } catch (_) {
    // The bundled fallback dictionary remains available.
  }
}

function createState() {
  const game = games[selectedGame];
  const board = Array.from({ length: game.rows }, () => Array(game.cols).fill(""));
  if (game.pyramid) {
    board[0][0] = null;
    board[0][1] = null;
    board[0][3] = null;
    board[0][4] = null;
    board[1][0] = null;
    board[1][4] = null;
  }
  return {
    board,
    realBoard: board.map(row => [...row]),
    ownerBoard: board.map(row => row.map(() => "")),
    current: 0,
    status: "turn",
    message: "Choose a move",
    moves: 0,
    history: {},
    scores: { X: 0, O: 0, S: 0, U: 0 }
  };
}

function startGame() {
  if (nativeBridgePending) {
    pendingNativeGameStart = true;
    return;
  }

  if (nativeBridgeActive) {
    setupOverlay.classList.remove("visible");
    menuOverlay.classList.remove("visible");
    resultOverlay.classList.remove("visible");
    numberOverlay.classList.remove("visible");
    pendingNumberMove = null;
    wordLetter = "A";
    logList.innerHTML = "<p>New game started.</p>";
    qtController.newGame(
      selectedGame,
      players[0].name,
      players[0].type,
      players[1].name,
      players[1].type,
      applyNativeState
    );
    return;
  }

  state = createState();
  const game = games[selectedGame];
  const firstSymbol = game.symbol ? game.symbol[0] : "X";
  const secondSymbol = game.symbol ? game.symbol[1] : "O";
  players[0].symbol = firstSymbol;
  players[1].symbol = secondSymbol;
  state.history = { [firstSymbol]: [], [secondSymbol]: [] };
  if (aiTimer) window.clearTimeout(aiTimer);
  wordLetter = "A";

  state.status = "turn";
  state.message = `${players[0].name}'s turn`;
  logList.innerHTML = "<p>New game started.</p>";
  setupOverlay.classList.remove("visible");
  menuOverlay.classList.remove("visible");
  resultOverlay.classList.remove("visible");
  numberOverlay.classList.remove("visible");
  pendingNumberMove = null;
  applyState();
  loadWordDictionary();
  runAutomaticTurn();
}

function openSetup(gameId) {
  selectedGame = gameId;
  document.getElementById("setupGameName").textContent = games[gameId].title;
  setupOverlay.classList.add("visible");
}

function handleSetupSubmit(event) {
  event.preventDefault();
  players = [
    {
      name: document.getElementById("playerOneInput").value.trim() || "Player X",
      type: document.getElementById("playerOneMode").value,
      symbol: "X"
    },
    {
      name: document.getElementById("playerTwoInput").value.trim() || "Player O",
      type: document.getElementById("playerTwoMode").value,
      symbol: "O"
    }
  ];
  startGame();
}

function getAvailableMoves() {
  const game = games[selectedGame];
  if (game.mode === "gravity") {
    const moves = [];
    for (let col = 0; col < game.cols; col++) {
      for (let row = game.rows - 1; row >= 0; row--) {
        if (state.board[row][col] === "") {
          moves.push({ row, col });
          break;
        }
      }
    }
    return moves;
  }

  const moves = [];
  for (let row = 0; row < game.rows; row++) {
    for (let col = 0; col < game.cols; col++) {
      if (game.pyramid && state.board[row][col] === null) continue;
      if (game.numerical) {
        if (state.board[row][col] === "") moves.push({ row, col });
      } else if (game.word) {
        if (state.board[row][col] === "") moves.push({ row, col });
      } else if (state.board[row][col] === "") {
        moves.push({ row, col });
      }
    }
  }
  return moves;
}

function playMove(row, col) {
  if (state.status !== "turn") return;
  const player = players[state.current];
  if (player.type !== "human") return;

  if (nativeBridgeActive) {
    if (games[selectedGame].numerical) {
      showNumberPicker(row, col);
      return;
    }
    if (games[selectedGame].word) {
      const answer = window.prompt("Enter one letter (A-Z)", wordLetter);
      const letter = (answer || "").trim().toUpperCase();
      if (!/^[A-Z]$/.test(letter)) return;
      wordLetter = String.fromCharCode(((letter.charCodeAt(0) - 64) % 26) + 65);
      submitNativeMove(row, col, letter);
      return;
    }
    submitNativeMove(row, col, "");
    return;
  }

  if (games[selectedGame].numerical) {
    showNumberPicker(row, col);
    return;
  }
  executeMove(row, col, player.symbol);
}

function executeMove(row, col, symbol, selectedNumber, selectedLetter) {
  if (games[selectedGame].mode === "gravity") {
    const landing = getAvailableMoves().find(move => move.col === col);
    if (!landing) return;
    row = landing.row;
  }

  if (state.board[row][col] !== "") return;

  let value = symbol;
  if (games[selectedGame].numerical) {
    const available = availableNumericalNumbers(state.current);
    if (!available.includes(Number(selectedNumber))) return;
    value = String(selectedNumber);
  } else if (games[selectedGame].word) {
    if (players[state.current].type === "human") {
      const answer = window.prompt("Enter one letter (A-Z)", wordLetter);
      const letter = (answer || "").trim().toUpperCase();
      if (!/^[A-Z]$/.test(letter)) return;
      value = letter;
      wordLetter = String.fromCharCode(((letter.charCodeAt(0) - 64) % 26) + 65);
    } else {
      value = selectedLetter ||
        String.fromCharCode(65 + Math.floor(Math.random() * 26));
    }
  }

  state.board[row][col] = value;
  state.realBoard[row][col] = value;
  state.ownerBoard[row][col] = symbol;
  state.moves++;
  state.history[symbol].push({ row, col });
  addLog(`${players[state.current].name} played ${row + 1}, ${col + 1}.`);

  if (games[selectedGame].scoreMode === "sus") {
    const points = countSusThrough(state.realBoard, row, col);
    state.scores[symbol] += points;
  }

  if (games[selectedGame].infinity) {
    const moves = state.history[symbol];
    if (moves.length > 3) {
      const oldest = moves.shift();
      state.board[oldest.row][oldest.col] = "";
      state.realBoard[oldest.row][oldest.col] = "";
      state.ownerBoard[oldest.row][oldest.col] = "";
    }
  }

  checkGameEnd();
  if (state.status === "turn") {
    state.current = 1 - state.current;
    state.message = `${players[state.current].name}'s turn`;
  }
  applyState();
  runAutomaticTurn();
}

function availableNumericalNumbers(playerIndex) {
  return remainingNumericalNumbers(state.realBoard, playerIndex);
}

function remainingNumericalNumbers(board, playerIndex) {
  const allowed = playerIndex === 0 ? [1, 3, 5, 7, 9] : [2, 4, 6, 8];
  const used = new Set(
    board.flat()
      .filter(value => value !== "" && value !== null)
      .map(Number)
  );
  return allowed.filter(number => !used.has(number));
}

function showNumberPicker(row, col) {
  pendingNumberMove = { row, col };
  const oddTurn = state.current === 0;
  const nativeNumbers = nativeState
    ? nativeState.legalMoves
      .filter(move => move.row === row && move.col === col)
      .map(move => Number(move.value))
    : null;
  const numbers = nativeNumbers || (oddTurn ? [1, 3, 5, 7, 9] : [2, 4, 6, 8]);
  const available = new Set(nativeNumbers || availableNumericalNumbers(state.current));
  const options = document.getElementById("numberOptions");
  options.replaceChildren();
  options.classList.toggle("even", !oddTurn);
  document.getElementById("numberPlayerName").textContent = players[state.current].name;
  document.getElementById("numberPrompt").textContent =
    `Select an unused ${oddTurn ? "odd" : "even"} number`;

  for (const number of numbers) {
    const button = document.createElement("button");
    button.type = "button";
    button.className = "number-option";
    button.textContent = number;
    button.disabled = !available.has(number);
    button.addEventListener("click", () => {
      if (!pendingNumberMove || !available.has(number)) return;
      const move = pendingNumberMove;
      pendingNumberMove = null;
      numberOverlay.classList.remove("visible");
      if (nativeBridgeActive) {
        submitNativeMove(move.row, move.col, String(number));
      } else {
        executeMove(move.row, move.col, players[state.current].symbol, number);
      }
    });
    options.appendChild(button);
  }
  numberOverlay.classList.add("visible");
}

function checkGameEnd() {
  const game = games[selectedGame];
  const symbol = players[state.current].symbol;

  if (game.word) {
    const words = getThreeLetterLines();
    if (words.some(word => wordDictionary.has(word))) {
      state.status = "win";
      state.message = `${players[state.current].name} wins with ${words.find(word => wordDictionary.has(word))}!`;
      return;
    }
  }

  if (game.misere && hasLine(game.win)) {
    state.status = "win";
    state.message = `${players[1 - state.current].name} wins!`;
    return;
  }

  if (game.numerical) {
    if (hasNumericalLine(symbol)) {
      state.status = "win";
      state.message = `${players[state.current].name} wins!`;
    } else if (getAvailableMoves().length === 0) {
      state.status = "draw";
      state.message = "Draw!";
    }
    return;
  }

  if (game.scoreMode === "sus") {
    if (getAvailableMoves().length === 0) {
      state.scores.S = state.scores.S || 0;
      state.scores.U = state.scores.U || 0;
      if (state.scores.S > state.scores.U) {
        state.status = "win";
        state.message = `${players[0].name} wins!`;
      } else if (state.scores.U > state.scores.S) {
        state.status = "win";
        state.message = `${players[1].name} wins!`;
      } else {
        state.status = "draw";
        state.message = "Draw!";
      }
      return;
    }
  } else if (game.scoreMode === "khamsa") {
    if (state.moves >= 24) {
      state.scores = countKhamsa(state.realBoard);
      if (state.scores.X > state.scores.O) {
        state.status = "win";
        state.message = `${players[0].name} wins!`;
      } else if (state.scores.O > state.scores.X) {
        state.status = "win";
        state.message = `${players[1].name} wins!`;
      } else {
        state.status = "draw";
        state.message = "Draw!";
      }
      return;
    }
  } else if (game.pyramid) {
    if (hasPyramidLine(symbol)) {
      state.status = "win";
      state.message = `${players[state.current].name} wins!`;
      return;
    } else if (getAvailableMoves().length === 0) {
      state.status = "draw";
      state.message = "Draw!";
      return;
    }
  } else if (hasLine(game.win)) {
    state.status = "win";
    state.message = `${players[state.current].name} wins!`;
  } else if (getAvailableMoves().length === 0) {
    state.status = "draw";
    state.message = "Draw!";
  }
}

function hasLine(length) {
  const board = state.realBoard;
  const game = games[selectedGame];
  const symbol = players[state.current].symbol;
  const numberMatches = value => {
    if (!game.numerical) return value === symbol;
    if (value === "" || value == null) return false;
    const number = Number(value);
    return Number.isFinite(number) &&
      (state.current === 0 ? number % 2 === 1 : number % 2 === 0);
  };
  const directions = [[0, 1], [1, 0], [1, 1], [1, -1]];

  for (let row = 0; row < game.rows; row++) {
    for (let col = 0; col < game.cols; col++) {
      if (game.pyramid && board[row][col] === null) continue;
      for (const [dr, dc] of directions) {
        let count = 0;
        for (let step = 0; step < length; step++) {
          const r = row + dr * step;
          const c = col + dc * step;
          if (r < 0 || r >= game.rows || c < 0 || c >= game.cols) break;
          if (!numberMatches(board[r][c])) break;
          count++;
        }
        if (count === length) return true;
      }
    }
  }
  return false;
}

function getThreeLetterLines() {
  const board = state.realBoard;
  const lines = [];
  for (let row = 0; row < 3; row++) lines.push(board[row].join(""));
  for (let col = 0; col < 3; col++) {
    lines.push([board[0][col], board[1][col], board[2][col]].join(""));
  }
  lines.push([board[0][0], board[1][1], board[2][2]].join(""));
  lines.push([board[0][2], board[1][1], board[2][0]].join(""));
  return lines.filter(word => /^[A-Z]{3}$/.test(word));
}

function countSusThrough(board, row, col) {
  let count = 0;
  if (board[row][0] === "S" && board[row][1] === "U" && board[row][2] === "S") count++;
  if (board[0][col] === "S" && board[1][col] === "U" && board[2][col] === "S") count++;
  if (row === col &&
      board[0][0] === "S" && board[1][1] === "U" && board[2][2] === "S") count++;
  if (row + col === 2 &&
      board[0][2] === "S" && board[1][1] === "U" && board[2][0] === "S") count++;
  return count;
}

function chooseSmartSusMove(moves, aiIndex) {
  const aiSymbol = players[aiIndex].symbol;
  const opponentSymbol = players[1 - aiIndex].symbol;
  const board = state.realBoard.map(row => [...row]);
  const scores = { ...state.scores };

  function search(currentIndex, alpha, beta) {
    const emptyCells = [];
    for (let row = 0; row < 3; row++) {
      for (let col = 0; col < 3; col++) {
        if (board[row][col] === "") emptyCells.push({ row, col });
      }
    }
    if (emptyCells.length === 0) {
      return scores[aiSymbol] - scores[opponentSymbol];
    }

    const maximizing = currentIndex === aiIndex;
    let bestScore = maximizing ? -Infinity : Infinity;
    const symbol = players[currentIndex].symbol;
    for (const move of emptyCells) {
      board[move.row][move.col] = symbol;
      const points = countSusThrough(board, move.row, move.col);
      scores[symbol] += points;
      const score = search(1 - currentIndex, alpha, beta);
      scores[symbol] -= points;
      board[move.row][move.col] = "";

      if (maximizing) {
        bestScore = Math.max(bestScore, score);
        alpha = Math.max(alpha, bestScore);
      } else {
        bestScore = Math.min(bestScore, score);
        beta = Math.min(beta, bestScore);
      }
      if (beta <= alpha) break;
    }
    return bestScore;
  }

  let bestMove = moves[0];
  let bestScore = -Infinity;
  let alpha = -Infinity;
  for (const move of moves) {
    board[move.row][move.col] = aiSymbol;
    const points = countSusThrough(board, move.row, move.col);
    scores[aiSymbol] += points;
    const score = search(1 - aiIndex, alpha, Infinity);
    scores[aiSymbol] -= points;
    board[move.row][move.col] = "";

    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
      alpha = Math.max(alpha, bestScore);
    }
  }
  return bestMove;
}

function hasNumericalLine(symbol) {
  const board = state.realBoard;
  const sumLine = line => {
    if (line.some(value => value === "" || value == null)) return false;
    const numbers = line.map(Number);
    if (numbers.some(number => !Number.isFinite(number))) return false;
    return numbers.reduce((sum, number) => sum + number, 0) === 15;
  };

  for (let i = 0; i < 3; i++) {
    if (sumLine([board[i][0], board[i][1], board[i][2]])) return true;
    if (sumLine([board[0][i], board[1][i], board[2][i]])) return true;
  }
  if (sumLine([board[0][0], board[1][1], board[2][2]])) return true;
  if (sumLine([board[0][2], board[1][1], board[2][0]])) return true;
  return false;
}

function hasPyramidLine(symbol) {
  const board = state.realBoard;
  const patterns = [
    [[1, 1], [1, 2], [1, 3]],
    [[0, 2], [1, 2], [2, 2]],
    [[2, 0], [2, 1], [2, 2]],
    [[2, 1], [2, 2], [2, 3]],
    [[2, 2], [2, 3], [2, 4]],
    [[0, 2], [1, 1], [2, 0]],
    [[0, 2], [1, 3], [2, 4]]
  ];
  return patterns.some(pattern => pattern.every(([row, col]) => board[row][col] === symbol));
}

function countKhamsa(board) {
  const score = { X: 0, O: 0 };
  for (let row = 0; row < 5; row++) {
    for (let col = 0; col < 5; col++) {
      const symbol = board[row][col];
      if (!symbol) continue;
      if (col <= 2 && board[row][col + 1] === symbol && board[row][col + 2] === symbol) score[symbol]++;
      if (row <= 2 && board[row + 1][col] === symbol && board[row + 2][col] === symbol) score[symbol]++;
      if (row <= 2 && col <= 2 &&
          board[row + 1][col + 1] === symbol && board[row + 2][col + 2] === symbol) score[symbol]++;
      if (row <= 2 && col >= 2 &&
          board[row + 1][col - 1] === symbol && board[row + 2][col - 2] === symbol) score[symbol]++;
    }
  }
  return score;
}

function usedNumericalNumbers() {
  return state.realBoard.flat()
    .filter(value => value !== "" && value !== null)
    .map(value => Number(value))
    .filter(Number.isFinite);
}

const numericalLines = [
  [[0, 0], [0, 1], [0, 2]],
  [[1, 0], [1, 1], [1, 2]],
  [[2, 0], [2, 1], [2, 2]],
  [[0, 0], [1, 0], [2, 0]],
  [[0, 1], [1, 1], [2, 1]],
  [[0, 2], [1, 2], [2, 2]],
  [[0, 0], [1, 1], [2, 2]],
  [[0, 2], [1, 1], [2, 0]]
];

function numericalHasWinningLine(board) {
  return numericalLines.some(line =>
    line.every(([row, col]) => board[row][col] !== "") &&
    line.reduce((sum, [row, col]) => sum + Number(board[row][col]), 0) === 15
  );
}

function chooseRandomNumericalMove(moves) {
  const move = moves[Math.floor(Math.random() * moves.length)];
  const numbers = availableNumericalNumbers(state.current);
  return { ...move, number: numbers[Math.floor(Math.random() * numbers.length)] };
}

function chooseSmartNumericalMove(moves) {
  const board = state.realBoard.map(row => [...row]);
  const cache = new Map();
  const searchDepth = 4;
  let bestMove = null;
  let bestScore = -Infinity;
  let alpha = -Infinity;

  for (const move of moves) {
    for (const number of availableNumericalNumbers(state.current)) {
      board[move.row][move.col] = String(number);
      const score = numericalHasWinningLine(board)
        ? 100
        : -searchNumerical(
            board, 1 - state.current, 1, searchDepth,
            -Infinity, -alpha, cache
          );
      board[move.row][move.col] = "";

      if (score > bestScore) {
        bestScore = score;
        bestMove = { ...move, number };
      }
      alpha = Math.max(alpha, bestScore);
    }
  }
  return bestMove;
}

function searchNumerical(board, playerIndex, depth, maxDepth, alpha, beta, cache) {
  const key = `${playerIndex}:${board.flat().map(value => value || "0").join("")}`;
  if (cache.has(key)) return cache.get(key);

  const moves = [];
  for (let row = 0; row < 3; row++) {
    for (let col = 0; col < 3; col++) {
      if (board[row][col] === "") moves.push({ row, col });
    }
  }
  if (!moves.length) return 0;
  if (depth > maxDepth) return evaluateNumerical(board, playerIndex);

  const numbers = remainingNumericalNumbers(board, playerIndex);
  let best = -Infinity;
  const originalAlpha = alpha;
  const originalBeta = beta;
  let cutoff = false;
  for (const move of moves) {
    for (const number of numbers) {
      board[move.row][move.col] = String(number);
      const score = numericalHasWinningLine(board)
        ? 100 - depth
        : -searchNumerical(
            board, 1 - playerIndex, depth + 1, maxDepth,
            -beta, -alpha, cache
          );
      board[move.row][move.col] = "";
      best = Math.max(best, score);
      alpha = Math.max(alpha, best);
      if (alpha >= beta) {
        cutoff = true;
        break;
      }
    }
    if (cutoff) break;
  }

  if (!cutoff && best > originalAlpha && best < originalBeta) {
    cache.set(key, best);
  }
  return best;
}

function evaluateNumerical(board, playerIndex) {
  if (canWinNumericallyNow(board, playerIndex)) return 50;
  if (canWinNumericallyNow(board, 1 - playerIndex)) return -50;

  let score = 0;
  for (const line of numericalLines) {
    let sum = 0;
    let filled = 0;
    for (const [row, col] of line) {
      const value = board[row][col];
      if (value !== "") {
        sum += Number(value);
        filled++;
      }
    }

    if (filled === 1) {
      score += Math.max(-3, Math.min(3, sum - 5));
    }
  }
  return playerIndex === 0 ? score : -score;
}

function canWinNumericallyNow(board, playerIndex) {
  const available = new Set(remainingNumericalNumbers(board, playerIndex));
  return numericalLines.some(line => {
    let sum = 0;
    let emptyCount = 0;
    for (const [row, col] of line) {
      const value = board[row][col];
      if (value === "") {
        emptyCount++;
      } else {
        sum += Number(value);
      }
    }
    return emptyCount === 1 && available.has(15 - sum);
  });
}

function chooseSmartWordMove(moves) {
  const letters = "ABCDEFGHIJKLMNOPQRSTUVWXYZ".split("");

  for (const move of moves) {
    for (const letter of letters) {
      const copy = state.realBoard.map(line => [...line]);
      copy[move.row][move.col] = letter;
      if (getThreeLetterLinesFromBoard(copy).some(word => wordDictionary.has(word))) {
        return { ...move, letter };
      }
    }
  }

  const center = moves.find(move => move.row === 1 && move.col === 1) || moves[0];
  return { ...center, letter: letters[Math.floor(Math.random() * letters.length)] };
}

function getThreeLetterLinesFromBoard(board) {
  const lines = [];
  for (let row = 0; row < 3; row++) lines.push(board[row].join(""));
  for (let col = 0; col < 3; col++) {
    lines.push([board[0][col], board[1][col], board[2][col]].join(""));
  }
  lines.push([board[0][0], board[1][1], board[2][2]].join(""));
  lines.push([board[0][2], board[1][1], board[2][0]].join(""));
  return lines.filter(word => /^[A-Z]{3}$/.test(word));
}

function runAutomaticTurn() {
  if (nativeBridgeActive) return;
  if (aiTimer) window.clearTimeout(aiTimer);
  if (state.status !== "turn") return;
  const player = players[state.current];
  if (player.type === "human") return;

  aiTimer = window.setTimeout(() => {
    const moves = getAvailableMoves();
    if (!moves.length) return;

    let move;
    if (games[selectedGame].numerical) {
      move = player.type === "smart"
        ? chooseSmartNumericalMove(moves)
        : chooseRandomNumericalMove(moves);
      if (move) executeMove(move.row, move.col, player.symbol, move.number);
      return;
    } else if (player.type === "smart") {
      move = chooseSmartMove(moves);
    } else {
      move = moves[Math.floor(Math.random() * moves.length)];
    }
    executeMove(move.row, move.col, player.symbol, undefined, move.letter);
  }, 380);
}

function chooseSmartMove(moves) {
  const game = games[selectedGame];
  const playerIndex = state.current;
  const opponentIndex = 1 - playerIndex;
  const playerSymbol = players[playerIndex].symbol;
  const opponentSymbol = players[opponentIndex].symbol;

  if (game.word) {
    return chooseSmartWordMove(moves);
  }

  if (game.infinity) {
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      const ownerCopy = state.ownerBoard.map(row => [...row]);
      applyInfinitySimulation(copy, ownerCopy, move.row, move.col, playerSymbol);
      if (hasLineOnBoard(copy, playerSymbol, 3)) return move;
    }
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      const ownerCopy = state.ownerBoard.map(row => [...row]);
      applyInfinitySimulation(copy, ownerCopy, move.row, move.col, opponentSymbol);
      if (hasLineOnBoard(copy, opponentSymbol, 3)) return move;
    }
    const preferred = moves.find(move => move.row === 1 && move.col === 1) ||
      moves[Math.floor(Math.random() * moves.length)];
    return preferred;
  }

  if (game.mode === "gravity") {
    return chooseConnect4Move(moves, playerSymbol, opponentSymbol);
  }

  if (game.win === 3 && !game.numerical && !game.word && !game.scoreMode) {
    if (game.misere) {
      const safeMoves = [];
      for (const move of moves) {
        const copy = state.realBoard.map(row => [...row]);
        copy[move.row][move.col] = playerSymbol;
        if (!hasLineOnBoard(copy, playerSymbol, 3)) safeMoves.push(move);
      }
      if (safeMoves.length) return choosePerfectTicMove(safeMoves, playerSymbol, opponentSymbol, true);
    } else if (game.pyramid) {
      for (const move of moves) {
        const copy = state.realBoard.map(row => [...row]);
        copy[move.row][move.col] = playerSymbol;
        if (patternsComplete(copy, playerSymbol)) return move;
      }
      for (const move of moves) {
        const copy = state.realBoard.map(row => [...row]);
        copy[move.row][move.col] = opponentSymbol;
        if (patternsComplete(copy, opponentSymbol)) return move;
      }
    } else {
      return choosePerfectTicMove(moves, playerSymbol, opponentSymbol, false);
    }
  }

  if (game.scoreMode === "sus") {
    return chooseSmartSusMove(moves, playerIndex);
  }

  if (game.scoreMode === "khamsa") {
    let bestMove = moves[0];
    let bestScore = -Infinity;
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = playerSymbol;
      const score = countKhamsa(copy)[playerSymbol];
      if (score > bestScore) {
        bestScore = score;
        bestMove = move;
      }
    }
    return bestMove;
  }

  if (game.misere) {
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = playerSymbol;
      if (!hasLineOnBoard(copy, playerSymbol, game.win)) return move;
    }
  }

  if (game.pyramid) {
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = playerSymbol;
      if (patternsComplete(copy, playerSymbol)) return move;
    }
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = opponentSymbol;
      if (patternsComplete(copy, opponentSymbol)) return move;
    }
  }

  if (game.mode === "gravity") {
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = playerSymbol;
      if (hasLineOnBoard(copy, playerSymbol, game.win)) return move;
    }
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = opponentSymbol;
      if (hasLineOnBoard(copy, opponentSymbol, game.win)) return move;
    }
    const center = moves.find(move => move.col === 3);
    if (center) return center;
  }

  if (!game.numerical && !game.word && (game.win === 3)) {
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = playerSymbol;
      if (hasLineOnBoard(copy, playerSymbol, game.win)) return move;
    }
    for (const move of moves) {
      const copy = state.realBoard.map(row => [...row]);
      copy[move.row][move.col] = opponentSymbol;
      if (hasLineOnBoard(copy, opponentSymbol, game.win)) return move;
    }
  }
  return moves[Math.floor(Math.random() * moves.length)];
}

function applyInfinitySimulation(board, ownerBoard, row, col, symbol) {
  const positions = (state.history[symbol] || []).slice();
  if (positions.length >= 3) {
    const oldest = positions[0];
    board[oldest.row][oldest.col] = "";
    ownerBoard[oldest.row][oldest.col] = "";
  }
  board[row][col] = symbol;
  ownerBoard[row][col] = symbol;
}

function choosePerfectTicMove(moves, playerSymbol, opponentSymbol, misere) {
  let bestMove = moves[0];
  let bestScore = -Infinity;

  for (const move of moves) {
    const board = state.realBoard.map(row => [...row]);
    board[move.row][move.col] = playerSymbol;
    const score = minimaxTic(board, false, playerSymbol, opponentSymbol, misere, 0);
    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
    }
  }
  return bestMove;
}

function minimaxTic(board, maximizing, playerSymbol, opponentSymbol, misere, depth) {
  if (hasLineOnBoard(board, playerSymbol, 3)) {
    return misere ? -100 + depth : 100 - depth;
  }
  if (hasLineOnBoard(board, opponentSymbol, 3)) {
    return misere ? 100 - depth : -100 + depth;
  }

  const empty = [];
  for (let row = 0; row < 3; row++) {
    for (let col = 0; col < 3; col++) {
      if (board[row][col] === "") empty.push({ row, col });
    }
  }
  if (!empty.length) return 0;

  if (maximizing) {
    let best = -Infinity;
    for (const move of empty) {
      board[move.row][move.col] = playerSymbol;
      best = Math.max(best, minimaxTic(board, false, playerSymbol, opponentSymbol, misere, depth + 1));
      board[move.row][move.col] = "";
    }
    return best;
  }

  let best = Infinity;
  for (const move of empty) {
    board[move.row][move.col] = opponentSymbol;
    best = Math.min(best, minimaxTic(board, true, playerSymbol, opponentSymbol, misere, depth + 1));
    board[move.row][move.col] = "";
  }
  return best;
}

function chooseConnect4Move(moves, playerSymbol, opponentSymbol) {
  let bestMove = moves.find(move => move.col === 3) || moves[0];
  let bestScore = -Infinity;
  const rootBoard = state.realBoard.map(row => [...row]);

  for (const move of moves) {
    const board = rootBoard.map(row => [...row]);
    board[move.row][move.col] = playerSymbol;
    const score = minimaxConnect4(board, 4, false, playerSymbol, opponentSymbol,
      -Infinity, Infinity);
    if (score > bestScore) {
      bestScore = score;
      bestMove = move;
    }
  }
  return bestMove;
}

function minimaxConnect4(board, depth, maximizing, playerSymbol, opponentSymbol, alpha, beta) {
  if (hasLineOnBoard(board, playerSymbol, 4)) return 100000 + depth;
  if (hasLineOnBoard(board, opponentSymbol, 4)) return -100000 - depth;

  const moves = getConnect4MovesFromBoard(board);
  if (!moves.length || depth === 0) {
    return evaluateConnect4(board, playerSymbol, opponentSymbol);
  }

  if (maximizing) {
    let best = -Infinity;
    for (const move of moves) {
      board[move.row][move.col] = playerSymbol;
      best = Math.max(best, minimaxConnect4(
        board, depth - 1, false, playerSymbol, opponentSymbol, alpha, beta));
      board[move.row][move.col] = "";
      alpha = Math.max(alpha, best);
      if (alpha >= beta) break;
    }
    return best;
  }

  let best = Infinity;
  for (const move of moves) {
    board[move.row][move.col] = opponentSymbol;
    best = Math.min(best, minimaxConnect4(
      board, depth - 1, true, playerSymbol, opponentSymbol, alpha, beta));
    board[move.row][move.col] = "";
    beta = Math.min(beta, best);
    if (alpha >= beta) break;
  }
  return best;
}

function getConnect4MovesFromBoard(board) {
  const moves = [];
  for (let col = 0; col < 7; col++) {
    for (let row = 5; row >= 0; row--) {
      if (board[row][col] === "") {
        moves.push({ row, col });
        break;
      }
    }
  }
  return moves.sort((a, b) => {
    const order = [3, 2, 4, 1, 5, 0, 6];
    return order.indexOf(a.col) - order.indexOf(b.col);
  });
}

function evaluateConnect4(board, playerSymbol, opponentSymbol) {
  let score = 0;
  for (let row = 0; row < 6; row++) {
    if (board[row][3] === playerSymbol) score += 5;
    if (board[row][3] === opponentSymbol) score -= 5;
  }

  for (let row = 0; row < 6; row++) {
    for (let col = 0; col < 7; col++) {
      for (const [dr, dc] of [[0, 1], [1, 0], [1, 1], [1, -1]]) {
        if (row + 3 * dr < 0 || row + 3 * dr >= 6 ||
            col + 3 * dc < 0 || col + 3 * dc >= 7) continue;
        let playerCount = 0;
        let opponentCount = 0;
        for (let step = 0; step < 4; step++) {
          const value = board[row + step * dr][col + step * dc];
          if (value === playerSymbol) playerCount++;
          if (value === opponentSymbol) opponentCount++;
        }
        if (opponentCount === 0) score += [0, 2, 12, 80][playerCount];
        if (playerCount === 0) score -= [0, 2, 12, 100][opponentCount];
      }
    }
  }
  return score;
}

function patternsComplete(board, symbol) {
  const patterns = [
    [[1, 1], [1, 2], [1, 3]],
    [[0, 2], [1, 2], [2, 2]],
    [[2, 0], [2, 1], [2, 2]],
    [[2, 1], [2, 2], [2, 3]],
    [[2, 2], [2, 3], [2, 4]],
    [[0, 2], [1, 1], [2, 0]],
    [[0, 2], [1, 3], [2, 4]]
  ];
  return patterns.some(pattern => pattern.every(([row, col]) => board[row][col] === symbol));
}

function hasLineOnBoard(board, symbol, length) {
  const game = games[selectedGame];
  const directions = [[0, 1], [1, 0], [1, 1], [1, -1]];
  for (let row = 0; row < game.rows; row++) {
    for (let col = 0; col < game.cols; col++) {
      for (const [dr, dc] of directions) {
        let count = 0;
        for (let step = 0; step < length; step++) {
          const r = row + dr * step;
          const c = col + dc * step;
          if (r < 0 || r >= game.rows || c < 0 || c >= game.cols) break;
          if (board[r][c] !== symbol) break;
          count++;
        }
        if (count === length) return true;
      }
    }
  }
  return false;
}

function applyState() {
  const game = games[selectedGame];
  const availableMoves = nativeState ? nativeState.legalMoves : getAvailableMoves();
  const availableKeys = new Set(availableMoves.map(move => `${move.row},${move.col}`));
  boardElement.replaceChildren();
  boardWrapElement.style.aspectRatio = `${game.cols} / ${game.rows}`;
  boardElement.style.gridTemplateColumns = `repeat(${game.cols}, 1fr)`;
  boardElement.style.gridTemplateRows = `repeat(${game.rows}, 1fr)`;
  boardElement.classList.toggle("pyramid-board", Boolean(game.pyramid));
  boardElement.classList.toggle("word-board", Boolean(game.word));
  boardElement.classList.toggle("numerical-board", Boolean(game.numerical));
  boardElement.classList.toggle("memory-board", Boolean(game.memory));

  for (let row = 0; row < game.rows; row++) {
    for (let col = 0; col < game.cols; col++) {
      const slot = document.createElement("button");
      slot.type = "button";
      slot.className = "slot";
      slot.dataset.row = row;
      slot.dataset.col = col;

      const value = state.realBoard[row][col];
      if (value === null) {
        slot.disabled = true;
        slot.classList.add("hidden-slot");
      } else {
        const displayValue =
          game.memory && state.moves > 0 && value !== ""
            ? "?"
            : value;
        const owner = state.ownerBoard[row][col];
        if (owner === "X" || owner === "Odd" || owner === "1") slot.classList.add("piece-one");
        if (owner === "O" || owner === "Even" || owner === "2") slot.classList.add("piece-two");
        if (owner === "S") slot.classList.add("piece-s");
        if (owner === "U") slot.classList.add("piece-u");
        if (!game.numerical && !game.word &&
            (owner === "X" || displayValue === "X" || displayValue === "1")) {
          slot.classList.add("x");
        }
        if (!game.numerical && !game.word &&
            (owner === "O" || displayValue === "O" || displayValue === "2")) {
          slot.classList.add("o");
        }
          if (displayValue) {
            const letter = document.createElement("span");
            letter.className = "piece-letter";
            letter.textContent = displayValue;
            slot.appendChild(letter);
          }

        const isHumanTurn = players[state.current].type === "human";
        const isAvailable = availableKeys.has(`${row},${col}`);
        slot.disabled = state.status !== "turn" || !isHumanTurn || value !== "" || !isAvailable;
        slot.addEventListener("click", () => playMove(row, col));
      }
      boardElement.appendChild(slot);
    }
  }

  document.getElementById("playerOneName").textContent = players[0].name;
  document.getElementById("playerTwoName").textContent = players[1].name;
  document.getElementById("playerOneType").textContent =
    `${formatPlayerType(players[0].type)} · ${players[0].symbol}`;
  document.getElementById("playerTwoType").textContent =
    `${formatPlayerType(players[1].type)} · ${players[1].symbol}`;
  document.getElementById("playerOneCard").classList.toggle(
    "active", state.status === "turn" && state.current === 0
  );
  document.getElementById("playerTwoCard").classList.toggle(
    "active", state.status === "turn" && state.current === 1
  );

  document.getElementById("turnName").textContent =
    state.status === "turn" ? players[state.current].name : "Match complete";
  document.getElementById("turnHint").textContent = state.message;
  document.getElementById("turnPanel").classList.toggle(
    "result", state.status === "win" || state.status === "draw"
  );
  document.getElementById("moveCount").textContent =
    `${state.moves} ${state.moves === 1 ? "move" : "moves"}`;

  const scoreTable = document.getElementById("scoreTable");
  if (game.scoreMode === "sus") {
    scoreTable.hidden = false;
    document.getElementById("scoreTitle").textContent = "SUS Scores";
    document.getElementById("scoreNameOne").textContent = players[0].name;
    document.getElementById("scoreNameTwo").textContent = players[1].name;
    document.getElementById("scoreOne").textContent = state.scores.S;
    document.getElementById("scoreTwo").textContent = state.scores.U;
  } else if (game.scoreMode === "khamsa") {
    state.scores = countKhamsa(state.realBoard);
    scoreTable.hidden = false;
    document.getElementById("scoreTitle").textContent = "Khamsa Scores";
    document.getElementById("scoreNameOne").textContent = players[0].name;
    document.getElementById("scoreNameTwo").textContent = players[1].name;
    document.getElementById("scoreOne").textContent = state.scores.X;
    document.getElementById("scoreTwo").textContent = state.scores.O;
  } else {
    scoreTable.hidden = true;
  }

  if (state.status === "win" || state.status === "draw") {
    window.setTimeout(() => {
      document.getElementById("resultTitle").textContent = state.message;
      resultOverlay.classList.add("visible");
    }, 280);
  }
}

function formatPlayerType(type) {
  if (type === "smart") return "Smart AI";
  if (type === "random") return "Random Computer";
  return "Human";
}

function addLog(message) {
  const paragraph = document.createElement("p");
  paragraph.textContent = message;
  logList.prepend(paragraph);
  while (logList.children.length > 7) logList.lastElementChild.remove();
}

function submitNativeMove(row, col, value) {
  qtController.playMove(row, col, value, applyNativeState);
}

function applyNativeState(payload) {
  const remote = typeof payload === "string" ? JSON.parse(payload) : payload;
  if (remote.status === "error") {
    state.message = remote.message;
    applyState();
    return;
  }

  const previousLastMove = nativeState && nativeState.lastMove;
  nativeState = remote;
  selectedGame = remote.gameId;
  players = remote.players;
  state = {
    board: remote.board,
    realBoard: remote.board,
    displayBoard: remote.displayBoard,
    ownerBoard: remote.ownerBoard,
    current: remote.currentPlayer,
    status: remote.status,
    message: remote.message,
    moves: remote.moves,
    history: {},
    scores: remote.scores
  };
  if (remote.lastMove && remote.lastMove !== previousLastMove) {
    addLog(remote.lastMove);
  }
  applyState();
}

document.querySelectorAll(".game-card[data-game]").forEach(card => {
  card.addEventListener("click", () => openSetup(card.dataset.game));
});

document.getElementById("setupForm").addEventListener("submit", handleSetupSubmit);
document.getElementById("menuButton").addEventListener("click", () => {
  menuOverlay.classList.add("visible");
});
document.getElementById("restartButton").addEventListener("click", startGame);
document.getElementById("playAgainButton").addEventListener("click", startGame);
document.getElementById("resultMenuButton").addEventListener("click", () => {
  resultOverlay.classList.remove("visible");
  menuOverlay.classList.add("visible");
});
document.getElementById("cancelNumberButton").addEventListener("click", () => {
  pendingNumberMove = null;
  numberOverlay.classList.remove("visible");
});

applyState();

if (window.qt && window.qt.webChannelTransport) {
  if (typeof QWebChannel === "undefined") {
    throw new Error("QWebChannel is unavailable in the Qt application.");
  }
  nativeBridgePending = true;
  new QWebChannel(window.qt.webChannelTransport, channel => {
    qtController = channel.objects.gui;
    nativeBridgeActive = true;
    nativeBridgePending = false;
    qtController.stateChanged.connect(applyNativeState);
    qtController.getState(payload => {
      applyNativeState(payload);
      if (pendingNativeGameStart) {
        pendingNativeGameStart = false;
        startGame();
      }
    });
  });
}
