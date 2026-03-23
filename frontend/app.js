// ─── Canvas Setup ─────────────────────────────────────────────────────────────
const canvas = document.getElementById('road-canvas');
const ctx    = canvas.getContext('2d');

const CANVAS_W = canvas.width;    // 800
const CANVAS_H = canvas.height;   // 480
const ROAD_X   = 100;             // road left edge
const ROAD_W   = 600;             // road width (3 lanes)
const LANE_W   = ROAD_W / 3;      // 200px per lane
const GRID_ROWS = 5;
const CELL_H   = CANVAS_H / GRID_ROWS;   // 96px
const CELL_W   = LANE_W;                  // 200px
const CAR_W    = 52;
const CAR_H    = 70;

// Lane center pixel x
function laneToPx(col) {
  return ROAD_X + col * CELL_W + CELL_W / 2;
}

// Row bottom-left pixel y (row 0 = bottom)
function rowToY(row) {
  return CANVAS_H - (row + 1) * CELL_H;
}

// ─── Smooth car x (frontend interpolation) ────────────────────────────────────
let displayX = laneToPx(1);  // smooth pixel x

// ─── Road scroll (laneOffset for dashed lines animation) ──────────────────────
let laneOffset  = 0;
let scrollSpeed = 0;   // 0 = static, >0 = forward

// ─── Last state from backend ──────────────────────────────────────────────────
let lastState = {
  car_x: 0.0, current_lane: 1,
  flag_enabled: false, collision: false, path_found: false,
  recommended_lane: -1,
  obstacles: [], dfs_path: [],
  action: 'none', severity: 'safe',
};

// ─── Drawing ──────────────────────────────────────────────────────────────────

function drawRoad() {
  // Grass
  ctx.fillStyle = '#1a2e1a';
  ctx.fillRect(0, 0, CANVAS_W, CANVAS_H);

  // Road surface
  ctx.fillStyle = '#3a3a3a';
  ctx.fillRect(ROAD_X, 0, ROAD_W, CANVAS_H);

  // Subtle cell grid lines
  ctx.strokeStyle = 'rgba(255,255,255,0.07)';
  ctx.lineWidth = 1;
  ctx.setLineDash([]);
  for (let r = 1; r < GRID_ROWS; ++r) {
    const y = rowToY(r - 1);
    ctx.beginPath();
    ctx.moveTo(ROAD_X, y);
    ctx.lineTo(ROAD_X + ROAD_W, y);
    ctx.stroke();
  }

  // Road edges (solid white)
  ctx.strokeStyle = '#cccccc';
  ctx.lineWidth = 3;
  ctx.setLineDash([]);
  ctx.beginPath();
  ctx.moveTo(ROAD_X, 0);           ctx.lineTo(ROAD_X, CANVAS_H);
  ctx.moveTo(ROAD_X + ROAD_W, 0); ctx.lineTo(ROAD_X + ROAD_W, CANVAS_H);
  ctx.stroke();

  // Lane dividers (dashed — scroll when ↑ held)
  const DASH = 30, GAP = 20, CYCLE = DASH + GAP;
  ctx.strokeStyle = '#aaaaaa';
  ctx.lineWidth = 2;
  ctx.setLineDash([DASH, GAP]);
  [ROAD_X + LANE_W, ROAD_X + LANE_W * 2].forEach(x => {
    ctx.lineDashOffset = -(laneOffset % CYCLE);
    ctx.beginPath();
    ctx.moveTo(x, 0);
    ctx.lineTo(x, CANVAS_H);
    ctx.stroke();
  });
  ctx.setLineDash([]);
}

function drawDfsPath(dfsPath) {
  ctx.fillStyle = 'rgba(76, 201, 176, 0.30)';
  dfsPath.forEach(cell => {
    const x = ROAD_X + cell.col * CELL_W + 2;
    const y = rowToY(cell.row) + 2;
    ctx.fillRect(x, y, CELL_W - 4, CELL_H - 4);
  });

  // 경로 셀 테두리
  ctx.strokeStyle = 'rgba(76, 201, 176, 0.7)';
  ctx.lineWidth = 2;
  dfsPath.forEach(cell => {
    const x = ROAD_X + cell.col * CELL_W + 2;
    const y = rowToY(cell.row) + 2;
    ctx.strokeRect(x, y, CELL_W - 4, CELL_H - 4);
  });
}

function drawObstacles(obstacles) {
  obstacles.forEach(cell => {
    const x = ROAD_X + cell.col * CELL_W;
    const y = rowToY(cell.row);

    // 빨간 블록
    ctx.fillStyle = 'rgba(200, 30, 30, 0.85)';
    ctx.beginPath();
    ctx.roundRect(x + 8, y + 6, CELL_W - 16, CELL_H - 12, 6);
    ctx.fill();

    // X 텍스트
    ctx.fillStyle = '#fff';
    ctx.font = 'bold 28px Consolas, monospace';
    ctx.textAlign = 'center';
    ctx.textBaseline = 'middle';
    ctx.fillText('✕', x + CELL_W / 2, y + CELL_H / 2);
  });
}

