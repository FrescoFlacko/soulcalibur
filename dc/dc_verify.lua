-- SoulCalibur (USA) runtime probe for Flycast 2.7 (Lua 5.4), run by dc/dc_verify.py.
--
-- Plays the game from cold boot with scripted pad input and logs what it reads from RAM once per second and
-- at every change of screen. Every setting comes from the environment, so the script holds no paths:
--
--   SC_VERIFY_LOG       telemetry log (required)
--   SC_VERIFY_SCENARIO  battle   title, main menu, character select, then an arcade match that is played
--                       attract  no input: logos, opening, title, exhibition
--                       menus    every main-menu entry in SC_VERIFY_VISITS, entered and left again
--                       opening  runs of consecutive frames of the opening movie, for comparing two builds
--                       lockstep a match from fixed random numbers that nobody plays, for the same
--   SC_VERIFY_COMBAT    seconds of a running round before the end (60)
--   SC_VERIFY_MAX       limit in seconds of emulated time (600)
--   SC_VERIFY_SHOTS     directory for framebuffer dumps (needs rend.EmulateFramebuffer=yes)
--   SC_VERIFY_RAM       debugging: "vb,vb,..." dumps the image's data and BSS at these V-blanks (needs SHOTS)
--   SC_VERIFY_POKE      debugging: "vb:address:word,..." (hex) writes these words at these V-blanks
--   SC_VERIFY_RECORD    debugging: "address,address,..." (hex): log these 8 words of every frame, not the fighters'
--   SC_VERIFY_SYMBOLS   lockstep, opening: the addresses in the gcc build of the functions in RETAIL_SYMBOLS
--
-- Both builds keep every global at its retail address (symbols.txt), so one RAM map serves both.

