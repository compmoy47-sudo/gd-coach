$ErrorActionPreference = "Stop"
Set-StrictMode -Version Latest
$sourcePath = "chaos-mod/src/main.cpp"
$encoded = (Get-Content -Raw "chaos-mod/src/main.cpp.gz.b64").Trim()
$bytes = [Convert]::FromBase64String($encoded)
$inputStream = [System.IO.MemoryStream]::new($bytes)
$gzip = [System.IO.Compression.GzipStream]::new($inputStream, [System.IO.Compression.CompressionMode]::Decompress)
$output = [System.IO.File]::Create($sourcePath)
try { $gzip.CopyTo($output) } finally { $output.Dispose(); $gzip.Dispose(); $inputStream.Dispose() }
$source = [regex]::Replace([System.IO.File]::ReadAllText($sourcePath), "\r\n", "\n")
$actual = (Get-FileHash $sourcePath -Algorithm SHA256).Hash.ToLowerInvariant()
$expected = "56b564b4ddfd3651e24c1576a52414afbea81227119b7833e8c7951468d54b56"
if ($actual -ne $expected) { throw "Source integrity mismatch: expected $expected, got $actual" }
$source = $source.Replace("gs.m_cameraOffset = {state.originalCameraOffset.x + x, state.originalCameraOffset.y + y};", "gs.m_cameraOffset = cocos2d::CCPoint(state.originalCameraOffset.x + x, state.originalCameraOffset.y + y);")
$source = $source.Replace("gs.m_cameraOffsetTarget = {state.originalCameraOffsetTarget.x + x, state.originalCameraOffsetTarget.y + y};", "gs.m_cameraOffsetTarget = cocos2d::CCPoint(state.originalCameraOffsetTarget.x + x, state.originalCameraOffsetTarget.y + y);")
$source = $source.Replace("if (play == this && !chaos::runtime().internalInput &&", "if (play && static_cast<GJBaseGameLayer*>(play) == static_cast<GJBaseGameLayer*>(this) && !chaos::runtime().internalInput &&")
$source = $source.Replace("snapshot.lastJitter = {};", "snapshot.lastJitter = cocos2d::CCPoint(0.f, 0.f);")
$source = $source.Replace("snapshot.extraOffset = {};", "snapshot.extraOffset = cocos2d::CCPoint(0.f, 0.f);")
$source = $source.Replace("snapshot.lastJitter = {x, y};", "snapshot.lastJitter = cocos2d::CCPoint(x, y);")
$oldChooser = '(?s)    int choosePreset\(Runtime& state\) \{.*?\n    \}\n\n    void finishEffect'
$newChooser = @'
    int choosePreset(Runtime& state) {
        buildPresets(state);
        std::vector<int> candidates;
        candidates.reserve(state.presets.size());
        for (int i = 0; i < static_cast<int>(state.presets.size()); ++i) {
            auto const& preset = state.presets[static_cast<size_t>(i)];
            if (categoryEnabled(preset.category)) candidates.push_back(i);
        }
        if (candidates.empty()) return -1;
        return candidates[static_cast<size_t>(randomInt(state, 0, static_cast<int>(candidates.size()) - 1))];
    }

    void finishEffect