function drawCar(col, collision) {
  // 부드러운 x 이동
  const targetX = laneToPx(col);
  displayX += (targetX - displayX) * 0.25;

  const cx = displayX;
  const cy = rowToY(0) + CELL_H / 2;   // row 0 중앙

  ctx.save();
  ctx.translate(cx, cy);

  // Body
  ctx.fillStyle = collision ? '#e53935' : '#1565C0';
  ctx.beginPath();
  ctx.roundRect(-CAR_W / 2, -CAR_H / 2, CAR_W, CAR_H, 7);
  ctx.fill();

  // Windshield
  ctx.fillStyle = collision ? '#ff8a80' : '#64b5f6';
  ctx.beginPath();
  ctx.roundRect(-CAR_W / 2 + 6, -CAR_H / 2 + 7, CAR_W - 12, CAR_H * 0.35, 3);
  ctx.fill();

  // Wheels
  ctx.fillStyle = '#111';
  const WW = 8, WH = 16;
  ctx.fillRect(-CAR_W / 2 - WW + 2, -CAR_H / 2 + 5,  WW, WH);
  ctx.fillRect( CAR_W / 2 - 2,      -CAR_H / 2 + 5,  WW, WH);
  ctx.fillRect(-CAR_W / 2 - WW + 2,  CAR_H / 2 - 21, WW, WH);
  ctx.fillRect( CAR_W / 2 - 2,       CAR_H / 2 - 21, WW, WH);

  ctx.restore();
}

function render(state) {
  laneOffset += scrollSpeed;
  drawRoad();
  if (state.flag_enabled) drawDfsPath(state.dfs_path);
  drawObstacles(state.obstacles);
  drawCar(state.current_lane, state.collision);
}

// ─── Animation Loop ───────────────────────────────────────────────────────────

(function animationLoop() {
  render(lastState);
  requestAnimationFrame(animationLoop);
})();

// ─── Status Panel ─────────────────────────────────────────────────────────────

function updateStatusPanel(state) {
  const laneNames = ['Left', 'Center', 'Right'];
  document.getElementById('stat-lane').textContent =
    laneNames[state.current_lane] ?? state.current_lane;
  document.getElementById('stat-action').textContent   = state.action;
  document.getElementById('stat-severity').textContent = state.severity;
  document.getElementById('stat-flag').textContent =
    state.flag_enabled ? 'ON' : 'OFF';

  // Overlays
  const collisionEl = document.getElementById('warning-overlay');
  const avoidEl     = document.getElementById('avoid-overlay');
  collisionEl.style.display = state.collision ? 'flex' : 'none';
  avoidEl.style.display =
    (state.flag_enabled && state.path_found && !state.collision)
      ? 'flex' : 'none';

  const wrapper = document.getElementById('canvas-wrapper');
  wrapper.classList.toggle('collision', state.collision);
  wrapper.classList.toggle('avoid',
    state.flag_enabled && state.path_found && !state.collision);

  const indicator = document.getElementById('flag-indicator');
  indicator.textContent = state.flag_enabled ? 'ON' : 'OFF';
  indicator.className   = `flag-indicator ${state.flag_enabled ? 'on' : 'off'}`;
}

// ─── Vehicle State Polling (100ms) ────────────────────────────────────────────

function pollVehicleState() {
  fetch('/api/vehicle/state')
    .then(res => res.json())
    .then(state => {
      lastState = state;
      updateStatusPanel(state);
    })
    .catch(() => {});
}

setInterval(pollVehicleState, 100);
pollVehicleState();

// ─── Keyboard Control ─────────────────────────────────────────────────────────

const keysHeld = {};

document.addEventListener('keydown', e => {
  if (['ArrowLeft', 'ArrowRight', 'ArrowUp', 'ArrowDown'].includes(e.key)) {
    e.preventDefault();
    keysHeld[e.key] = true;
  }
});
document.addEventListener('keyup', e => { keysHeld[e.key] = false; });

function sendMove(direction) {
  fetch('/api/vehicle/move', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: JSON.stringify({ direction }),
  }).catch(() => {});
}

// ← → : 레인 변경 (80ms 간격)
setInterval(() => {
  if (keysHeld['ArrowLeft'])  sendMove('left');
  if (keysHeld['ArrowRight']) sendMove('right');
}, 80);

// ↑ : 그리드 전진 (300ms 간격 — 너무 빠른 advance 방지)
let lastAdvanceTime = 0;
setInterval(() => {
  const now = Date.now();
  if (keysHeld['ArrowUp'] && now - lastAdvanceTime >= 300) {
    sendMove('up');
    scrollSpeed = 10;
    lastAdvanceTime = now;
  }
  if (!keysHeld['ArrowUp']) scrollSpeed = 0;
}, 50);

// ─── Speed Display ────────────────────────────────────────────────────────────

setInterval(() => {
  const el = document.getElementById('stat-speed');
  if (!el) return;
  el.textContent = keysHeld['ArrowUp'] ? '▲ 전진' : '■ 정지';
}, 100);

// ─── Toggle Button ────────────────────────────────────────────────────────────

document.getElementById('toggle-btn').addEventListener('click', () => {
  const btn = document.getElementById('toggle-btn');
  btn.disabled = true;
  fetch('/api/flag/toggle', {
    method: 'POST',
    headers: { 'Content-Type': 'application/json' },
    body: '{}',
  })
    .then(res => res.json())
    .then(() => pollVehicleState())
    .catch(() => {})
    .finally(() => { btn.disabled = false; });
});
