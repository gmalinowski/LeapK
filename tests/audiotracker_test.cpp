// SPDX-FileCopyrightText: 2026 Grzegorz Malinowski
// SPDX-License-Identifier: GPL-3.0-or-later

#include "audiotracker.h"
#include "audiovisualizer.h"
#include <cassert>
#include <iostream>

static void testPactlParsing()
{
    const QString samplePactl = QStringLiteral(
        "Sink Input #1080\n"
        "\tDriver: PipeWire\n"
        "\tCorked: no\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"38327\"\n"
        "\t\tapplication.name = \"speech-dispatcher-generic\"\n"
        "\n"
        "Sink Input #3604\n"
        "\tDriver: PipeWire\n"
        "\tCorked: yes\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"12562\"\n"
        "\t\tapplication.name = \"Firefox\"\n"
        "\n"
        "Sink Input #5000\n"
        "\tDriver: PipeWire\n"
        "\tCorked: no\n"
        "\tMute: yes\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"9999\"\n"
        "\t\tapplication.name = \"MutedPlayer\"\n"
        "\n"
        "Sink Input #6000\n"
        "\tDriver: PipeWire\n"
        "\tCorked: no\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"4455\"\n"
        "\t\tapplication.name = \"Spotify\"\n"
    );

    const QSet<pid_t> pids = OutlineAudio::parsePactlSinkInputs(samplePactl);
    assert(pids.size() == 2);
    assert(pids.contains(38327)); // Uncorked & unmuted
    assert(pids.contains(4455));  // Uncorked & unmuted
    assert(!pids.contains(12562)); // Corked
    assert(!pids.contains(9999));  // Muted
}

static void testPidMatching()
{
    QSet<pid_t> playingPids;
    playingPids.insert(12345);
    playingPids.insert(67890);

    // Direct match
    assert(OutlineAudio::isWindowPidPlaying(12345, playingPids));
    assert(OutlineAudio::isWindowPidPlaying(67890, playingPids));
    assert(!OutlineAudio::isWindowPidPlaying(99999, playingPids));
    assert(!OutlineAudio::isWindowPidPlaying(0, playingPids));
    assert(!OutlineAudio::isWindowPidPlaying(-1, playingPids));
}

static void testAudioTrackerMock()
{
    OutlineAudio::AudioTracker tracker;
    assert(!tracker.hasPlayingAudio());

    QSet<pid_t> mock;
    mock.insert(5555);
    tracker.setMockPids(mock);

    assert(tracker.hasPlayingAudio());
    assert(tracker.isWindowPlaying(5555));
    assert(!tracker.isWindowPlaying(6666));
}

static void testDetailedPactlParsing()
{
    const QString sample = QStringLiteral(
        "Sink Input #123\n"
        "\tCorked: no\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"12562\"\n"
        "\t\tapplication.name = \"Firefox\"\n"
        "\t\tmedia.name = \"C Programming Full Course for free ⚙️ - YouTube\"\n"
    );

    const auto streams = OutlineAudio::parsePactlSinkInputsDetailed(sample);
    assert(streams.size() == 1);
    assert(streams[0].pid == 12562);
    assert(streams[0].appName == QStringLiteral("Firefox"));
    assert(streams[0].title == QStringLiteral("C Programming Full Course for free ⚙️ - YouTube"));
}

static void testMediaTitleMatching()
{
    const QString mediaTitle = QStringLiteral("C Programming Full Course for free ⚙️ - YouTube");
    const QString winFirefox1 = QStringLiteral("C Programming Full Course for free ⚙️ - YouTube — Mozilla Firefox");
    const QString winFirefox2 = QStringLiteral("GitHub - kde/kwin: An easy to use, but flexible window manager — Mozilla Firefox");
    const QString winChromium = QStringLiteral("C Programming Full Course for free ⚙️ - YouTube - Chromium");

    assert(OutlineAudio::mediaTitleMatchesCaption(mediaTitle, winFirefox1));
    assert(OutlineAudio::mediaTitleMatchesCaption(mediaTitle, winChromium));
    assert(!OutlineAudio::mediaTitleMatchesCaption(mediaTitle, winFirefox2));

    // Test MPRIS title without YouTube suffix matching YouTube window title
    const QString mprisTitle = QStringLiteral("C Programming Full Course for free ⚙️");
    assert(OutlineAudio::mediaTitleMatchesCaption(mprisTitle, winFirefox1));
    assert(!OutlineAudio::mediaTitleMatchesCaption(mprisTitle, winFirefox2));
}

