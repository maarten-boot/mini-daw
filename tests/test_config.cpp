#include "minidaw/config.hpp"
#include "minidaw/presets.hpp"  // writeFileReplacing

#include <catch2/catch_test_macros.hpp>

#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>

using namespace minidaw;
namespace fs = std::filesystem;

namespace {

struct TempDir {
    fs::path path;
    TempDir()
    {
        std::random_device rd;
        path = fs::temp_directory_path() / ("minidaw-test-" + std::to_string(rd()));
        fs::create_directories(path);
    }
    ~TempDir()
    {
        std::error_code ec;
        fs::remove_all(path, ec);
    }
};

std::string readFile(const fs::path& p)
{
    std::ifstream in(p, std::ios::binary);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // namespace

TEST_CASE("T-UI-04: min_contrast = 7.0 in the config file", "[config][T-UI-04]")
{
    auto r = parseConfig("[ui]\nmin_contrast = 7.0\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.contrast.minimum() == 7.0);
}

TEST_CASE("Config: presets, comments, case and CRLF", "[config]")
{
    auto r = parseConfig("; comment\r\n# other comment\r\n[UI]\r\nMin_Contrast = max ; inline comment\r\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.contrast.preset == ContrastPreset::Max);
}

TEST_CASE("T-UI-05: config value below 4.5 is rejected and AA is kept", "[config][T-UI-05]")
{
    auto r = parseConfig("[ui]\nmin_contrast = 3\n", "test.ini");
    REQUIRE(r.warnings.size() == 1);
    CHECK(r.warnings[0].find("test.ini line 2") != std::string::npos);
    CHECK(r.config.contrast.minimum() == kMinContrastAA);
}

TEST_CASE("Config: unknown keys and bad lines give warnings, not errors", "[config]")
{
    auto r = parseConfig("[ui]\ncolour = red\nnot a setting\n[\n");
    CHECK(r.warnings.size() == 3);
    CHECK(r.config.contrast.minimum() == kMinContrastAA);
}

TEST_CASE("Empty or missing config gives defaults", "[config][T-UI-01]")
{
    CHECK(parseConfig("").config.contrast.minimum() == kMinContrastAA);
    auto r = loadConfigFile("/this/path/does/not/exist/config.ini");
    CHECK(r.warnings.empty());
    CHECK(r.config.contrast.minimum() == kMinContrastAA);
}

TEST_CASE("The default config text parses without warnings", "[config]")
{
    auto r = parseConfig(defaultConfigText());
    CHECK(r.warnings.empty());
    CHECK(r.config.contrast.preset == ContrastPreset::AA);
}

TEST_CASE("T-REC-15: sync_to_disk in [recording], default on", "[config][T-REC-15]")
{
    CHECK(parseConfig("").config.recording.syncToDisk);
    CHECK(parseConfig(defaultConfigText()).config.recording.syncToDisk);
    CHECK_FALSE(parseConfig("[recording]\nsync_to_disk = false\n").config.recording.syncToDisk);
    CHECK_FALSE(parseConfig("[recording]\nsync_to_disk = Off\n").config.recording.syncToDisk);
    CHECK(parseConfig("[recording]\nsync_to_disk = yes\n").config.recording.syncToDisk);
    auto bad = parseConfig("[recording]\nsync_to_disk = maybe\n");
    CHECK(bad.config.recording.syncToDisk);
    REQUIRE(bad.warnings.size() == 1);
    CHECK(bad.warnings[0].find("sync_to_disk") != std::string::npos);

    TempDir dir;
    AppConfig cfg;
    cfg.recording.syncToDisk = false;
    REQUIRE(saveConfigFile(dir.path / "config.ini", cfg).empty());
    CHECK_FALSE(loadConfigFile(dir.path / "config.ini").config.recording.syncToDisk);
}

TEST_CASE("T-REC-22: recording folder and MIDI timing in the config", "[config][T-REC-22]")
{
    auto d = parseConfig(defaultConfigText());
    CHECK(d.warnings.empty());
    CHECK(d.config.recording.folder.empty());
    CHECK(d.config.recording.midiTiming == MidiTiming::Ppq);
    CHECK(recordingFolder(d.config.recording) == defaultRecordingFolder());
    CHECK(defaultRecordingFolder().filename() == "mini-daw");

    // A Windows path in quotes keeps its backslashes; \\ and \" still work.
    auto r = parseConfig("[recording]\nfolder = \"D:\\Takes\\Jam\"\nmidi_timing = SMPTE\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.recording.folder == "D:\\Takes\\Jam");
    CHECK(r.config.recording.midiTiming == MidiTiming::Smpte);
    CHECK(parseConfig("[recording]\nfolder = \"a\\\\b \\\"q\\\"\"\n").config.recording.folder == "a\\b \"q\"");

    auto bad = parseConfig("[recording]\nmidi_timing = bpm\n");
    CHECK(bad.config.recording.midiTiming == MidiTiming::Ppq);
    REQUIRE(bad.warnings.size() == 1);
    CHECK(bad.warnings[0].find("midi_timing") != std::string::npos);

    TempDir dir;
    AppConfig cfg;
    cfg.recording.folder = "C:\\Users\\me\\Music \"live\"";
    cfg.recording.midiTiming = MidiTiming::Smpte;
    REQUIRE(saveConfigFile(dir.path / "config.ini", cfg).empty());
    const auto back = loadConfigFile(dir.path / "config.ini");
    CHECK(back.warnings.empty());
    CHECK(back.config.recording.folder == cfg.recording.folder);
    CHECK(back.config.recording.midiTiming == MidiTiming::Smpte);
}

TEST_CASE("T-REC-22: hand-written Windows folder paths", "[config][T-REC-22]")
{
    auto folder = [](const std::string& line) {
        auto r = parseConfig("[recording]\n" + line + "\n");
        CHECK(r.warnings.empty());
        return r.config.recording.folder;
    };
    CHECK(folder("folder = \"D:\\Takes\\\"") == "D:\\Takes\\");             // trailing backslash in quotes
    CHECK(folder("folder = \"D:\\Takes\\\"  ; my takes") == "D:\\Takes\\");  // ... with a comment after
    CHECK(folder("folder = \\\\server\\takes") == "\\\\server\\takes");      // network path without quotes
    CHECK(folder("folder = \"\\\\\\\\server\\takes\"") == "\\\\server\\takes");  // in quotes, two backslashes stand for one
    CHECK(folder("folder = D:\\My Takes ; comment") == "D:\\My Takes");

    // Saved by mini-daw and read back: a trailing backslash and a quote survive.
    TempDir dir;
    for (const std::string value : {"D:\\Takes\\", "E:\\a \"b\"\\", "\\\\server\\x"}) {
        AppConfig cfg;
        cfg.recording.folder = value;
        REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
        const auto back = loadConfigFile(dir.path / "c.ini");
        CHECK(back.warnings.empty());
        CHECK(back.config.recording.folder == value);
    }
}

TEST_CASE("setConfigValue keeps comments and other lines", "[config]")
{
    const std::string before = "; my notes\n[ui]\n; keep me\nmin_contrast = AA\n\n[other]\nx = 1\n";
    const std::string after = setConfigValue(before, "ui", "min_contrast", "AAA");
    CHECK(after == "; my notes\n[ui]\n; keep me\nmin_contrast = AAA\n\n[other]\nx = 1\n");
}

TEST_CASE("setConfigValue adds a missing key or section", "[config]")
{
    CHECK(setConfigValue("[ui]\n", "ui", "min_contrast", "Max") == "[ui]\nmin_contrast = Max\n");
    CHECK(setConfigValue("[ui]\n\n[other]\nx = 1\n", "ui", "min_contrast", "Max") ==
          "[ui]\nmin_contrast = Max\n\n[other]\nx = 1\n");
    CHECK(setConfigValue("; header\n", "ui", "min_contrast", "Max") == "; header\n\n[ui]\nmin_contrast = Max\n");
    CHECK(setConfigValue("", "ui", "min_contrast", "AA") == "[ui]\nmin_contrast = AA\n");
}

TEST_CASE("T-UI-03/04: an interactive change is saved and read back", "[config][T-UI-03][T-UI-04]")
{
    TempDir dir;
    const fs::path file = dir.path / "sub" / "config.ini";

    SECTION("new file is created with the default comments")
    {
        AppConfig cfg;
        cfg.contrast = {ContrastPreset::AAA};
        REQUIRE(saveConfigFile(file, cfg).empty());
        const std::string text = readFile(file);
        CHECK(text.find("; mini-daw configuration") != std::string::npos);
        CHECK(loadConfigFile(file).config.contrast.preset == ContrastPreset::AAA);
    }
    SECTION("existing file keeps the user's own comments")
    {
        fs::create_directories(file.parent_path());
        std::ofstream(file) << "; my own note\n[ui]\nmin_contrast = AA\n";
        AppConfig cfg;
        cfg.contrast = {ContrastPreset::Custom, 12.5};
        REQUIRE(saveConfigFile(file, cfg).empty());
        const std::string text = readFile(file);
        CHECK(text.find("; my own note") != std::string::npos);
        CHECK(loadConfigFile(file).config.contrast.minimum() == 12.5);
    }
}

TEST_CASE("T-UI-12: font_size in the config file", "[config][T-UI-12]")
{
    CHECK(parseConfig("[ui]\nfont_size = 20\n").config.fontSize == 20.0f);
    auto low = parseConfig("[ui]\nfont_size = 8\n");
    CHECK(low.warnings.size() == 1);
    CHECK(low.config.fontSize == kDefaultFontSize);
    CHECK(parseConfig("[ui]\nfont_size = big\n").warnings.size() == 1);
}

TEST_CASE("T-DEV-03: audio settings in the config file", "[config][T-DEV-03]")
{
    auto r = parseConfig("[audio]\n"
                         "input_device = \"Line In (High Definition Audio Device)\"  ; my interface\n"
                         "output_device = (none)\n"
                         "sample_rate = 44100\n"
                         "buffer_size = 128\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.audio.inputDevice == "Line In (High Definition Audio Device)");
    CHECK(r.config.audio.outputDevice == kNoDevice);
    CHECK(r.config.audio.sampleRate == 44100);
    CHECK(r.config.audio.bufferFrames == 128);
}

TEST_CASE("Audio settings: bad values give warnings and defaults", "[config]")
{
    auto r = parseConfig("[audio]\nsample_rate = 1000\nbuffer_size = lots\ninput_device = \"unclosed\n");
    CHECK(r.warnings.size() == 3);
    CHECK(r.config.audio.sampleRate == kDefaultSampleRate);
    CHECK(r.config.audio.bufferFrames == kDefaultBufferFrames);
}

TEST_CASE("Device names with quotes and semicolons survive save and load", "[config][T-DEV-03]")
{
    TempDir dir;
    const fs::path file = dir.path / "config.ini";
    AppConfig cfg;
    cfg.fontSize = 22;
    cfg.audio.inputDevice = "Mic \"Pro\"; USB #2";
    cfg.audio.outputDevice = kDefaultDevice;
    cfg.audio.sampleRate = 96000;
    cfg.audio.bufferFrames = 512;
    REQUIRE(saveConfigFile(file, cfg).empty());
    auto r = loadConfigFile(file);
    CHECK(r.warnings.empty());
    CHECK(r.config.fontSize == 22.0f);
    CHECK(r.config.audio == cfg.audio);
}

TEST_CASE("quoteConfigString escapes quotes and backslashes", "[config]")
{
    CHECK(quoteConfigString("a\"b\\c") == "\"a\\\"b\\\\c\"");
}

TEST_CASE("T-PLAY-10: latency_correction_ms in [recording]", "[config][T-PLAY-10]")
{
    CHECK(parseConfig(defaultConfigText()).config.recording.latencyCorrectionMs == 0);
    CHECK(parseConfig("[recording]\nlatency_correction_ms = -12\n").config.recording.latencyCorrectionMs == -12);
    for (const char* bad : {"600", "1.5", "x", ""}) {
        const auto r = parseConfig(std::string("[recording]\nlatency_correction_ms = ") + bad + "\n");
        CHECK(r.config.recording.latencyCorrectionMs == 0);
        CHECK(r.warnings.size() == 1);
    }
    TempDir dir;
    AppConfig cfg;
    cfg.recording.latencyCorrectionMs = 25;
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    CHECK(loadConfigFile(dir.path / "c.ini").config.recording.latencyCorrectionMs == 25);
}

TEST_CASE("T-UI-14: window place and size in the config; where it goes at start", "[config][T-UI-14]")
{
    // Default: remember on, nothing saved yet.
    {
        const auto r = parseConfig(defaultConfigText());
        CHECK(r.warnings.empty());
        CHECK(r.config.window.remember);
        CHECK_FALSE(r.config.window.hasGeometry);
        CHECK_FALSE(restoredWindowRect(r.config.window, {{0, 0, 1920, 1040}}).has_value());
    }
    // Saved and read back, other lines kept.
    TempDir dir;
    const fs::path file = dir.path / "config.ini";
    AppConfig cfg;
    cfg.fontSize = 20;
    cfg.window = {true, true, -1500, 40, 1400, 900, true};
    REQUIRE(saveConfigFile(file, cfg).empty());
    const auto back = loadConfigFile(file);
    CHECK(back.warnings.empty());
    CHECK(back.config.fontSize == 20.0f);
    const WindowSettings& w = back.config.window;
    CHECK(w.remember);
    CHECK(w.hasGeometry);
    CHECK(w.x == -1500);  // a monitor left of the main one
    CHECK(w.y == 40);
    CHECK(w.width == 1400);
    CHECK(w.height == 900);
    CHECK(w.maximized);
    // remember = false: not used at start, and nothing new is needed to read it.
    {
        const auto r = parseConfig("[window]\nremember = false\nx = 10\ny = 10\nwidth = 800\nheight = 600\n");
        CHECK(r.warnings.empty());
        CHECK_FALSE(r.config.window.remember);
        CHECK_FALSE(restoredWindowRect(r.config.window, {{0, 0, 1920, 1040}}).has_value());
    }
    // Bad or missing values: a warning, default place.
    {
        const auto r = parseConfig("[window]\nx = 10\ny = left\nwidth = 800\nheight = 600\nmaximized = maybe\n");
        CHECK(r.warnings.size() == 2);
        CHECK_FALSE(r.config.window.hasGeometry);
        CHECK_FALSE(r.config.window.maximized);
        CHECK_FALSE(parseConfig("[window]\nx = 10\ny = 10\nwidth = 800\n").config.window.hasGeometry);
        CHECK(parseConfig("[window]\nwidth = 50\n").warnings.size() == 1);
    }

    const std::vector<ScreenRect> twoScreens = {{0, 0, 1920, 1040}, {-1600, 0, 1600, 860}};
    WindowSettings s;
    s.hasGeometry = true;
    // On a screen: unchanged.
    s.x = 100, s.y = 80, s.width = 1600, s.height = 900;
    CHECK(restoredWindowRect(s, twoScreens) == ScreenRect{100, 80, 1600, 900});
    // On the left screen, too big for it: smaller and moved inside.
    s.x = -1500, s.y = 40, s.width = 1700, s.height = 900;
    CHECK(restoredWindowRect(s, twoScreens) == ScreenRect{-1600, 0, 1600, 860});
    // Partly off the right edge: moved back.
    s.x = 1800, s.y = 500, s.width = 800, s.height = 600;
    CHECK(restoredWindowRect(s, twoScreens) == ScreenRect{1120, 440, 800, 600});
    // The left screen is gone: default place.
    s.x = -1500, s.y = 40, s.width = 1400, s.height = 800;
    CHECK_FALSE(restoredWindowRect(s, {{0, 0, 1920, 1040}}).has_value());
    // Only a sliver (60 px) on screen: default place.
    s.x = 1860, s.y = 100;
    CHECK_FALSE(restoredWindowRect(s, {{0, 0, 1920, 1040}}).has_value());
    // No screens reported: default place.
    s.x = 100;
    CHECK_FALSE(restoredWindowRect(s, {}).has_value());
}

TEST_CASE("T-REC-34: auto record settings in the config", "[config][T-REC-34]")
{
    const auto def = parseConfig(defaultConfigText());
    CHECK(def.warnings.empty());
    CHECK(def.config.recording.autoPauseSeconds == 5);
    CHECK(def.config.recording.autoThresholdDb == -40);
    const auto r = parseConfig("[recording]\nauto_pause_seconds = 12\nauto_threshold_db = -55\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.recording.autoPauseSeconds == 12);
    CHECK(r.config.recording.autoThresholdDb == -55);
    const auto bad = parseConfig("[recording]\nauto_pause_seconds = 0\nauto_threshold_db = -10\n");
    CHECK(bad.warnings.size() == 2);
    CHECK(bad.config.recording.autoPauseSeconds == 5);
    CHECK(bad.config.recording.autoThresholdDb == -40);
    TempDir dir;
    AppConfig cfg;
    cfg.recording.autoPauseSeconds = 8;
    cfg.recording.autoThresholdDb = -30;
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    const auto back = loadConfigFile(dir.path / "c.ini");
    CHECK(back.config.recording.autoPauseSeconds == 8);
    CHECK(back.config.recording.autoThresholdDb == -30);
}

TEST_CASE("T-UI-38: space unit between table rows", "[config][T-UI-38]")
{
    CHECK(parseConfig(defaultConfigText()).config.spaceUnit == kDefaultSpaceUnit);
    const auto r = parseConfig("[ui]\nspace_unit = 10\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.spaceUnit == 10);
    const auto bad = parseConfig("[ui]\nspace_unit = 40\n");
    CHECK(bad.warnings.size() == 1);
    CHECK(bad.config.spaceUnit == kDefaultSpaceUnit);
    TempDir dir;
    AppConfig cfg;
    cfg.spaceUnit = 0;
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    CHECK(loadConfigFile(dir.path / "c.ini").config.spaceUnit == 0);
}

TEST_CASE("T-UI-18: tab order and the last tab in the config", "[config][T-UI-18]")
{
    // Default: Connections, Recording, Timeline, Audio setup, Terms; Connections at start.
    const auto def = parseConfig(defaultConfigText());
    CHECK(def.warnings.empty());
    CHECK(def.config.tabs.order == std::vector<std::string>{"connections", "recording", "timeline", "audio", "terms"});
    CHECK(def.config.tabs.last == "connections");
    // A config from before P18 (no [tabs]): the defaults.
    CHECK(parseConfig("[ui]\nfont_size = 16\n").config.tabs.order == defaultTabOrder());

    // The user's order; case and spaces do not matter; a missing tab is added at the end.
    const auto r = parseConfig("[tabs]\norder = Audio,  timeline\nlast = timeline\n");
    CHECK(r.warnings.empty());
    // An order from before 1.2.0 (no Connections): Connections first, shown once (1.2.1).
    CHECK(r.config.tabs.order == std::vector<std::string>{"connections", "audio", "timeline", "recording", "terms"});
    CHECK(r.config.tabs.last == "connections");
    // A 1.2.0 config: Connections before Terms, no marker: moved first, shown once.
    const auto v120 = parseConfig("[tabs]\norder = recording, timeline, audio, connections, terms\nlast = timeline\n");
    CHECK(v120.config.tabs.order == std::vector<std::string>{"connections", "recording", "timeline", "audio", "terms"});
    CHECK(v120.config.tabs.last == "connections");
    CHECK(v120.connectionsMovedFirst);
    // With the marker (written by 1.2.1 on), the order and `last` are kept as written.
    const auto now = parseConfig("[tabs]\norder = timeline, connections\nlast = timeline\nconnections_first = done\n");
    CHECK(now.config.tabs.order == std::vector<std::string>{"timeline", "connections", "recording", "audio", "terms"});
    CHECK(now.config.tabs.last == "timeline");
    CHECK_FALSE(now.connectionsMovedFirst);
    {
        // Only once: saved, the order has Connections, so `last` is kept from then on.
        TempDir once;
        AppConfig c = r.config;
        REQUIRE(saveConfigFile(once.path / "c.ini", c).empty());
        c.tabs.last = "timeline";
        REQUIRE(saveConfigFile(once.path / "c.ini", c).empty());
        const auto again = loadConfigFile(once.path / "c.ini");
        CHECK(again.config.tabs.order.front() == "connections");
        CHECK(again.config.tabs.last == "timeline");
    }

    // Unknown and repeated names: left out, with a warning for the unknown ones.
    const auto bad = parseConfig("[tabs]\norder = timeline, mixer, timeline, recording\nlast = mixer\n");
    CHECK(bad.warnings.size() == 2);
    CHECK(bad.config.tabs.order == std::vector<std::string>{"connections", "timeline", "recording", "audio", "terms"});
    CHECK(bad.config.tabs.last == "connections");
    CHECK(normalizeTabOrder({}) == defaultTabOrder());

    // Crosscheck #13, U6: an empty order and one of only unknown names give the
    // default order (the latter with a warning); case and spaces in `last` and in
    // the section and key names do not matter.
    const auto empty = parseConfig("[tabs]\norder =\n");
    CHECK(empty.warnings.empty());
    CHECK(empty.config.tabs.order == defaultTabOrder());
    const auto unknown = parseConfig("[tabs]\norder = mixer, piano roll\n");
    CHECK(unknown.warnings.size() == 1);
    CHECK(unknown.config.tabs.order == defaultTabOrder());
    const auto cased = parseConfig("[Tabs]\nORDER = timeline\nLast =  Timeline  \n");
    CHECK(cased.warnings.empty());
    CHECK(cased.config.tabs.order == std::vector<std::string>{"connections", "timeline", "recording", "audio", "terms"});
    CHECK(cased.config.tabs.last == "connections");
    const auto casedNow = parseConfig("[Tabs]\nORDER = timeline, Connections\nLast =  Timeline  \nconnections_first = DONE\n");
    CHECK(casedNow.config.tabs.last == "timeline");
    // Repeats alone give no warning.
    CHECK(parseConfig("[tabs]\norder = audio, audio\n").warnings.empty());

    // Saved and read back; other settings kept.
    TempDir dir;
    AppConfig cfg;
    cfg.fontSize = 18;
    cfg.tabs.order = {"timeline", "terms", "audio", "recording"};
    cfg.tabs.last = "audio";
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    const auto back = loadConfigFile(dir.path / "c.ini");
    CHECK(back.warnings.empty());
    // Terms is pinned at the right end since P30 (T-UI-33).
    CHECK(back.config.tabs.order == std::vector<std::string>{"timeline", "audio", "recording", "connections", "terms"});
    CHECK(back.config.tabs.last == "audio");
    CHECK(back.config.fontSize == 18.0f);
    // Saved again with another order: the values are replaced, not added (U6).
    cfg.tabs.order = {"recording", "audio", "timeline", "connections", "terms"};
    cfg.tabs.last = "timeline";
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    const auto again = loadConfigFile(dir.path / "c.ini");
    CHECK(again.warnings.empty());
    CHECK(again.config.tabs.order == cfg.tabs.order);
    CHECK(again.config.tabs.last == "timeline");
    {
        std::ifstream in(dir.path / "c.ini");
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        std::size_t count = 0;
        for (std::size_t at = text.find("\norder"); at != std::string::npos; at = text.find("\norder", at + 1)) ++count;
        CHECK(count == 1);
    }
    // An existing config without [tabs] gets the section when saved.
    {
        std::ofstream(dir.path / "old.ini") << "[ui]\nfont_size = 16\n";
    }
    REQUIRE(saveConfigFile(dir.path / "old.ini", cfg).empty());
    CHECK(loadConfigFile(dir.path / "old.ini").config.tabs.order == cfg.tabs.order);
}

TEST_CASE("T-UI-29: what was going on, kept in the config ([state])", "[config][T-UI-29]")
{
    // Defaults: nothing to restore.
    const auto empty = parseConfig("");
    CHECK(empty.config.state == SessionState{});

    const auto r = parseConfig("[state]\n"
                               "project = \"D:\\\\Music\\\\Jam\"\n"
                               "auto_record = on\n"
                               "position = 12.5\n"
                               "editors = 3:120:-80, 4, 3, x:1:2, 5:1\n"
                               "windows = Log, recording_settings, log, nope\n");
    const SessionState& s = r.config.state;
    CHECK(s.project == "D:\\Music\\Jam");
    CHECK(s.autoRecord);
    CHECK(s.position == 12.5);
    REQUIRE(s.editors.size() == 2);  // 3 once; x:1:2 and 5:1 malformed
    CHECK(s.editors[0] == EditorPlace{3, true, 120, -80});
    CHECK(s.editors[1] == EditorPlace{4, false, 0, 0});
    CHECK(s.windows == std::vector<std::string>{"log", "recording_settings"});
    CHECK(r.warnings.size() == 3);  // x:1:2, 5:1, nope

    const auto bad = parseConfig("[state]\nauto_record = maybe\nposition = -3\n");
    CHECK_FALSE(bad.config.state.autoRecord);
    CHECK(bad.config.state.position == 0.0);
    CHECK(bad.warnings.size() == 2);

    // Saved and read back; the rest of the file is kept.
    TempDir dir;
    const auto file = dir.path / "config.ini";
    {
        std::ofstream out(file);
        out << "; my notes\n[state]\nauto_record = false\n";
    }
    AppConfig cfg;
    cfg.state = s;
    cfg.state.position = 1.25;
    REQUIRE(saveConfigFile(file, cfg).empty());
    const auto back = loadConfigFile(file);
    CHECK(back.warnings.empty());
    CHECK(back.config.state == cfg.state);
    std::ifstream in(file);
    std::stringstream text;
    text << in.rdbuf();
    CHECK(text.str().find("; my notes") != std::string::npos);
    CHECK(text.str().find("editors = 3:120:-80, 4") != std::string::npos);
    CHECK(text.str().find("windows = log, recording_settings") != std::string::npos);
    CHECK_FALSE(fs::exists(dir.path / "config.ini.tmp"));  // written beside it and renamed

    // The default text has the section, and reads back as the defaults.
    CHECK(defaultConfigText().find("[state]") != std::string::npos);
    const auto def = parseConfig(defaultConfigText());
    CHECK(def.warnings.empty());
    CHECK(def.config.state == SessionState{});
    for (const auto& id : stateWindowIds()) CHECK(isStateWindowId(id));
    CHECK_FALSE(isStateWindowId("terms"));
}

TEST_CASE("T-UI-29: [state] edge cases (crosscheck #21 CC7)", "[config][T-UI-29]")
{
    // At most 16 instrument windows; number forms strtol takes.
    std::string many = "[state]\neditors = ";
    for (int i = 1; i <= 20; ++i) many += std::to_string(i) + (i < 20 ? ", " : "\n");
    const auto m = parseConfig(many);
    CHECK(m.config.state.editors.size() == 16);
    CHECK(m.warnings.empty());
    const auto forms = parseConfig("[state]\neditors = +3, 4:+5:-6, 0, -2, 7:1, 8:1:2:3, 9:100001:0\n");
    REQUIRE(forms.config.state.editors.size() == 2);
    CHECK(forms.config.state.editors[0] == EditorPlace{3, false, 0, 0});
    CHECK(forms.config.state.editors[1] == EditorPlace{4, true, 5, -6});
    CHECK(forms.warnings.size() == 5);

    // Positions out of range or not numbers.
    for (const char* v : {"nan", "inf", "1e400", "10000001", "-0.5", "3s", ""}) {
        INFO(v);
        const auto r = parseConfig(std::string("[state]\nposition = ") + v + "\n");
        CHECK(r.config.state.position == 0.0);
        CHECK(r.warnings.size() == 1);
    }
    CHECK(parseConfig("[state]\nposition = 10000000\n").config.state.position == 1e7);

    // A second [state] section or key: the last value wins, no crash.
    const auto twice = parseConfig("[state]\nposition = 1\n[state]\nposition = 2\nwindows = log\nwindows = tabs\n");
    CHECK(twice.config.state.position == 2.0);
    CHECK(twice.config.state.windows == std::vector<std::string>{"tabs"});

    // A project folder with quotes, backslashes and bytes that are not UTF-8 reads back the same.
    TempDir dir;
    const auto file = dir.path / "config.ini";
    AppConfig cfg;
    cfg.state.project = std::string("C:\\Music\\\"Jam\" \\\\ caf\xE9");
    cfg.state.autoRecord = true;
    REQUIRE(saveConfigFile(file, cfg).empty());
    const auto back = loadConfigFile(file);
    CHECK(back.warnings.empty());
    CHECK(back.config.state.project == cfg.state.project);
}

TEST_CASE("T-UI-29: what comes back, decided apart from the GUI (CC2, CC6, CC7)", "[config][T-UI-29]")
{
    SessionState saved;
    saved.project = "A";
    saved.position = 12.0;
    saved.editors = {EditorPlace{3, true, 10, 20}};
    saved.windows = {"log", "tabs"};

    // Auto record switched in the same project: only that changes; again: nothing to save.
    SessionState st = saved;
    CHECK(switchAutoRecordState(st, "A", true));
    CHECK(st.autoRecord);
    CHECK(st.position == 12.0);
    CHECK(st.editors.size() == 1);
    CHECK_FALSE(switchAutoRecordState(st, "A", true));
    // In another project: its position and editors go, the own windows stay (CC2).
    st = saved;
    CHECK(switchAutoRecordState(st, "B", true));
    CHECK(st.project == "B");
    CHECK(st.autoRecord);
    CHECK(st.position == 0.0);
    CHECK(st.editors.empty());
    CHECK(st.windows == saved.windows);
    st = saved;
    CHECK(switchAutoRecordState(st, "B", false));  // off in another project still names that project
    CHECK(st.project == "B");

    // At a normal close.
    SessionNow now;
    now.project = "A";
    now.position = 2.5;
    now.editors = {EditorPlace{1, false, 0, 0}, EditorPlace{1, true, 5, 5}};
    now.windows = {"tabs", "nope", "log", "tabs"};
    SessionState closed = sessionStateAtClose(saved, now);
    CHECK(closed.project == "A");
    CHECK_FALSE(closed.autoRecord);
    CHECK(closed.position == 2.5);
    CHECK(closed.editors.size() == 1);  // a track once
    CHECK(closed.windows == std::vector<std::string>{"log", "tabs"});  // known ids, fixed order
    now.position.reset();  // no audio stream: the last real position of the same project (CC6)
    CHECK(sessionStateAtClose(saved, now).position == 12.0);
    now.project = "B";
    CHECK(sessionStateAtClose(saved, now).position == 0.0);
    // Auto record that could not start again stays on, but only for the same project.
    now.autoRestoreFailed = true;
    SessionState wasOn = saved;
    wasOn.autoRecord = true;
    CHECK_FALSE(sessionStateAtClose(wasOn, now).autoRecord);
    now.project = "A";
    CHECK(sessionStateAtClose(wasOn, now).autoRecord);
    now.autoRestoreFailed = false;
    now.autoMode = true;
    now.project = "B";
    CHECK(sessionStateAtClose(saved, now).autoRecord);

    // At start.
    wasOn.position = 12.0;
    RestorePlan plan = planRestore(wasOn, "A", true);
    CHECK(plan.windows == saved.windows);
    CHECK(plan.position == 12.0);
    CHECK(plan.editors.size() == 1);
    CHECK(plan.autoRecord);
    CHECK(plan.notRestored.empty());
    plan = planRestore(wasOn, "A", false);  // no stream: no position, said why
    CHECK_FALSE(plan.position);
    CHECK(plan.autoRecord);
    CHECK(plan.notRestored == "Not restored: the song position (no audio stream)");
    plan = planRestore(wasOn, "B", true);  // another project: only the own windows
    CHECK(plan.windows == saved.windows);
    CHECK_FALSE(plan.position);
    CHECK(plan.editors.empty());
    CHECK_FALSE(plan.autoRecord);
    CHECK(plan.notRestored.find("of another project (A)") != std::string::npos);
    plan = planRestore(SessionState{}, "B", true);  // nothing saved: nothing to say
    CHECK(plan.notRestored.empty());
}

#if !defined(_WIN32)
TEST_CASE("T-UI-29: a symlinked config stays a link, its permissions kept (CC4)", "[config][T-UI-29]")
{
    TempDir dir;
    fs::create_directories(dir.path / "dotfiles");
    const auto target = dir.path / "dotfiles" / "mini-daw.ini";
    {
        std::ofstream out(target);
        out << "[state]\n";
    }
    fs::permissions(target, fs::perms::owner_read | fs::perms::owner_write);
    const auto link = dir.path / "config.ini";
    fs::create_symlink(fs::path("dotfiles") / "mini-daw.ini", link);  // relative, as dotfile tools make them
    AppConfig cfg;
    cfg.state.position = 4.0;
    REQUIRE(saveConfigFile(link, cfg).empty());
    CHECK(fs::is_symlink(fs::symlink_status(link)));
    CHECK(loadConfigFile(target).config.state.position == 4.0);
    CHECK((fs::status(target).permissions() & fs::perms::all) == (fs::perms::owner_read | fs::perms::owner_write));
    CHECK_FALSE(fs::exists(dir.path / "dotfiles" / "mini-daw.ini.tmp"));
    // A plain file keeps its permissions too.
    std::string err;
    fs::permissions(target, fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read);
    REQUIRE(writeFileReplacing(target, "x", err, false));
    CHECK((fs::status(target).permissions() & fs::perms::all) ==
          (fs::perms::owner_read | fs::perms::owner_write | fs::perms::group_read));
}
#endif

TEST_CASE("T-UI-36: area colours are read and written back", "[config][T-UI-36]")
{
    const auto r = minidaw::parseConfig("[theme]\ntransport = \"#FFF4D6\"\nterms = E3F5E1\naudio = default\ntab_headers = false\n");
    CHECK(r.warnings.empty());
    REQUIRE(r.config.theme.colour("transport") != nullptr);
    CHECK(minidaw::toHex(*r.config.theme.colour("transport")) == "#FFF4D6");
    REQUIRE(r.config.theme.colour("terms") != nullptr);
    CHECK(r.config.theme.colour("audio") == nullptr);
    CHECK_FALSE(r.config.theme.tabHeaders);
    const auto bad = minidaw::parseConfig("[theme]\ntimeline = #FFF4D6\nrecording = blue\n");
    CHECK(bad.warnings.size() == 2);  // the unquoted # is a comment: empty, and "blue" is no colour
}

TEST_CASE("T-PLAY-23: the Timeline zoom is kept from one run to the next", "[config][T-PLAY-23]")
{
    CHECK(parseConfig(defaultConfigText()).config.timeline.zoom == kDefaultTimelineZoom);
    CHECK(parseConfig("").config.timeline.zoom == kDefaultTimelineZoom);  // an older config: the default
    const auto r = parseConfig("[timeline]\nzoom = 12.5\n");
    CHECK(r.warnings.empty());
    CHECK(r.config.timeline.zoom == 12.5f);
    CHECK(parseConfig("[timeline]\nzoom = 0.5\n").config.timeline.zoom == 0.5f);
    CHECK(parseConfig("[timeline]\nzoom = 100\n").config.timeline.zoom == 100.0f);
    for (const char* bad : {"0.4", "100.1", "-3", "abc", "", "1.2.3", "1e2", ".", "4,5"}) {
        INFO(bad);
        const auto b = parseConfig(std::string("[timeline]\nzoom = ") + bad + "\n");
        CHECK(b.warnings.size() == 1);
        CHECK(b.config.timeline.zoom == kDefaultTimelineZoom);
    }
    // Saved with one decimal, read back.
    TempDir dir;
    AppConfig cfg;
    cfg.timeline.zoom = 23.46f;
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    CHECK(loadConfigFile(dir.path / "c.ini").config.timeline.zoom == 23.5f);  // one decimal in the file
    cfg.timeline.zoom = 0.5f;
    REQUIRE(saveConfigFile(dir.path / "c.ini", cfg).empty());
    const auto back = loadConfigFile(dir.path / "c.ini");
    CHECK(back.warnings.empty());
    CHECK(back.config.timeline.zoom == 0.5f);
}