'@
$source = [regex]::Replace($source, $oldChooser, $newChooser, 1)
if ($source.Contains("totalCategoryWeight") -or $source.Contains("int totalWeight = 0;")) { throw "Weighted effect selection remains" }
if (-not $source.Contains("candidates[static_cast<size_t>(randomInt(state, 0, static_cast<int>(candidates.size()) - 1))]")) { throw "Uniform selector patch failed" }
$source = $source.Replace("cocos2d::CCLayerColor* clutterLayer = nullptr;", "cocos2d::CCLayerRGBA* clutterLayer = nullptr;")
$source = $source.Replace("state.clutterLayer = cocos2d::CCLayerColor::create(ccc4(0, 0, 0, 0), win.width, win.height);", "state.clutterLayer = cocos2d::CCLayerRGBA::create();")
if (-not $source.Contains("bool isCurrentPlayer(PlayLayer* play")) {
$restorePattern = '(?s)void restorePlayer\(PlayerSnapshot& snapshot\)\s*\{\s*if\s*\(!snapshot\.valid\s*\|\|\s*!snapshot\.player\)\s*return;\s*'
$newRestore = @'
    bool isCurrentPlayer(PlayLayer* play, PlayerSnapshot const& snapshot) {
        return play && snapshot.valid && snapshot.player &&
            (play->m_player1 == snapshot.player || play->m_player2 == snapshot.player);
    }

    void restorePlayer(PlayerSnapshot& snapshot, PlayLayer* play) {
        if (!isCurrentPlayer(play, snapshot)) {
            snapshot = {};
            return;
        }
'@
if (-not [regex]::IsMatch($source, $restorePattern)) { throw "Player restore function pattern missing" }
$source = [regex]::Replace($source, $restorePattern, $newRestore, 1)
$oldCallsPattern = 'restorePlayer\(state\.players\[0\]\);\s*restorePlayer\(state\.players\[1\]\);'
$newCalls = @'
restorePlayer(state.players[0], play);
        restorePlayer(state.players[1], play);
'@
$source = [regex]::Replace($source, $oldCallsPattern, $newCalls, 1)
$source = [regex]::Replace($source, 'if\s*\(!snapshot\.valid\s*\|\|\s*!p\s*\|\|\s*p->m_isDead\)\s*return;', 'if (!isCurrentPlayer(play, snapshot) || !p || p->m_isDead) return;', 1)
$source = [regex]::Replace($source, 'void applyComboPlayer\(Runtime& state, Preset const& preset, ComboRecipe const& recipe\)', 'void applyComboPlayer(PlayLayer* play, Runtime& state, Preset const& preset, ComboRecipe const& recipe)', 1)
$source = [regex]::Replace($source, 'applyComboPlayer\(state, preset, recipe\);', 'applyComboPlayer(play, state, preset, recipe);', 1)
}
$required = @("bool isCurrentPlayer(PlayLayer* play", "restorePlayer(state.players[0], play)", "applyComboPlayer(play, state, preset, recipe)", "state.clutterLayer = cocos2d::CCLayerRGBA::create();")
foreach ($needle in $required) { if (-not $source.Contains($needle)) { throw "Required safety patch missing: $needle" } }
$forbidden = @("if (play == this &&", "gs.m_cameraOffset = {", "snapshot.lastJitter = {};", "snapshot.extraOffset = {};", "snapshot.lastJitter = {x, y};", "cocos2d::CCLayerColor* clutterLayer", "cocos2d::CCLayer* clutterLayer", "state.clutterLayer = cocos2d::CCLayer::create()", "state.clutterLayer = cocos2d::CCLayerColor::create(")
foreach ($needle in $forbidden) { if ($source.Contains($needle)) { throw "Forbidden unpatched code remains: $needle" } }
$difficultyHelpers = @'
    int chaosDifficulty() {
        auto value = Mod::get()->getSettingValue<std::string>("chaos-difficulty");
        if (value == "easy") return 0;
        if (value == "insane") return 2;
        if (value == "hell") return 3;
        if (value == "absolute") return 4;
        return 1;
    }

    bool difficultyAllows(Preset const& preset) {
        switch (chaosDifficulty()) {
            case 0: return preset.tier <= 2;
            case 1: return preset.tier <= 3;
            case 2: return preset.tier <= 4;
            case 3: return preset.tier >= 2;
            default: return true;
        }
    }

    float difficultyDurationScale() {
        static constexpr float values[] = {0.86f, 1.0f, 1.12f, 1.22f, 1.34f};
        return values[chaosDifficulty()];
    }

    float difficultyBreakScale() {
        static constexpr float values[] = {1.25f, 1.0f, 0.82f, 0.68f, 0.52f};
        return values[chaosDifficulty()];
    }
'@
$anchor = "    const char* tierName(int tier) {"
if (-not $source.Contains($anchor)) { throw "Difficulty helper insertion anchor missing" }
if (-not $source.Contains("int chaosDifficulty()")) { $source = $source.Replace($anchor, $difficultyHelpers + [Environment]::NewLine + $anchor) }
$source = $source.Replace("if (categoryEnabled(preset.category)) candidates.push_back(i);", "if (categoryEnabled(preset.category) && difficultyAllows(preset)) candidates.push_back(i);")
$source = $source.Replace("state.effectDuration = baseDuration * (0.88f + preset.tier * 0.045f);", "state.effectDuration = baseDuration * (0.88f + preset.tier * 0.045f) * difficultyDurationScale();")
$source = $source.Replace("state.breakRemaining = randomFloat(state, 1.3f, 3.3f);", "state.breakRemaining = randomFloat(state, 1.3f, 3.3f) * difficultyBreakScale();")
$requiredDifficulty = @("int chaosDifficulty()", "difficultyAllows(preset)", "difficultyDurationScale()", "difficultyBreakScale()")
foreach ($needle in $requiredDifficulty) { if (-not $source.Contains($needle)) { throw "Difficulty feature missing: $needle" } }

[System.IO.File]::WriteAllText($sourcePath, $source, [System.Text.UTF8Encoding]::new($false))
Write-Host "Chaos Mod source restored, integrity checked, and safety patches applied."