static void testMultiWindowDisambiguation()
{
    OutlineAudio::AudioTracker tracker;

    // Both windows share the same PID 12562 (standard Firefox multi-window behavior)
    const pid_t firefoxPid = 12562;
    const QString winPlaying = QStringLiteral("C Programming Full Course for free ⚙️ - YouTube — Mozilla Firefox");
    const QString winSilent = QStringLiteral("KWin Scripting Tutorial — Mozilla Firefox");

    QList<QPair<pid_t, QString>> knownWindows = {
        {firefoxPid, winPlaying},
        {firefoxPid, winSilent}
    };

    QList<OutlineAudio::AudioStream> streams = {
        {firefoxPid, QStringLiteral("C Programming Full Course for free ⚙️ - YouTube"), QStringLiteral("Firefox"), QStringLiteral("firefox"), QString()}
    };

    tracker.setMockStreams(streams, knownWindows);

    // The window playing audio MUST return true
    assert(tracker.isWindowPlaying(firefoxPid, winPlaying));

    // The other window of the same PID MUST return false!
    assert(!tracker.isWindowPlaying(firefoxPid, winSilent));

    // Fallback: If caption is empty or unknown window, behavior remains safe
    assert(tracker.isWindowPlaying(firefoxPid, QString()));

    // Fallback: If audio stream title is generic ("playback"), both windows return true
    QList<OutlineAudio::AudioStream> genericStreams = {
        {firefoxPid, QStringLiteral("playback"), QStringLiteral("Firefox"), QStringLiteral("firefox"), QString()}
    };
    tracker.setMockStreams(genericStreams, knownWindows);
    assert(tracker.isWindowPlaying(firefoxPid, winPlaying));
    assert(tracker.isWindowPlaying(firefoxPid, winSilent));
}

static void testAudioShaderTargetingRules()
{
    // Mode: "always", "active", "inactive"
    auto shouldApplyFrameShader = [](const QString &mode, bool isFocus, bool isPlayingAudio, bool ruleEnabled, const QString &shaderId) -> bool {
        if (!ruleEnabled || shaderId.isEmpty() || !isPlayingAudio) {
            return false;
        }
        if (mode == QLatin1String("active")) {
            return isFocus;
        }
        if (mode == QLatin1String("inactive")) {
            return !isFocus;
        }
        return true; // "always"
    };

    const QString shaderId = QStringLiteral("neon_glow");

    // Case 1: mode = "always"
    assert(shouldApplyFrameShader(QStringLiteral("always"), true, true, true, shaderId) == true);
    assert(shouldApplyFrameShader(QStringLiteral("always"), false, true, true, shaderId) == true);
    assert(shouldApplyFrameShader(QStringLiteral("always"), true, false, true, shaderId) == false);

    // Case 2: mode = "active"
    assert(shouldApplyFrameShader(QStringLiteral("active"), true, true, true, shaderId) == true);
    assert(shouldApplyFrameShader(QStringLiteral("active"), false, true, true, shaderId) == false);

    // Case 3: mode = "inactive"
    assert(shouldApplyFrameShader(QStringLiteral("inactive"), true, true, true, shaderId) == false);
    assert(shouldApplyFrameShader(QStringLiteral("inactive"), false, true, true, shaderId) == true);

    // Case 4: Rule disabled or shader empty
    assert(shouldApplyFrameShader(QStringLiteral("inactive"), false, true, false, shaderId) == false);
    assert(shouldApplyFrameShader(QStringLiteral("always"), true, true, true, QString()) == false);
}

