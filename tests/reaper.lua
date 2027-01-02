-- Run by REAPER in the release tests as its __startup.lua, with these set:
--   KLAVISH_DIR   the folder for the project and the results
--   KLAVISH_MODE  make: a new project with Klavish and turned controls, saved as song.rpp.  open: opens that project and checks the controls
--   KLAVISH_FX    the name to look for, such as VST3i:Klavish
local dir, mode, fx = os.getenv("KLAVISH_DIR"), os.getenv("KLAVISH_MODE"), os.getenv("KLAVISH_FX")
local function log(s) local f = io.open(dir .. "/" .. mode .. ".txt", "a"); f:write(s .. "\n"); f:close() end
local want = { Sound = 2 / 3, ["Note ending"] = 1, Release = .4, Brightness = .65, Volume = .55 }      -- by name: the Audio Unit lists them in another order
local function main()
  log("REAPER " .. reaper.GetAppVersion()); local song = dir .. "/song.rpp"
  if mode == "make" then
    reaper.InsertTrackAtIndex(0, false); local t = reaper.GetTrack(0, 0); local n = reaper.TrackFX_AddByName(t, fx, false, -1)
    if n < 0 then log("FAIL " .. fx .. " was not found"); return end
    for i = 0, 4 do local _, p = reaper.TrackFX_GetParamName(t, n, i, ""); if not want[p] then log("FAIL unknown control " .. p); return end; reaper.TrackFX_SetParamNormalized(t, n, i, want[p]) end
    reaper.Main_SaveProjectEx(0, song, 0)
  else reaper.Main_openProject("noprompt:" .. song) end
  local t = reaper.GetTrack(0, 0); if not t or reaper.TrackFX_GetCount(t) ~= 1 then log("FAIL no plugin in the project"); return end
  local _, name = reaper.TrackFX_GetFXName(t, 0, ""); local _, file = reaper.TrackFX_GetNamedConfigParm(t, 0, "fx_ident"); log("loaded " .. name .. " from " .. tostring(file))
  if reaper.TrackFX_GetNumParams(t, 0) < 5 then log("FAIL the plugin did not load"); return end
  for i = 0, 4 do
    local _, p = reaper.TrackFX_GetParamName(t, 0, i, ""); local _, s = reaper.TrackFX_GetFormattedParamValue(t, 0, i, ""); local x = reaper.TrackFX_GetParamNormalized(t, 0, i); local v = want[p] or -1
    log(string.format("%s %-8s %.4f  %s", math.abs(x - v) < .005 and "ok  " or "FAIL", p, x, s))
  end
  log("done")
end
local ok, e = pcall(main); if not ok then log("FAIL " .. tostring(e)) end