local function num(name, default) return tonumber(os.getenv(name) or "") or default end
local LOG = os.getenv("SC_VERIFY_LOG")
local SCENARIO = os.getenv("SC_VERIFY_SCENARIO") or "battle"
local COMBAT_FRAMES = num("SC_VERIFY_COMBAT", 60) * 60
local MAX_FRAMES = num("SC_VERIFY_MAX", 600) * 60
local SHOTS = os.getenv("SC_VERIFY_SHOTS")
local SYMBOLS = {}
for a in (os.getenv("SC_VERIFY_SYMBOLS") or ""):gmatch("%d+") do SYMBOLS[#SYMBOLS + 1] = tonumber(a) end
local VISITS = {}
for v in (os.getenv("SC_VERIFY_VISITS") or ""):gmatch("%d+") do VISITS[#VISITS + 1] = tonumber(v) end

-- Dreamcast controller bits as flycast.input takes them.
local BTN = { B = 0x0002, A = 0x0004, START = 0x0008, UP = 0x0010, DOWN = 0x0020,
              LEFT = 0x0040, RIGHT = 0x0080, Y = 0x0200, X = 0x0400 }

local SYSTEM        = 0x8C24A4D4 -- g_system
local SYS_FRAME     = SYSTEM + 0x0AC -- frames run by the main loop
local SYS_MODE      = SYSTEM + 0x0B0 -- index into g_mode_table: even = init, odd = update
local SYS_MODE_TIME = SYSTEM + 0x0B4 -- frames in that mode
local SYS_PAUSED    = SYSTEM + 0x118
local SYS_VBLANKS   = SYSTEM + 0x430 -- game_vblank_handler's counter
local FIGHTERS      = 0x8C24A958 -- g_fighters[2]
local FIGHTER_SIZE  = 0x86DC
local F_ROOT        = 0x5DB0     -- root matrix; x, y, z at +0x30
local F_CHARACTER   = 0x5C30
local F_LIFE        = 0x7D54     -- float, 240 = full
local MATCH         = 0x8C25B710 -- g_match
local M_RULE        = MATCH + 0x64
local M_SCENE       = MATCH + 0x74 -- 4 intro, 0 ready, 1 fight, 22 KO, 24 result (round_scene_update)
local STAGE         = 0x8C25B8BC -- g_stage_id
local SCENE_TIME    = 0x8C24A3D4 -- g_round_scene_phase_time
local MENU_PAGE     = 0x8C25BAD4 -- *g_main_menu_state: page (0 main, 1 museum), entry, ..., mode (0 = waits for input)
local MENU_ENTRY    = MENU_PAGE + 4
local MENU_BUSY     = MENU_PAGE + 24
local MODE_NAMES    = 0x8C20D3E0 -- g_mode_name_table: data the port keeps byte for byte
local RNEXT         = 0x8C21AECC -- rand's state
local LFSR          = 0x8C159060 -- rand_lfsr's
local LCG           = 0x8C159064 -- rand_lcg_unit's
-- syTmrGenGetCount, syTmrGetCount, game_update_frame, vmu_lcd_update
local RETAIL_SYMBOLS = { 0x8C220060, 0x8C21FDBE, 0x8C031800, 0x8C0C33C0 }
local AICA          = 0xA0700000 -- 64 channels x 0x80; word 0 bit 14 = KYONB (key on)

local r8, r16, r32 = flycast.memory.read8, flycast.memory.read16, flycast.memory.read32
local w32 = flycast.memory.write32

local function read_words(addr, n)
  local t = flycast.memory.readTable32(addr, n)      -- keyed by absolute address
  local out = {}
  for i = 1, n do out[i] = t[addr + 4 * (i - 1)] or 0 end
  return out
end

local RAM_AT = {}
for v in (os.getenv("SC_VERIFY_RAM") or ""):gmatch("%d+") do RAM_AT[tonumber(v)] = true end
local POKES = {}
for at, a, v in (os.getenv("SC_VERIFY_POKE") or ""):gmatch("(%d+):(%x+):(%x+)") do
  POKES[#POKES + 1] = { tonumber(at), tonumber(a, 16), tonumber(v, 16) }
end
local function dump_ram(path, from, to)
  local f = assert(io.open(path, "wb"))
  for a = from, to - 4, 4096 do
    local w = read_words(a, 1024)
    f:write(string.pack("<" .. string.rep("I4", 1024), table.unpack(w)))
  end
  f:close()
end

-- A fault (address error, illegal instruction, or a bad stack pointer when an interrupt comes) resets the console and
-- leaves no trace. Small handlers at the vector base catch it: they store r0-r15, pr, ssr and spc below REGS_END and
-- stop there, so that the log can say where it happened. TRAP starts with the check of r15 that the interrupt entry
-- (VBR + 0x600) branches to; the catcher itself is at TRAP + 0x20.
local TRAP, REGS_END, trapped = 0x8C00F400, 0x8C00A100, false
local TRAP_CODE = {
  0xC80360F3, 0x40298B06, 0xCA8C4019, 0x8B012008, 0x00FAA2F8, 0x000900FA, 0x00090009, 0x00090009, 0xD00B40FA, 0x40334043,
  0x20F64022, 0x20D620E6, 0x20B620C6, 0x209620A6, 0x20762086, 0x20562066, 0x20362046, 0x20162026, 0x201601FA, 0x0009AFFE,
  REGS_END }

local logf = assert(io.open(LOG, "w"))
local function log(fmt, ...) logf:write(string.format(fmt, ...), "\n") end
local function f32(bits) return string.unpack("<f", string.pack("<I4", bits)) end
local function in_ram(p) return p >= 0x8C000000 and p < 0x8D000000 end

local vb = 0
local booted, build = false, "?"

-- Buttons are pulses: press(mask, n) holds mask for n frames (default 4); apply_input() turns the wanted set
-- into press and release edges once per frame.
local held, pulses = 0, {}
local function press(mask, frames) pulses[mask] = math.max(pulses[mask] or 0, frames or 4) end
local function apply_input()
  local want = 0
  for mask, n in pairs(pulses) do
    if n > 0 then want = want | mask; pulses[mask] = n - 1 end
  end
  local up, down = held & ~want, want & ~held
  if up ~= 0 then flycast.input.releaseButtons(1, up) end
  if down ~= 0 then flycast.input.pressButtons(1, down) end
  held = want
end

-- Framebuffer dump: the PVR registers that describe the displayed frame, then each field's lines from the 32-bit
-- VRAM area. dc_verify.py turns it into a PNG.
local shots = 0
local function fbdump(tag)
  if not SHOTS then return end
  local ctrl, sof1, sof2 = r32(0xA05F8044), r32(0xA05F8050), r32(0xA05F8054)
  local size, spg = r32(0xA05F805C), r32(0xA05F80D0)
  local words, lines = (size & 0x3FF) + 1, ((size >> 10) & 0x3FF) + 1
  local stride = (words + ((size >> 20) & 0x3FF) - 1) * 4
  local interlaced = (spg & 0x10) ~= 0
  local f = io.open(string.format("%s/%02d_%s.fb", SHOTS, shots, tag), "wb")
  if not f then log("E vb=%d shot_failed=%s", vb, tag) return end
  f:write(string.format("FB ctrl=%08X words=%d lines=%d fields=%d\n", ctrl, words, lines, interlaced and 2 or 1))
  for _, sof in ipairs(interlaced and { sof1, sof2 } or { sof1 }) do
    for y = 0, lines - 1 do
      local t = read_words(0xA5000000 + ((sof + y * stride) & 0x7FFFFF), words)
      for i = 1, words do t[i] = string.pack("<I4", t[i]) end
      f:write(table.concat(t))
    end
  end
  f:close()
  shots = shots + 1
  log("E vb=%d shot=%s ctrl=%08X sof=%08X/%08X size=%08X spg=%08X", vb, tag, ctrl, sof1, sof2, size, spg)
end
local shot_done = {}
local function shot_once(tag)
  if not shot_done[tag] then shot_done[tag] = true; fbdump(tag) end
end

-- Telemetry -----------------------------------------------------------------

local function fighter(i)
  local f = FIGHTERS + i * FIGHTER_SIZE
  local root = r32(f + F_ROOT)
  local at = in_ram(root) and root + 0x30 or nil
  return { life = f32(r32(f + F_LIFE)), char = r32(f + F_CHARACTER), x = at and f32(r32(at)) or 0,
           y = at and f32(r32(at + 4)) or 0, z = at and f32(r32(at + 8)) or 0 }
end

local stats = { combat = 0, rounds = 0, stalls = 0, max_pause = 0, max_freeze = 0, life_min = { 240, 240 },
                moved = { 0, 0 }, aica_max = 0, missed = 0, modes = {}, kos = 0 }
local last_frame, last_vbl, pause, freeze = -1, -1, 0, 0
local last_pos, was_combat = {}, false

local function aica_on()
  local on = 0
  for ch = 0, 63 do if (r32(AICA + ch * 0x80) & 0x4000) ~= 0 then on = on + 1 end end
  return on
end

local function sample(tag)
  local a, b = fighter(0), fighter(1)
  local on = aica_on()
  stats.aica_max = math.max(stats.aica_max, on)
  log("%s vb=%d mode=%d mt=%d frame=%d vbl=%d rule=%d scene=%d st=%d paused=%d stage=%d menu=%d/%d chars=%d,%d " ..
      "life=%.2f,%.2f pos=%.3f/%.3f/%.3f;%.3f/%.3f/%.3f aica=%d combat=%d", tag, vb, r32(SYS_MODE), r32(SYS_MODE_TIME),
      r32(SYS_FRAME), r32(SYS_VBLANKS), r32(M_RULE), r32(M_SCENE), r32(SCENE_TIME), r32(SYS_PAUSED), r32(STAGE),
      r32(MENU_PAGE), r32(MENU_ENTRY), a.char, b.char, a.life, b.life, a.x, a.y, a.z, b.x, b.y, b.z, on, stats.combat)
end

local rebooted = false
local function watch(combat)
  -- The main loop waits while the disc loads; the V-blank handler never does.
  local frame, vbl = r32(SYS_FRAME), r32(SYS_VBLANKS)
  if combat and was_combat then stats.missed = stats.missed + 1 - (frame - last_frame) end     -- V-blanks without a frame
  if frame == last_frame then
    pause = pause + 1
    stats.max_pause = math.max(stats.max_pause, pause)
    if pause == 900 then stats.stalls = stats.stalls + 1; log("E vb=%d STALL main loop stopped for 900 frames", vb) end
  else
    pause = 0
  end
  if vbl < last_vbl then rebooted = true end           -- a jump to 0 or syBtExit: back through the boot ROM
  if vbl == last_vbl then
    freeze = freeze + 1
    stats.max_freeze = math.max(stats.max_freeze, freeze)
    if freeze == 180 then stats.stalls = stats.stalls + 1; log("E vb=%d STALL V-blank counter frozen", vb) end
  else
    freeze = 0
  end
  last_frame, last_vbl = frame, vbl
  if combat then
    if not was_combat then
      stats.rounds = stats.rounds + 1
      log("E vb=%d ROUND %d stage=%d chars=%d,%d", vb, stats.rounds, r32(STAGE), fighter(0).char, fighter(1).char)
    end
    for i = 0, 1 do
      local p, q = fighter(i), last_pos[i]
      stats.life_min[i + 1] = math.min(stats.life_min[i + 1], p.life)
      if q then
        local d = math.abs(p.x - q.x) + math.abs(p.z - q.z)
        if d < 100 then stats.moved[i + 1] = stats.moved[i + 1] + d end
      end
      last_pos[i] = p
    end
  else
    if was_combat then
      log("E vb=%d ROUND_END life=%.1f,%.1f scene=%d", vb, fighter(0).life, fighter(1).life, r32(M_SCENE))
    end
    last_pos = {}
  end
  was_combat = combat
end

local done, exiting = false, false
local function finish(reason)
  if done then return end
  if reason == "rebooted" then                         -- what the last calls left below the stack's top
    local words = read_words(0x8C00F000, 256)
    for i, v in ipairs(words) do words[i] = string.format("%08X", v) end
    log("E vb=%d REBOOT stack=%s", vb, table.concat(words, "/"))
  elseif trapped and r32(REGS_END - 4) ~= 0 then
    local regs, frames = read_words(REGS_END - 76, 19), {}
    for i = 1, 19 do regs[i] = string.format("%08X", regs[i]) end
    local sp = tonumber(regs[16], 16)
    for a = sp, sp + 1020, 4 do
      local v = in_ram(sp) and r32(a) or 0
      if v >= 0x8C010000 and v < 0x8C392000 then frames[#frames + 1] = string.format("%X:%08X", a - sp, v) end
    end
    log("E vb=%d EXCEPTION code=%X address=%08X regs=%s stack=%s", vb, r32(0xFF000024), r32(0xFF00000C),
        table.concat(regs, "/"), table.concat(frames, "/"))
  end
  done = true
  pulses = {}
  apply_input()
  sample("F")
  local modes = {}
  for k in pairs(stats.modes) do modes[#modes + 1] = k end
  table.sort(modes)
  log("END reason=%s vb=%d build=%s combat_frames=%d rounds=%d stalls=%d max_pause=%d max_freeze=%d missed=%d life_min=%.1f,%.1f " ..
      "moved=%.1f,%.1f aica_max=%d modes=%s shots=%d", reason, vb, build, stats.combat, stats.rounds, stats.stalls,
      stats.max_pause, stats.max_freeze, stats.missed, stats.life_min[1], stats.life_min[2], stats.moved[1], stats.moved[2],
      stats.aica_max, table.concat(modes, "/"), shots)
  logf:close()
end

-- Input scripts -------------------------------------------------------------

local key_now, key_frames = "", 0

local ways = { BTN.RIGHT, BTN.UP, BTN.LEFT, BTN.DOWN }
local function drive_combat()
  local t = vb % 90
  if t < 60 then press(ways[(vb // 90) % 4 + 1], 1) end
  if t % 12 == 3 then press(BTN.X) end               -- horizontal
  if t % 12 == 9 then press(BTN.Y) end               -- vertical
  if t == 70 then press(BTN.B) end                   -- kick
  if t == 80 then press(BTN.A, 8) end                -- guard
end

local ATTRACT = { [9] = true, [19] = true, [21] = true, [23] = true, [25] = true, [71] = true }
local visit = { i = 1, state = "menu", t = 0 }
local function drive_menus(mode, phase)
  local want = VISITS[visit.i]
  if not want then finish("menus_done") return end
  if visit.state == "menu" then
    if mode == 11 and r32(SYS_MODE_TIME) > 60 and r32(MENU_BUSY) == 0 then
      local page, entry = r32(MENU_PAGE), r32(MENU_ENTRY)
      if page == 0 and entry == want then visit.chosen = true end
      if page ~= 0 and not visit.chosen then
        if phase % 30 == 0 then press(BTN.B) end      -- still in the museum of the last visit
      elseif page == 0 and entry ~= want then
        if phase % 20 == 0 then press(BTN.DOWN) end
      elseif phase % 30 == 0 then
        press(BTN.A)                                  -- the entry; in the museum its first one
      end
    elseif mode ~= 11 and mode ~= 10 and mode ~= 9 and mode ~= 8 then
      visit.state, visit.t = "inside", 0
      log("E vb=%d MENU entered index=%d mode=%d", vb, want, mode)
    elseif mode == 9 and phase == 0 then
      press(BTN.START)
    end
  elseif visit.state == "inside" then
    visit.t = visit.t + 1
    if visit.t == 420 then shot_once(string.format("menu_%02d", want)) end
    if visit.t > 60 and visit.t < 400 and visit.t % 60 == 0 then press(visit.t % 120 == 0 and BTN.DOWN or BTN.UP) end
    if visit.t > 450 then visit.state, visit.t = "leave", 0 end
  else
    visit.t = visit.t + 1
    if mode == 11 then
      log("E vb=%d MENU left index=%d after %d frames", vb, want, visit.t)
      visit.i, visit.state, visit.chosen = visit.i + 1, "menu", false
    elseif visit.t > 2400 then
      log("E vb=%d MENU index=%d could not leave mode=%d", vb, want, mode)
      finish("menu_stuck")
    elseif ATTRACT[mode] then                         -- back; some entries return to the title or the attract loop
      if phase == 0 then press(BTN.START) end
    elseif visit.t < 300 then
      if phase == 0 then press(BTN.B) end
    else                                              -- the character select has a pause menu: cancel, options, quit
      local step = ({ [0] = BTN.START, [40] = BTN.DOWN, [60] = BTN.DOWN, [80] = BTN.A })[visit.t % 180]
      if step then press(step) end
    end
  end
end

-- Lockstep: from tick 1 of the first round's intro on, both builds get the same random numbers and the timer
-- the random functions mix in stands still. Nobody touches the pad (a press can land one tick apart in two builds).
-- The recorder. A V-blank finds the two builds at different points of a frame, so the game keeps the log itself:
-- game_update_frame, called once a frame, reaches vmu_lcd_update, its last call, through REC_CODE. In the 20th
-- frame of the mode in REC_STATE[3] that sets the random seeds and the frame number; from then on it stores the 16
-- words of REC_WORDS in a ring of 64 records. All of it lies where the disc's boot code (IP.BIN) was.
local REC_AT, REC_STATE, REC_RING = 0x8C008400, 0x8C008500, 0x8C009000
local REC_CODE = {
  0x5042D418, 0x89112008, 0x6212D117, 0x32305343, 0x50118B24, 0x8B218814, 0x1402E000, 0xE7046143, 0x62167110, 0x47106316,
  0x22328FFB, 0xD60F6542, 0xC93F6053, 0x40084008, 0x360C4008, 0x71306143, 0x6216E710, 0x62226316, 0x8B014311, 0x6222323C,
  0x47102622, 0x76048FF5, 0x24527501, 0x412B5141, 0x00090009, REC_STATE, SYS_MODE, REC_RING }
local REC_SEEDS = { RNEXT, 0x1234567, LFSR, 0x2345678, LCG, 0x3456789, SYS_FRAME, 0x10000 }
local REC_WORDS = { SYS_FRAME, -1, M_SCENE, -1, SCENE_TIME, -1, STAGE, -1, RNEXT, -1, LFSR, -1, LCG, -1 }   -- address, -1
for i = 0, 1 do                                      -- or pointer, offset
  local f = FIGHTERS + i * FIGHTER_SIZE
  for o = 0x30, 0x38, 4 do table.insert(REC_WORDS, f + F_ROOT) table.insert(REC_WORDS, o) end
  table.insert(REC_WORDS, f + F_LIFE) table.insert(REC_WORDS, -1)
end
table.insert(REC_WORDS, SYS_MODE_TIME) table.insert(REC_WORDS, -1)
local extra = 14                                     -- the 8th word on
for a in (os.getenv("SC_VERIFY_RECORD") or ""):gmatch("%x+") do
  if extra < 30 then REC_WORDS[extra + 1], REC_WORDS[extra + 2], extra = tonumber(a, 16), -1, extra + 2 end
end

local function symbol(i) return (build == "shc" and RETAIL_SYMBOLS or SYMBOLS)[i] end
local function pin(i)                                -- a timer that rand mixes in: mov #85,r0; rts; nop
  for k, code in ipairs({ 0xE055, 0x000B, 0x0009 }) do flycast.memory.write16(symbol(i) + 2 * (k - 1), code) end
  log("E vb=%d timer %d pinned", vb, i)
end
local function poke(at, words) for i, v in ipairs(words) do w32(at + 4 * (i - 1), v & 0xFFFFFFFF) end end
local function record(mode)
  pin(2)
  poke(REC_AT, REC_CODE)
  poke(REC_STATE, { 0, symbol(4), 1, mode })
  poke(REC_STATE + 16, REC_SEEDS)
  poke(REC_STATE + 48, REC_WORDS)
  for a = symbol(3) & ~3, symbol(3) + 0x100, 4 do     -- the function's literal
    if r32(a) == symbol(4) then
      w32(a, REC_AT)
      log("E vb=%d recorder in place at mode time %d", vb, r32(SYS_MODE_TIME))
      return
    end
  end
  finish("no_recorder")
end

local lock = { seen = 0, on = false }
local function read_records()                        -- the new ones, into the log
  local count = r32(REC_STATE)
  if count - lock.seen > 63 then log("E vb=%d records lost", vb); lock.seen = count - 63 end
  while lock.seen < count do
    local w = read_words(REC_RING + (lock.seen % 64) * 64, 16)
    lock.seen = lock.seen + 1
    local bits = {}
    for i = 8, 15 do bits[#bits + 1] = string.format("%08X", w[i]) end
    lock.t = w[1] - 0x10000
    log("L tick=%d scene=%d st=%d stage=%d rand=%08X lfsr=%08X lcg=%08X state=%s", lock.t, w[2], w[3], w[4], w[5], w[6],
        w[7], table.concat(bits, "/"))
  end
end
local function lockstep(mode)
  if not lock.on then lock.on = true; record(mode) return end
  read_records()
  local t = lock.t or -1
  if t % 600 >= 300 and t % 600 < 304 and t ~= lock.shot then lock.shot = t; fbdump(string.format("lockstep_1_%05d", t)) end
  if SHOTS and os.getenv("SC_VERIFY_DUMP") and t % 30 == 0 then
    local f = io.open(string.format("%s/state_%05d.bin", SHOTS, t), "wb")
    for _, r in ipairs({ { SYSTEM, 0x484 }, { FIGHTERS, 2 * FIGHTER_SIZE }, { MATCH, 0x3EC } }) do
      local w = read_words(r[1], r[2] // 4)
      for i = 1, #w do w[i] = string.pack("<I4", w[i]) end
      f:write(table.concat(w))
    end
    f:close()
  end
end

-- Consecutive frames, by the frame the opening itself is at: a build that starts it later shows the same pictures.
local OPENING = { { 300, 303 }, { 900, 903 }, { 1800, 1803 }, { 3000, 3003 }, { 4200, 4203 } }
local opening = { t = -1 }
local function drive_opening(mode)
  if mode ~= 71 then
    if opening.t > 600 then finish("opening_done") end
    return
  end
  local t = r32(SYS_MODE_TIME)
  if t == opening.t then return end
  if opening.t < 0 then record(mode) else read_records() end
  opening.t = t
  for _, s in ipairs(OPENING) do
    if t >= s[1] and t <= s[2] then fbdump(string.format("opening_1_%05d", t)) end
  end
  if t > OPENING[#OPENING][2] then finish("opening_done") end
end

local function drive(mode, combat, phase)
  if mode == 31 then                                  -- the memory card prompt after boot, on every scenario
    if key_frames > 300 and phase == 2 then press(BTN.START) end
    return
  end
  if SCENARIO == "attract" then                       -- the exhibition comes last, after the opening and the title
    if mode == 23 and key_frames > 620 then finish("exhibition_seen") end
    return
  end
  if SCENARIO == "opening" then drive_opening(mode) return end
  if SCENARIO == "menus" and (mode == 11 or visit.chosen or visit.state ~= "menu") then drive_menus(mode, phase) return end
  if SCENARIO == "lockstep" and mode == 1 then lockstep(mode) return end
  if combat then drive_combat() return end
  if mode == 5 then return end
  if mode == 11 then                                  -- main menu: the first entry, arcade
    if r32(SYS_MODE_TIME) > 60 and phase == 10 then press(BTN.A) end
  elseif mode == 15 then
    if r32(SYS_MODE_TIME) > 120 and (phase == 10 or phase == 40) then press(BTN.A) end
  elseif r32(SYS_MODE_TIME) > 60 then
    if phase == 2 then press(BTN.START) elseif phase == 32 then press(BTN.A) end
  end
end

local function tick()
  vb = vb + 1
  if vb >= MAX_FRAMES then finish("max_frames") return end
  if not booted then
    local p = r32(MODE_NAMES)                         -- in both images; zero until the loader has read them
    if not in_ram(p) or r32(SYS_VBLANKS) == 0 or r32(SYS_VBLANKS) > 100000 then return end
    build = r32(RETAIL_SYMBOLS[1]) == 0xE0FFD225 and "shc" or "gcc"
    booted = true
    log("E vb=%d IMAGE build=%s", vb, build)
    if SCENARIO == "lockstep" or SCENARIO == "opening" then
      if build == "gcc" and #SYMBOLS < 4 then finish("no_symbols") return end
      pin(1)
    end
  end
  for _, p in ipairs(POKES) do if p[1] == vb then w32(p[2], p[3]) end end
  if RAM_AT[vb] then
    dump_ram(string.format("%s/ram_%05d.bin", SHOTS, vb), 0x8C010000, 0x8C640000)
    dump_ram(string.format("%s/aica_%05d.bin", SHOTS, vb), 0xA0800000, 0xA0A00000)    -- sound memory
    dump_ram(string.format("%s/aicareg_%05d.bin", SHOTS, vb), AICA, AICA + 0x3000)
  end
  if r32(SYS_FRAME) >= 2 and not trapped then
    trapped = true
    if r32(TRAP + 0x100) == 0x00090009 and r32(TRAP + 0x600) == 0x00090009 then
      for i = 1, #TRAP_CODE do w32(TRAP + 4 * (i - 1), TRAP_CODE[i]) end
      w32(REGS_END - 4, 0)
      w32(TRAP + 0x100, 0x0009AF8E)                   -- general exceptions: bra catcher; nop
      w32(TRAP + 0x600, 0x40FAACFE)                   -- interrupts: bra TRAP; ldc r0,dbr
      w32(0x8C0000E0, TRAP + 0x20)                    -- leaving for the boot ROM (syBtExit)
      log("E vb=%d traps set", vb)
    else
      log("E vb=%d no traps: %08X %08X", vb, r32(TRAP + 0x100), r32(TRAP + 0x600))
    end
  end
  local mode, scene = r32(SYS_MODE), r32(M_SCENE)
  local combat = mode == 1 and scene == 1 and r32(SYS_PAUSED) == 0
  if combat then stats.combat = stats.combat + 1 end
  stats.modes[mode] = true
  watch(combat)
  if rebooted then finish("rebooted") return end
  if stats.stalls > 0 then finish("stalled") return end
  local key = string.format("%d/%s", mode | 1, (mode == 1 or mode == 21 or mode == 23) and scene or "-")
  if key ~= key_now then
    key_now, key_frames = key, 0
    sample("C")
  else
    key_frames = key_frames + 1
    if vb % 60 == 0 then sample("S") end
  end
  if SCENARIO ~= "opening" and SCENARIO ~= "lockstep" then
    if combat then
      if stats.combat == 60 or stats.combat == 600 or stats.combat % 1200 == 0 then shot_once("fight_" .. stats.combat) end
    elseif SCENARIO ~= "menus" then
      local at = { [71] = { 600, 1500, 3000 }, [9] = { 150 }, [11] = { 120 }, [15] = { 100 }, [19] = { 100 },
                   [23] = { 600 }, [21] = { 600, 1200 }, [25] = { 300 }, [1] = { 90 },
                   [31] = { 240 } }
      for _, f in ipairs(at[mode] or {}) do
        if key_frames == f then shot_once(string.format("mode%02d_%d_%d", mode, mode == 1 and scene or 0, f)) end
      end
    end
  end
  if stats.combat >= COMBAT_FRAMES and (SCENARIO == "battle" or SCENARIO == "lockstep") then finish("combat_done") return end
  drive(mode, combat, vb % 60)
end

log("BEGIN scenario=%s combat=%d max=%d shots=%s lua=%s", SCENARIO, COMBAT_FRAMES // 60, MAX_FRAMES // 60,
    SHOTS and "yes" or "no", _VERSION)

-- Flycast 2.7 sometimes pauses by itself. The overlay callback goes on then: it counts its own calls since the last
-- V-blank and asks Flycast to resume. (rend.ThreadedRendering=no: both callbacks run on one thread.)
local idle = 0
flycast_callbacks = {
  overlay = function()
    idle = idle + 1
    if done or idle < 300 then return end
    idle = 0
    log("E vb=%d resumed", vb)
    logf:flush()
    pcall(flycast.emulator.resume)
  end,
  vblank = function()
    idle = 0
    if done then
      if not exiting then exiting = true; flycast.emulator.exit() end
      return
    end
    local ok, err = pcall(tick)
    if not ok then log("E vb=%d LUA_ERROR %s", vb, tostring(err)) end
    if not done then
      apply_input()
      if vb % 60 == 0 then logf:flush() end
    end
  end,
}