static void testPipeWireDumpParsing()
{
    const QByteArray sampleJson = R"([
      {
        "id": 85,
        "type": "PipeWire:Interface:Node",
        "info": {
          "state": "idle",
          "props": {
            "media.class": "Stream/Output/Audio",
            "application.process.id": 38327,
            "application.name": "speech-dispatcher-generic",
            "media.name": "playback"
          }
        }
      },
      {
        "id": 100,
        "type": "PipeWire:Interface:Node",
        "info": {
          "state": "running",
          "props": {
            "media.class": "Stream/Output/Audio",
            "application.process.id": 4455,
            "application.name": "Spotify",
            "media.name": "Song Title"
          }
        }
      },
      {
        "id": 105,
        "type": "PipeWire:Interface:Node",
        "info": {
          "state": "suspended",
          "props": {
            "media.class": "Stream/Output/Audio",
            "application.process.id": 12562,
            "application.name": "Firefox",
            "media.name": "Video"
          }
        }
      },
      {
        "id": 110,
        "type": "PipeWire:Interface:Node",
        "info": {
          "state": "running",
          "props": {
            "media.class": "Audio/Sink",
            "application.process.id": 9999,
            "application.name": "HardwareSink"
          }
        }
      },
      {
        "id": 115,
        "type": "PipeWire:Interface:Node",
        "info": {
          "state": "running",
          "props": {
            "media.class": "Stream/Output/Audio",
            "application.process.id": 8888,
            "application.name": "LeapK",
            "media.name": "Feedback"
          }
        }
      }
    ])";

    // When selfPid = 8888, only Spotify (4455) is running and not self
    const auto streams = OutlineAudio::parsePipeWireDumpStreams(sampleJson, 8888);
    assert(streams.size() == 1);
    assert(streams[0].pid == 4455);
    assert(streams[0].appName == QStringLiteral("Spotify"));
    assert(streams[0].title == QStringLiteral("Song Title"));

    // Verify selfPid filtering in pactl too
    const QString samplePactl = QStringLiteral(
        "Sink Input #1\n"
        "\tCorked: no\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"8888\"\n"
        "\t\tapplication.name = \"LeapK\"\n"
        "\n"
        "Sink Input #2\n"
        "\tCorked: no\n"
        "\tMute: no\n"
        "\tProperties:\n"
        "\t\tapplication.process.id = \"4455\"\n"
        "\t\tapplication.name = \"Spotify\"\n"
    );
    const QSet<pid_t> pactlPids = OutlineAudio::parsePactlSinkInputs(samplePactl, 8888);
    assert(pactlPids.size() == 1);
    assert(pactlPids.contains(4455));
    assert(!pactlPids.contains(8888));
}

static void testAppNamesOrIdsMatching()
{
    using namespace OutlineAudio;

    // Deezer matching variations
    assert(appNamesOrIdsMatch(QStringLiteral("deezer-desktop"), QStringLiteral("dev.aunetx.deezer")));
    assert(appNamesOrIdsMatch(QStringLiteral("Deezer"), QStringLiteral("dev.aunetx.deezer")));
    assert(appNamesOrIdsMatch(QStringLiteral("dev.aunetx.deezer"), QStringLiteral("dev.aunetx.deezer")));
    assert(appNamesOrIdsMatch(QStringLiteral("deezer"), QStringLiteral("deezer")));

    // Spotify matching variations
    assert(appNamesOrIdsMatch(QStringLiteral("spotify-client"), QStringLiteral("com.spotify.Client")));
    assert(appNamesOrIdsMatch(QStringLiteral("Spotify"), QStringLiteral("spotify")));

    // VLC matching variations
    assert(appNamesOrIdsMatch(QStringLiteral("vlc"), QStringLiteral("org.videolan.VLC")));

    // Negative tests
    assert(!appNamesOrIdsMatch(QStringLiteral("dolphin"), QStringLiteral("dev.aunetx.deezer")));
    assert(!appNamesOrIdsMatch(QStringLiteral("konsole"), QStringLiteral("firefox")));
}

static void testFlatpakAndCgroupMatching()
{
    using namespace OutlineAudio;

    AudioTracker tracker;

    // Flatpak window: Host PID 401611, caption has Deezer & track title, windowClass is dev.aunetx.deezer
    const pid_t deezerWinPid = 401611;
    const QString deezerCaption = QStringLiteral("Till I Collapse - Eminem, Nate Dogg - Deezer");
    const QString deezerClass = QStringLiteral("dev.aunetx.deezer");

    const pid_t dolphinPid = 100200;
    const QString dolphinCaption = QStringLiteral("Downloads - Dolphin");
    const QString dolphinClass = QStringLiteral("org.kde.dolphin");

    QList<WindowInfo> knownWindows = {
        WindowInfo(deezerWinPid, deezerCaption, deezerClass),
        WindowInfo(dolphinPid, dolphinCaption, dolphinClass)
    };

    // Case 1: MPRIS stream where servicePid is xdg-dbus-proxy (401550 != 401611)
    // but appId is "deezer-desktop", appName is "Deezer", title is "Till I Collapse"
    QList<AudioStream> mprisStreams = {
        {401550, QStringLiteral("Till I Collapse"), QStringLiteral("Deezer"), QStringLiteral("deezer-desktop"), QStringLiteral("app-flatpak-dev.aunetx.deezer-1565785742.scope")}
    };

    tracker.setMockStreams(mprisStreams, knownWindows);

    // Audio must be detected globally
    assert(tracker.hasPlayingAudio());

    // Host Deezer window must be detected as playing audio!
    assert(tracker.isWindowPlaying(deezerWinPid, deezerCaption, deezerClass));
    assert(tracker.isWindowPlaying(deezerWinPid, deezerCaption)); // fallback lookup in knownWindows

    // Dolphin must NOT be detected as playing audio
    assert(!tracker.isWindowPlaying(dolphinPid, dolphinCaption, dolphinClass));

    // Case 2: PipeWire stream from Flatpak where sandboxed PID is 227 (host PID 401611)
    // and portal appId is "dev.aunetx.deezer", media.name is "Playback"
    QList<AudioStream> pwStreams = {
        {227, QStringLiteral("Playback"), QStringLiteral("Deezer"), QStringLiteral("dev.aunetx.deezer"), QStringLiteral("app-flatpak-dev.aunetx.deezer-1565785742.scope")}
    };

    tracker.setMockStreams(pwStreams, knownWindows);
    assert(tracker.hasPlayingAudio());
    assert(tracker.isWindowPlaying(deezerWinPid, deezerCaption, deezerClass));
    assert(!tracker.isWindowPlaying(dolphinPid, dolphinCaption, dolphinClass));
}

static void testAudioDspAndVisualizer()
{
    using namespace OutlineAudioVisualizer;

    AudioDspEngine dsp(48000.0f);
    AudioVisualizerData data;

    // 1. Silence test
    constexpr int CHUNK_SIZE = 512;
    int16_t silentBuffer[CHUNK_SIZE] = {0};
    dsp.processChunk(silentBuffer, CHUNK_SIZE, data);
    assert(data.isSilent == true);
    assert(data.rms < 0.005f);
    assert(data.peak < 0.005f);
    assert(data.beatPulse == 0.0f);
    for (float s : data.waveform) {
        assert(std::abs(s) < 0.0001f);
    }

    // 2. Pure Bass Tone test (80 Hz kick/sub-bass at 48000 Hz sample rate)
    dsp.reset();
    int16_t bassBuffer[CHUNK_SIZE];
    for (int i = 0; i < CHUNK_SIZE; ++i) {
        bassBuffer[i] = static_cast<int16_t>(25000.0 * std::sin(2.0 * 3.141592653589793 * 80.0 * i / 48000.0));
    }
    dsp.processChunk(bassBuffer, CHUNK_SIZE, data, 1.0);
    assert(data.isSilent == false);
    assert(data.rms > 0.1f);
    assert(data.peak > 0.5f);
    assert(data.bass > data.highs);
    assert(data.beatPulse > 0.0f); // Transient bass beat detected
    assert(data.spectrumBars[0] > data.spectrumBars[15]);

    // 3. Pure Treble Tone test (8000 Hz high frequency at 48000 Hz sample rate)
    dsp.reset();
    data = AudioVisualizerData();
    int16_t trebleBuffer[CHUNK_SIZE];
    for (int i = 0; i < CHUNK_SIZE; ++i) {
        trebleBuffer[i] = static_cast<int16_t>(25000.0 * std::sin(2.0 * 3.141592653589793 * 8000.0 * i / 48000.0));
    }
    dsp.processChunk(trebleBuffer, CHUNK_SIZE, data, 1.0);
    assert(data.isSilent == false);
    assert(data.highs > data.bass);
    assert(data.spectrumBars[11] > data.spectrumBars[0]);
}

static void testAudioTrackerSnapshotAndCache()
{
    OutlineAudio::AudioTracker tracker;

    OutlineAudio::AudioTracker::Snapshot snap;
    snap.knownWindows = {
        OutlineAudio::WindowInfo(4242, QStringLiteral("Lo-Fi Beats — Mozilla Firefox"), QStringLiteral("firefox")),
        OutlineAudio::WindowInfo(4243, QStringLiteral("Terminal"), QStringLiteral("konsole"))
    };
    snap.activeStreams = {
        {4242, QStringLiteral("Lo-Fi Beats"), QStringLiteral("Firefox"), QStringLiteral("firefox"), QString()}
    };
    snap.playingPids.insert(4242);
    for (const auto &kw : snap.knownWindows) {
        const bool playing = OutlineAudio::AudioTracker::evaluateWindowPlaying(
            kw.pid, kw.caption, kw.windowClass, snap.activeStreams, snap.knownWindows);
        snap.playingCache.insert(
            OutlineAudio::AudioTracker::makeWindowLookupKey(kw.pid, kw.caption, kw.windowClass), playing);
    }

    tracker.applySnapshot(snap);
    assert(tracker.hasAnyAudio() == true);
    assert(tracker.isWindowPlaying(4242, QStringLiteral("Lo-Fi Beats — Mozilla Firefox"), QStringLiteral("firefox")) == true);
    assert(tracker.isWindowPlaying(4243, QStringLiteral("Terminal"), QStringLiteral("konsole")) == false);

    // Cache updates cleanly when a subsequent silent snapshot is applied.
    OutlineAudio::AudioTracker::Snapshot silentSnap;
    silentSnap.knownWindows = snap.knownWindows;
    for (const auto &kw : silentSnap.knownWindows) {
        silentSnap.playingCache.insert(
            OutlineAudio::AudioTracker::makeWindowLookupKey(kw.pid, kw.caption, kw.windowClass), false);
    }
    tracker.applySnapshot(silentSnap);
    assert(tracker.hasAnyAudio() == false);
    assert(tracker.isWindowPlaying(4242, QStringLiteral("Lo-Fi Beats — Mozilla Firefox"), QStringLiteral("firefox")) == false);
}

int main(int argc, char *argv[])
{
    Q_UNUSED(argc);
    Q_UNUSED(argv);

    testPactlParsing();
    testPipeWireDumpParsing();
    testPidMatching();
    testAudioTrackerMock();
    testDetailedPactlParsing();
    testMediaTitleMatching();
    testMultiWindowDisambiguation();
    testAudioShaderTargetingRules();
    testAppNamesOrIdsMatching();
    testFlatpakAndCgroupMatching();
    testAudioDspAndVisualizer();
    testAudioTrackerSnapshotAndCache();

    std::cout << "All audiotracker tests passed successfully." << std::endl;
    return 0;
}
