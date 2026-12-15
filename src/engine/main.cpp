// main.cpp — the Clarevoyance executable: window, GL context, main loop.
//
// Two things can run in it:
//
//   - a data-driven SCENE (CV_SCENE=path): the game layer loads the JSON, the
//     fixed-tick sim advances it, and this file feeds it input and forwards the
//     resulting Diffs to the renderer. Scenes with a "cameraRig" get the follow
//     camera (top-down / dungeon views); scenes with "terrain" get their ground
//     streamed in around the hero.
//   - the STRESS TEST (no CV_SCENE): a dense grid of animated penguins under an
//     orbiting camera, uploaded once and never touched again.
//
// Config comes from env vars on desktop and URL query params on the web:
//   CV_SCENE=path      — scene file to run
//   CV_VIEW=topdown|dungeon — override the scene's starting camera-rig view
//   CV_TEST_FRAMES=N   — render N frames then exit 0
//   CV_FIXED_TIME=T    — use constant t=T every frame (deterministic)
//   CV_SCREENSHOT=1    — dump framebuffer as base64 PNG on final test frame
//   CV_PLAYTEST=file   — desktop only: no window on screen; play the scene by
//                        the commands in `file` (see scripts/play.sh), then
//                        write screenshots and a text report to CV_PLAYTEST_OUT
//   CV_MUTE=1          — no sound
//
// Keys handled here: ESC = quit, C = stress-test camera toggle. Everything
// else goes to the scene's own key bindings.
#include <SDL.h>
#include <algorithm>
#include <functional>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
#include <vector>

#if !defined(__EMSCRIPTEN__)
#include <sys/stat.h>
#if defined(_WIN32)
#include <direct.h>
#endif
#endif

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

#include "audio.h"
#include "camera_rig.h"
#include "renderer.h"
#include "screenshot.h"
#include "sdl_input.h"
#include "speech.h"
#include "scene.h"
#include "events.h"
#include "input.h"
#include "sim.h"
#include "sprites.h"
#include "game.h"
#include "mochi.h"
#include "mochi_brain.h"
#include "game_internal.h"
#include "game_state.h"
#include "terrain.h"
#include "third_party/stb_image_write.h"

#include <fstream>
#include <sstream>

using namespace cv;

// --- Sprite sheet -----------------------------------------------------------
// penguin.png: 4096×256, 16 cols × 1 row of 256×256 cells.
//   Walk(0-4)  Chat(4-5)  Surprised(6)  Confused(7)  Angry(8)
static const char* SHEET_PATH = "art/penguin.png";
static const int   SHEET_COLS = 16;
static const int   SHEET_ROWS = 1;
static const float ANIM_FPS   = 10.0f;

// --- Stress-test grid -------------------------------------------------------
// The grid always spans GRID_EXTENT × GRID_EXTENT world units so the camera
// view stays constant. Increasing GRID_W/H packs more penguins into the same
// area — density increases visibly as the count goes up.
static const int   GRID_W      = 30;
static const int   GRID_H      = 30;
static const float GRID_EXTENT = 20.0f;
static const float GRID_STEP   = GRID_EXTENT / GRID_W;

// Translucent "ghost" penguins hovering over the grid — exercises the
// translucent render pass (depth test on, depth write off; see renderer.cpp).
static const int   NGHOSTS          = 3;
// ZODIAC playtests with the Tryll bridge: the animal is asked for a move this often (sim ticks).
static const uint64_t ANIMAL_ASK_TICKS = 150;
static const float GHOST_TINT_ALPHA = 0.4f;
static const float GHOST_SCALE      = GRID_EXTENT * 0.15f;

static const int WINDOW_W = 1280;
static const int WINDOW_H = 720;

// Accumulator cap: after a pause/breakpoint/background tab, never try to catch
// up more than this much sim time in one frame (avoids the spiral of death).
static const double MAX_ACCUM = 0.25;

// Follow camera: when a wall stops hiding the hero the camera drifts back out
// to its full distance at this rate (per second, exponential). Moving IN is
// instant — the hero must never be hidden, even for a frame.
static const float CAM_RELAX_RATE = 5.0f;

// Five animation flavours to cycle through so the grid looks varied.
static const struct { int first; int count; } ANIMS[] = {
    {0, 5},  // Walk
    {4, 2},  // Chat
    {6, 1},  // Surprised
    {7, 1},  // Confused
    {8, 1},  // Angry
};
static const int NANIM = 5;

static std::vector<Camera> buildCameras(float angle) {
    // Camera always fits the full GRID_EXTENT × GRID_EXTENT area in view.
    const float R  = GRID_EXTENT * 0.75f;
    const float H  = GRID_EXTENT * 0.65f;
    Vec3 center = {GRID_EXTENT * 0.5f, 0.0f, GRID_EXTENT * 0.5f};
    Vec3 eye    = {
        center.x + std::sin(angle) * R,
        H,
        center.z + std::cos(angle) * R
    };

    Camera persp;
    persp.projection = Projection::Perspective;
    persp.position   = eye;
    persp.target     = center;

    Camera ortho;
    ortho.projection      = Projection::Orthographic;
    ortho.position        = eye;
    ortho.target          = center;
    ortho.orthoHalfHeight = GRID_EXTENT * 0.6f;

    return {persp, ortho};
}

// --- Loop context (shared between desktop while-loop and WASM callback) -----
struct LoopContext {
    SDL_Window* window;
    Renderer*   renderer;
    Uint64      startTicks;
    Uint64      fpsWindowStart;
    int         frameCount;
    int         activeCam;
    int         total;
    bool        running;
    // test mode
    int         testFrames;    // 0 = run forever
    float       fixedTime;     // <0 = use wall clock
    bool        doScreenshot;
    int         framesRendered;
    bool        testDone;      // one-shot guard: exit(0) queues more callbacks on WASM
    // scene mode (data-driven script layer); null in the stress-test demo.
    // The Scene is immutable after load (hot-reload replaces the whole object);
    // ALL runtime mutation lives in the copyable SimState.
    Scene*       scene;
    SimState*    sim;
    InputSource* inputSrc;   // pluggable input: bindings, replay, null (cutscenes)
    InputFrame  prevInput = {};  // last frame's key state (edge detection across frames)
    // fixed-timestep sim: wall time fills an accumulator; the sim advances in
    // whole SIM_DT ticks; rendering uses the continuous time clock.time()+accum
    SimClock    clock = {};
    double      accum = 0.0;
    Uint64      lastFrameTicks = 0;  // wall-clock ms at previous frame (SDL_GetTicks64)
    // Pending tick-stamped input command: down-state mirrors the latest frame;
    // pressed/released edges accumulate until a sim tick consumes them (so an
    // edge landing on a frame that runs zero ticks is not lost, and edges never
    // repeat across multiple ticks within one frame).
    InputFrame  pending = {};
    // hot-reload (desktop scene mode only): re-load the scene file when its
    // mtime changes, checked once per second
    std::string scenePath = {};
    time_t      sceneMtime     = 0;
    Uint64      lastReloadCheck = 0;
    // world view (scenes with terrain and/or a camera rig) — render-side only,
    // none of it feeds back into the sim
    TerrainStreamer streamer = {};
    Vec3        focus = {0, 0, 0};   // what the camera/terrain follow; kept if the entity vanishes
    float       camPull = 1.0f;      // smoothed camera distance fraction (see rigCamera)
    bool        camPullValid = false;
    float       camDrop = 0.0f;      // smoothed downward tilt while a dialogue is open
    int         viewOverride = -1;   // CV_VIEW: RIG_TOPDOWN / RIG_DUNGEON, or -1
    std::string sceneName = {};      // file name shown in the window title
    Audio*      audio = nullptr;     // null = silent
    // Mochi: the whisper box, the brain that understands it, what he says.
    // Presentation and I/O only — orders reach the sim through its order queue.
    std::unique_ptr<MochiBrain> brain;
    bool        whisperOpen = false;   // typing (time stands still)
    bool        animalPending = false; // ZODIAC: asked the model what the animal does
    Uint64      animalAsked = 0;
    bool        waiting = false;       // asked; waiting for the brain's order (still still)
    bool        swallowText = false;   // the T that opened the box is not part of the words
    std::string typed, asked;
    Uint64      waitStart = 0;
    std::string speech;                // what Mochi is saying
    std::string spell;                 // the spell he cast for it ("freeze (all)")
    Uint64      speechUntil = 0;       // 0 = still talking
    std::string status, shownStatus;
    uint64_t    uiFrame = 0;
    std::vector<std::string> mochiLog; // what was said and done (playtest transcript)
    // Playtest recording (a video of a session): sounds and music per tick.
    bool        recording = false;
    std::vector<std::pair<uint64_t, SoundCue>> recSounds;
    std::vector<std::pair<uint64_t, Mood>> recMoods;
    std::vector<std::pair<uint64_t, SpokenLine>> recVoices;   // the animals' spoken lines
};

// --- Mochi ---------------------------------------------------------------------------
static const Uint64 MOCHI_WAIT_MS = 25000;   // then the old words answer instead

static void applyUi(LoopContext* ctx, const Diff& d) {
    if (ctx->renderer && (!d.upserts.empty() || !d.removals.empty())) ctx->renderer->applyDiff(d);
}

static bool canWhisper(const LoopContext* ctx) {
    if (!ctx->scene || !ctx->scene->game.enabled || !ctx->brain) return false;
    const GameState& g = ctx->sim->game;
    return !g.title && g.ending == 0 && g.deadUntil == 0 && g.mochi.id && !ctx->sim->talk.active;
}

static void drawWhisper(LoopContext* ctx) {
    Diff d;
    showWhisperBox(*ctx->scene, *ctx->sim, ctx->waiting ? ctx->asked : ctx->typed, ctx->waiting, ctx->uiFrame, d);
    applyUi(ctx, d);
}

static void closeWhisper(LoopContext* ctx) {
    ctx->whisperOpen = false;
    ctx->waiting = false;
    SDL_StopTextInput();
    Diff d;
    hideWhisperBox(*ctx->sim, d);
    applyUi(ctx, d);
    // Keys pressed or let go while typing are forgotten: nothing stays held.
    ctx->prevInput = InputFrame{};
    ctx->pending = InputFrame{};
}

static void hideSpeech(LoopContext* ctx) {
    ctx->speech.clear();
    ctx->speechUntil = 0;
    Diff d;
    hideMochiSpeech(*ctx->sim, d);
    applyUi(ctx, d);
}

static void openWhisper(LoopContext* ctx) {
    hideSpeech(ctx);
    ctx->whisperOpen = true;
    ctx->waiting = false;
    ctx->typed.clear();
    ctx->swallowText = true;
    SDL_StartTextInput();
    drawWhisper(ctx);
}

static void askMochi(LoopContext* ctx, const std::string& words) {
    ctx->asked = words;
    ctx->waiting = true;
    ctx->waitStart = SDL_GetTicks64();
    ctx->speech.clear();
    ctx->speechUntil = 0;
    ctx->spell.clear();
    ctx->brain->ask(words, mochiSituation(*ctx->scene, *ctx->sim));
    ctx->mochiLog.push_back("you: " + words);
}

static void setSpeech(LoopContext* ctx, const std::string& text) {
    ctx->speech = text;
    Diff d;
    showMochiSpeech(*ctx->scene, *ctx->sim, text, ctx->spell, d);
    applyUi(ctx, d);
}

static void refreshMochiStatus(LoopContext* ctx) {
    if (!ctx->brain) return;
    std::string line = "Mochi's mind: " + ctx->brain->name();
    if (!ctx->status.empty()) line += " - " + ctx->status;
    if (ctx->scene->game.rooms)
        line = "Animal mind: " + std::string(ctx->brain->live() ? "Tryll Engine" : "offline (scripted)");
    if (ctx->sim->game.title || (!ctx->sim->game.mochi.id && !ctx->scene->game.rooms)) line.clear();
    if (line == ctx->shownStatus) return;
    ctx->shownStatus = line;
    Diff d;
    showMochiStatus(*ctx->scene, *ctx->sim, line, d);
    applyUi(ctx, d);
}

// Between ticks: hear the brain, hand the sim's results back to it.
static void pumpMochi(LoopContext* ctx) {
    if (!ctx->brain) return;
    SimState& sim = *ctx->sim;
    for (const MochiResult& r : sim.game.mochi.results) {
        ctx->brain->result(r);
        ctx->mochiLog.push_back("done: " + r.tool + " -> " + r.text);
    }
    sim.game.mochi.results.clear();
    BrainEvent e;
    if (ctx->scene->game.rooms) {
        // ZODIAC: the brain pilots the animal in the room. Its moves enter the sim as
        // orders; its words go in the animal's bubble. Nothing ever waits for it.
        const Uint64 nowMs = SDL_GetTicks64();
        if (ctx->animalPending && nowMs - ctx->animalAsked > 15000) ctx->animalPending = false;
        const std::string animal = currentAnimal(*ctx->scene, sim);
        if (!animal.empty() && ctx->brain->live() && !ctx->animalPending && nowMs - ctx->animalAsked > 5000 &&
            sim.game.deadUntil == 0) {
            ctx->brain->askAnimal(animal, animalSituation(*ctx->scene, sim));
            ctx->animalPending = true;
            ctx->animalAsked = nowMs;
            ctx->speech.clear();
        }
        while (ctx->brain->poll(e)) {
            if (e.kind == BrainEvent::Order) {
                sim.game.mochi.orders.push_back(e.order);
                ctx->mochiLog.push_back(animal + " move: " + e.order.tool);
            } else if (e.kind == BrainEvent::Text) {
                ctx->speech = e.delta ? ctx->speech + e.text : e.text;
            } else if (e.kind == BrainEvent::Done) {
                if (!ctx->speech.empty()) {
                    Diff d;
                    showAnimalLine(*ctx->scene, sim, ctx->speech, d);
                    applyUi(ctx, d);
                    ctx->mochiLog.push_back(animal + ": " + ctx->speech);
                }
                ctx->speech.clear();
                ctx->animalPending = false;
            } else if (e.kind == BrainEvent::Status) {
                ctx->status = e.text;
            }
        }
        return;
    }
    while (ctx->brain->poll(e)) {
        switch (e.kind) {
            case BrainEvent::Order:
                sim.game.mochi.orders.push_back(e.order);
                ctx->spell = e.order.tool + (e.order.arg.empty() ? "" : " (" + e.order.arg + ")");
                ctx->mochiLog.push_back("order: " + e.order.tool + (e.order.arg.empty() ? "" : " " + e.order.arg));
                if (ctx->waiting) closeWhisper(ctx);
                break;
            case BrainEvent::Text:
                setSpeech(ctx, e.delta ? ctx->speech + e.text : e.text);
                if (ctx->waiting) closeWhisper(ctx);
                break;
            case BrainEvent::Done:
                if (!ctx->speech.empty()) ctx->mochiLog.push_back("mochi: " + ctx->speech);
                ctx->speechUntil = SDL_GetTicks64() + 6000 + 45 * static_cast<Uint64>(ctx->speech.size());
                if (ctx->waiting) closeWhisper(ctx);
                break;
            case BrainEvent::Status:
                ctx->status = e.text;
                break;
        }
    }
    // Too slow: the old words answer instead.
    if (ctx->waiting && SDL_GetTicks64() - ctx->waitStart > MOCHI_WAIT_MS) {
        ctx->brain->cancel();
        MochiOrder o = parseWhisper(ctx->asked);
        if (!o.tool.empty()) { o.callId = "w-late"; sim.game.mochi.orders.push_back(o); }
        ctx->status = "slow to answer; Mochi used plain words";
        closeWhisper(ctx);
    }
    if (ctx->speechUntil && SDL_GetTicks64() > ctx->speechUntil) {
        ctx->speechUntil = 0;
        ctx->speech.clear();
        Diff d;
        hideMochiSpeech(sim, d);
        applyUi(ctx, d);
    }
    refreshMochiStatus(ctx);
}

// Send a tick's sound cues to the synthesiser, heard from where the camera looks.
static void playSounds(LoopContext* ctx, const Diff& diff) {
    if (!ctx->audio || !ctx->renderer || diff.sounds.empty()) return;
    Camera* cam = ctx->renderer->activeCamera();
    for (const SoundCue& c : diff.sounds) ctx->audio->play(c, cam->target, cam->right());
}

// Scenes with a world (terrain and/or camera rig): keep the ground streamed in
// around the followed entity and point the follow camera at it. Runs once per
// rendered frame at the continuous render time, so the camera glides with the
// analytic motion instead of stepping with the sim ticks.
static void updateWorldView(LoopContext* ctx, float t, float frameDt) {
    const Scene& scene = *ctx->scene;
    if (!scene.rig.enabled && !scene.terrain.enabled) return;

    auto followed = ctx->sim->entities.find(scene.rigFollow);
    if (followed != ctx->sim->entities.end())
        ctx->focus = motionAt(followed->second, t);
    else if (scene.rigFollow == 0 && !scene.initialState.cameras.empty())
        ctx->focus = scene.initialState.cameras[0].target;

    Diff diff;
    ctx->streamer.update(scene.terrain, ctx->focus, diff);

    if (scene.rig.enabled) {
        const RigPose pose = rigPose(scene.rig, ctx->sim->rig, t, ctx->focus);
        // In the dungeon view a wall between the eye and the hero pulls the
        // camera in front of it. The high top-down view looks over the walls
        // (the hero's x-ray silhouette covers that case), so the pull fades
        // out with the view blend.
        const float clear = scene.terrain.sightClearance(pose.pivot, pose.eye);
        const float want  = 1.0f - (1.0f - clear) * rigBlend(ctx->sim->rig, t);
        if (!ctx->camPullValid || want < ctx->camPull) {
            ctx->camPull = want;
            ctx->camPullValid = true;
        } else {
            ctx->camPull += (want - ctx->camPull)
                          * (1.0f - std::exp(-CAM_RELAX_RATE * frameDt));
        }
        // A dialogue window covers the bottom of the screen: in the dungeon
        // view, tilt down a little so the hero stands above it.
        const float wantDrop = ctx->sim->talk.active
            ? RIG_TALK_DROP * rigBlend(ctx->sim->rig, t) : 0.0f;
        ctx->camDrop += (wantDrop - ctx->camDrop)
                      * (1.0f - std::exp(-CAM_RELAX_RATE * frameDt));
        diff.replaceCameras  = true;
        diff.cameras         = {rigCamera(pose, ctx->camPull, ctx->camDrop)};
        diff.setActiveCamera = true;
        diff.activeCamera    = 0;
    }
    ctx->renderer->applyDiff(diff);
}

// Everything that has to happen when a scene becomes current: apply CV_VIEW,
// upload its initial world, build fresh sim state and input source.
static void startScene(LoopContext* ctx) {
    Scene& scene = *ctx->scene;
    if (ctx->viewOverride >= 0) scene.rig.startView = ctx->viewOverride;

    Diff dropTerrain;
    ctx->streamer.reset(dropTerrain);       // ids die with applyState below
    if (ctx->renderer) ctx->renderer->applyState(scene.initialState);

    if (ctx->sim) *ctx->sim = makeSimState(scene);
    else          ctx->sim = new SimState(makeSimState(scene));

    delete ctx->inputSrc;
    // The source copies the bindings, so it stays valid across scene reloads.
    ctx->inputSrc = scene.bindings.empty()
        ? static_cast<InputSource*>(new NullInputSource())
        : new BindingsInputSource(scene.bindings);
    ctx->prevInput = InputFrame{};
    ctx->pending   = InputFrame{};
    ctx->camPullValid = false;
    ctx->camDrop = 0.0f;
    ctx->total = static_cast<int>(scene.initialState.instances.size());
    if (scene.game.enabled && !ctx->brain) {
        ctx->brain = makeBridgeBrain(ctx->scene, ctx->sim);
        if (!ctx->brain) ctx->brain = makeOfflineBrain(ctx->scene, ctx->sim);
    }
    ctx->shownStatus.clear();
}

// Load every sheet a scene references into the renderer's texture array; the
// entity `sheet` field indexes the scene's sheet list. loadSheet is idempotent,
// so calling this again on hot-reload is cheap. Warns if a sheet lands on a
// layer other than its scene index (only possible when a hot-reload *changes*
// the sheet list — entity sheet indices assume the identity mapping).
static bool loadSceneSheets(Renderer& renderer, const Scene& scene) {
    for (size_t i = 0; i < scene.sheets.size(); ++i) {
        const SheetInfo& s = scene.sheets[i];
        int layer;
        if (!s.generate.empty()) {
            // Drawn by code, here and now (sprites.h).
            PixelSheet px;
            if (!generateSheet(s.generate, s.seed, px)) {
                SDL_Log("Unknown generated sheet '%s'", s.generate.c_str());
                return false;
            }
            layer = renderer.loadSheetPixels(s.generate + ":" + std::to_string(s.seed), px.rgba.data(),
                                             px.width, px.height, px.cols, px.rows);
        } else {
            layer = renderer.loadSheet(s.path.c_str(), s.cols, s.rows);
        }
        if (layer < 0) return false;
        if (layer != static_cast<int>(i))
            SDL_Log("Warning: sheet '%s' is layer %d but scene index %zu — "
                    "restart to realign sheet indices", s.path.c_str(), layer, i);
    }
    return true;
}

#if !defined(__EMSCRIPTEN__)
// Once per second, stat() the scene file; if it changed on disk, re-load it and
// reset the world (renderer state, event system, input source). Desktop only —
// there is no file watching on the web (files live in the preloaded FS).
static void maybeHotReloadScene(LoopContext* ctx) {
    if (!ctx->scene || ctx->scenePath.empty()) return;

    Uint64 now = SDL_GetTicks64();
    if (now - ctx->lastReloadCheck < 1000) return;
    ctx->lastReloadCheck = now;

    struct stat st{};
    if (stat(ctx->scenePath.c_str(), &st) != 0) return;
    if (st.st_mtime == ctx->sceneMtime) return;
    ctx->sceneMtime = st.st_mtime;

    Scene fresh;
    std::string err;
    if (!loadScene(ctx->scenePath.c_str(), fresh, err)) {
        SDL_Log("Scene hot-reload failed (%s): %s — keeping current scene",
                ctx->scenePath.c_str(), err.c_str());
        return;
    }

    *ctx->scene = std::move(fresh);
    if (!loadSceneSheets(*ctx->renderer, *ctx->scene))
        SDL_Log("Scene hot-reload: sheet load failed — sprites may be blank");
    startScene(ctx);                        // fresh runtime state, tick 0
    SDL_Log("Scene hot-reloaded: %s", ctx->scenePath.c_str());
}
#endif

// One simulation tick for the scene mode: consume the pending tick command,
// step the sim (movement + events — see stepSim in src/game/sim.cpp), and
// forward the resulting Diff to the renderer. Pure CPU — sim time comes from
// the SimState's tick clock, never the wall clock.
static void tickScene(LoopContext* ctx) {
    // Resolve the tick command — a pure function of the pending frame and the
    // bindings. Edges are cleared after this tick so pressed/released never
    // repeat across ticks; down-state persists.
    ResolvedActions actions = ctx->inputSrc->poll(ctx->pending);
    ctx->pending.pressed.clear();
    ctx->pending.released.clear();

    Diff diff;
    stepSim(*ctx->scene, *ctx->sim, actions, diff);
    if (ctx->renderer && (!diff.upserts.empty() || !diff.removals.empty()))
        ctx->renderer->applyDiff(diff);
    playSounds(ctx, diff);
    if (ctx->recording) {
        const uint64_t t = ctx->sim->clock.tick;
        for (const SoundCue& c : diff.sounds) ctx->recSounds.push_back({t, c});
        if (ctx->recMoods.empty() || ctx->recMoods.back().second != ctx->sim->game.mood)
            ctx->recMoods.push_back({t, ctx->sim->game.mood});
        for (const SpokenLine& s : speechHooks().recorded) ctx->recVoices.push_back({t, s});
    }
    speechHooks().recorded.clear();
}

static void frame(void* arg) {
    LoopContext* ctx = static_cast<LoopContext*>(arg);

    // Collect all SDL events this frame. Engine-level events (quit, camera
    // toggle) are handled here; the rest are forwarded to the input source.
    std::vector<SDL_Event> sdlEvents;
    SDL_Event event;
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_QUIT) ctx->running = false;
        // Whispering to Mochi: the keyboard writes words, the world waits.
        if (ctx->whisperOpen && !ctx->waiting) {
            if (event.type == SDL_TEXTINPUT) {
                std::string t = event.text.text;
                if (ctx->swallowText && (t == "t" || t == "T")) { ctx->swallowText = false; continue; }
                for (char c : t)
                    if (static_cast<unsigned char>(c) >= 32 && static_cast<unsigned char>(c) < 127 && ctx->typed.size() < 140)
                        ctx->typed += c;
                drawWhisper(ctx);
            } else if (event.type == SDL_KEYDOWN) {
                SDL_Keycode k = event.key.keysym.sym;
                if (k == SDLK_ESCAPE) closeWhisper(ctx);
                else if (k == SDLK_BACKSPACE && !ctx->typed.empty()) { ctx->typed.pop_back(); drawWhisper(ctx); }
                else if ((k == SDLK_RETURN || k == SDLK_KP_ENTER)) {
                    if (ctx->typed.empty()) closeWhisper(ctx);
                    else { askMochi(ctx, ctx->typed); drawWhisper(ctx); }
                }
            }
            if (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP || event.type == SDL_TEXTINPUT) continue;
        }
        if (ctx->waiting && (event.type == SDL_KEYDOWN || event.type == SDL_KEYUP || event.type == SDL_TEXTINPUT))
            continue;
        if (event.type == SDL_KEYDOWN && event.key.repeat == 0 && event.key.keysym.sym == SDLK_t && canWhisper(ctx)) {
            openWhisper(ctx);
            continue;
        }
        if (event.type == SDL_KEYDOWN) {
            if (event.key.keysym.sym == SDLK_ESCAPE) ctx->running = false;
            if (event.key.keysym.sym == SDLK_c && event.key.repeat == 0)
                ctx->activeCam = (ctx->activeCam + 1) % 2;
            if (event.key.keysym.sym == SDLK_m && event.key.repeat == 0 && ctx->audio)
                ctx->audio->setMuted(!ctx->audio->muted());
            if (event.key.keysym.sym == SDLK_F8 && event.key.repeat == 0) {   // voice check
                static int v = 0;
                audioSpeak("You cannot outrun the year of the animal, little seer!", v);
                v = (v + 1) % VOICE_COUNT;
            }
        }
        if (event.type == SDL_WINDOWEVENT &&
            (event.window.event == SDL_WINDOWEVENT_RESIZED ||
             event.window.event == SDL_WINDOWEVENT_SIZE_CHANGED)) {
            int w = event.window.data1;
            int h = event.window.data2;
            ctx->renderer->setViewport(w, h);
        }
        sdlEvents.push_back(event);
    }

#if !defined(__EMSCRIPTEN__)
    maybeHotReloadScene(ctx);
#endif

    // The ENGINE translates SDL events into the device-agnostic InputFrame once
    // per rendered frame; the game-layer input source only ever sees key names,
    // never SDL. Edges merge into the pending tick command until consumed.
    InputFrame inputFrame = buildInputFrame(sdlEvents, ctx->prevInput);
    ctx->prevInput = inputFrame;
    ctx->pending.down = inputFrame.down;
    ctx->pending.pressed.insert(inputFrame.pressed.begin(), inputFrame.pressed.end());
    ctx->pending.released.insert(inputFrame.released.begin(), inputFrame.released.end());

    // Advance the accumulator from the wall clock (capped), then step the sim
    // in whole SIM_DT ticks. CV_FIXED_TIME maps to a fixed tick count instead:
    // the clock was pinned at startup and one step runs per frame at that
    // constant sim time, so test screenshots stay deterministic.
    Uint64 nowMs = SDL_GetTicks64();
    float frameDt = 0.0f;   // wall time since the previous frame (0 in test mode)
    if (ctx->fixedTime < 0.0f) {
        frameDt = (float)(nowMs - ctx->lastFrameTicks) / 1000.0f;
        ctx->accum += frameDt;
        if (ctx->accum > MAX_ACCUM) ctx->accum = MAX_ACCUM;
    }
    ctx->lastFrameTicks = nowMs;

    // While Clare whispers (and Mochi thinks), time stands still.
    if (ctx->whisperOpen || ctx->waiting) {
        ctx->accum = 0.0;
        if (++ctx->uiFrame % 5 == 0) drawWhisper(ctx);
    } else {
        ctx->swallowText = false;
    }

    if (ctx->fixedTime >= 0.0f) {
        // Deterministic test mode: the clock stays pinned at the fixed tick;
        // one step runs per rendered frame at that constant sim time.
        if (ctx->scene) {
            uint64_t pinned = ctx->sim->clock.tick;
            tickScene(ctx);
            ctx->sim->clock.tick = pinned;
        }
    } else {
        while (ctx->accum >= SIM_DT) {
            if (ctx->scene) {
                tickScene(ctx);           // advances ctx->sim->clock
            } else {
                ctx->clock.tick++;        // stress demo: time flows, no sim work
            }
            ctx->accum -= SIM_DT;
        }
    }

    if (ctx->scene) pumpMochi(ctx);

    // Render at the CONTINUOUS time — sim time plus the unsimulated remainder —
    // so visuals never stutter. The analytic motion model (pos + vel*t + ½at²)
    // makes this exact, not an approximation.
    double simNow = ctx->sim ? ctx->sim->clock.time() : ctx->clock.time();
    float t = ctx->fixedTime >= 0.0f
        ? ctx->fixedTime
        : static_cast<float>(simNow + ctx->accum);

    if (ctx->scene) {
        updateWorldView(ctx, t, frameDt);
        if (ctx->audio)
            ctx->audio->setMood(ctx->scene->game.enabled ? ctx->sim->game.mood : Mood::Silent);
    } else {
        // Stress-test demo: the only thing that changes each frame is the
        // camera orbit (uniforms only) — render-side, driven by continuous time.
        Diff diff;
        diff.replaceCameras  = true;
        diff.cameras         = buildCameras(t * 0.1f);
        diff.setActiveCamera = true;
        diff.activeCamera    = ctx->activeCam;
        ctx->renderer->applyDiff(diff);
    }

    ctx->renderer->render(t);

    // Test-mode checks run after render() but before SwapWindow (back buffer valid).
    ctx->framesRendered++;
    bool lastTestFrame = ctx->testFrames > 0 && ctx->framesRendered >= ctx->testFrames
                         && !ctx->testDone;
    if (lastTestFrame) {
        ctx->testDone = true;
        GLenum err = glGetError();
        if (err != GL_NO_ERROR)
            SDL_Log("CV_GLERROR: 0x%x", err);

        if (!framebufferNonBlank(WINDOW_W, WINDOW_H))
            SDL_Log("CV_BLANK: framebuffer appears empty");

        if (ctx->doScreenshot)
            captureFramebufferBase64(WINDOW_W, WINDOW_H);

        ctx->running = false;
#ifdef __EMSCRIPTEN__
        exit(0);  // signals emrun EXIT_STATUS:0 and flushes stdout
#endif
    }

    SDL_GL_SwapWindow(ctx->window);

    // Update title with FPS once per second.
    ctx->frameCount++;
    Uint64 now = SDL_GetTicks64();
    float elapsed = (float)(now - ctx->fpsWindowStart) / 1000.0f;
    if (elapsed >= 1.0f) {
        float fps = ctx->frameCount / elapsed;
        std::string what = ctx->scene
            ? ctx->sceneName
            : std::to_string(ctx->total) + " penguins  (C: toggle camera)";
        std::string title = "Clarevoyance — " + what + "  |  " +
            std::to_string((int)std::round(fps)) + " FPS  (ESC: quit)";
        SDL_SetWindowTitle(ctx->window, title.c_str());
        SDL_Log("FPS: %.1f  (%s)", fps, what.c_str());
        ctx->frameCount    = 0;
        ctx->fpsWindowStart = now;
    }

}

#if !defined(__EMSCRIPTEN__)
// --- Playtest mode ---------------------------------------------------------------
// The simulation is deterministic, so a session can be replayed from its list
// of commands at full speed and give the same game every time. scripts/play.sh
// appends a player's next command to the list and replays it all; this runs
// that list with no window on screen, then renders what the player would see
// to PNG and describes it in words (describeForPlayer).

struct Offscreen { GLuint fbo = 0, color = 0, depth = 0; };

static Offscreen makeOffscreen(int w, int h) {
    Offscreen o;
    glGenFramebuffers(1, &o.fbo);
    glBindFramebuffer(GL_FRAMEBUFFER, o.fbo);
    glGenRenderbuffers(1, &o.color);
    glBindRenderbuffer(GL_RENDERBUFFER, o.color);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_RGBA8, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_RENDERBUFFER, o.color);
    glGenRenderbuffers(1, &o.depth);
    glBindRenderbuffer(GL_RENDERBUFFER, o.depth);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, w, h);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, o.depth);
    if (glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE)
        SDL_Log("Playtest: offscreen framebuffer incomplete");
    return o;
}

static bool savePng(const std::string& path, int w, int h) {
    std::vector<unsigned char> px(static_cast<size_t>(w) * h * 4), flipped(px.size());
    glReadPixels(0, 0, w, h, GL_RGBA, GL_UNSIGNED_BYTE, px.data());
    const size_t row = static_cast<size_t>(w) * 4;
    for (int y = 0; y < h; ++y)
        std::memcpy(&flipped[static_cast<size_t>(h - 1 - y) * row], &px[static_cast<size_t>(y) * row], row);
    return stbi_write_png(path.c_str(), w, h, 4, flipped.data(), static_cast<int>(row)) != 0;
}

static std::vector<std::string> splitWords(const std::string& line) {
    std::vector<std::string> out;
    std::istringstream in(line);
    std::string w;
    while (in >> w) out.push_back(w);
    return out;
}

// Lines before `fromLine` were played in earlier turns: they are replayed, but
// their "look" and "shot" output is not produced again.
static int runPlaytest(LoopContext* ctx, const std::string& cmdPath, const std::string& outDir,
                       int fromLine) {
    std::ifstream in(cmdPath);
    if (!in) { std::fprintf(stderr, "playtest: cannot read %s\n", cmdPath.c_str()); return 1; }
    Scene& scene = *ctx->scene;
    Offscreen off;
    if (ctx->renderer) off = makeOffscreen(WINDOW_W, WINDOW_H);
    std::string recDir;
    int recFrame = 0;
    uint64_t recFirstTick = 0;
    // Frames filmed while time stood still (the whisper box): {tick, frames}. The
    // sound keeps playing over them (music, no new cues) so picture and sound agree.
    std::vector<std::pair<uint64_t, int>> recPauses;
    uint64_t bubbleOffAt = 0;          // sim tick when Mochi's words leave the screen
    auto renderTo = [&](const std::string& path, float dt, int settle) {
        if (!ctx->renderer) return false;
        const float t = static_cast<float>(ctx->sim->clock.time());
        for (int i = 0; i < settle; ++i) updateWorldView(ctx, t, dt);
        glBindFramebuffer(GL_FRAMEBUFFER, off.fbo);
        ctx->renderer->setViewport(WINDOW_W, WINDOW_H);
        ctx->renderer->render(t);
        return savePng(path, WINDOW_W, WINDOW_H);
    };
    auto recordFrame = [&]() {
        if (recDir.empty()) return;
        char name[64];
        std::snprintf(name, sizeof(name), "/f%05d.png", recFrame++);
        renderTo(recDir + name, 1.0f / 30.0f, 1);
    };
    std::unordered_set<std::string> held;
    std::string report;
    int shots = 0;
    // ZODIAC in a playtest: every ANIMAL_ASK_TICKS the animal's Tryll agent is asked for its
    // next move, and time stands still until it answers (a CPU runner takes 5-25 s; the
    // game itself never waits). Each move and taunt is logged with its tick, so
    // `animal-replay` plays the very same fight again without the model (for filming).
    struct AnimalEvent { uint64_t tick; std::string kind, animal, a, b; };
    std::vector<AnimalEvent> animalReplay;
    size_t animalNext = 0;
    bool replayingAnimals = false, inAnimal = false;
    uint64_t animalLastAsk = 0;
    std::function<void()> animalStep;

    auto tick = [&](const InputFrame& f) {
        ctx->pending = f;
        tickScene(ctx);
        if (bubbleOffAt && ctx->sim->clock.tick >= bubbleOffAt) {
            bubbleOffAt = 0;
            Diff d;
            hideMochiSpeech(*ctx->sim, d);
            applyUi(ctx, d);
        }
        if (!recDir.empty() && ctx->sim->clock.tick % 2 == 0) recordFrame();
        if (animalStep && !inAnimal) { inAnimal = true; animalStep(); inAnimal = false; }
    };
    auto idle = [&](int n) {
        for (int i = 0; i < n; ++i) { InputFrame f; f.down = held; tick(f); }
    };
    auto animalLog = [&](const std::string& kind, const std::string& animal, const std::string& a,
                         const std::string& b) {
        auto oneLine = [](std::string t) {
            for (char& c : t) if (c == '\n' || c == '\t' || c == '\r') c = ' ';
            return t;
        };
        std::ofstream(outDir + "/mochi_transcript.txt", std::ios::app)
            << "animal\t" << ctx->sim->clock.tick << "\t" << kind << "\t" << animal << "\t" << oneLine(a)
            << (kind == "order" ? "\t" + oneLine(b) : std::string()) << "\n";
    };
    // A move: into the sim's order queue, carried out by one tick (keys as held), and its
    // result handed back to whoever chose it. The same in a live run and in a replay.
    auto animalOrder = [&](const MochiOrder& o) {
        ctx->sim->game.mochi.orders.push_back(o);
        InputFrame f; f.down = held; tick(f);
        std::vector<MochiResult> results = ctx->sim->game.mochi.results;
        ctx->sim->game.mochi.results.clear();
        return results;
    };
    auto animalSay = [&](const std::string& text) {
        Diff d;
        showAnimalLine(scene, *ctx->sim, text, d);
        applyUi(ctx, d);
    };
    animalStep = [&]() {
        SimState& st = *ctx->sim;
        if (replayingAnimals) {
            while (animalNext < animalReplay.size() && animalReplay[animalNext].tick <= st.clock.tick) {
                const AnimalEvent ev = animalReplay[animalNext++];
                if (ev.tick < st.clock.tick) continue;   // (never: the same inputs reach the same ticks)
                if (ev.kind == "order") {
                    MochiOrder o; o.tool = ev.a; o.arg = ev.b; o.callId = "replay";
                    animalOrder(o);
                } else if (ev.kind == "say") {
                    animalSay(ev.a);
                }
            }
            return;
        }
        if (!ctx->brain || !ctx->brain->live() || !scene.game.rooms) return;
        const std::string animal = currentAnimal(scene, st);
        if (animal.empty() || st.game.deadUntil != 0 || st.clock.tick < animalLastAsk + ANIMAL_ASK_TICKS) return;
        animalLastAsk = st.clock.tick;
        ctx->brain->askAnimal(animal, animalSituation(scene, st));
        std::string speech, tool;
        const Uint64 start = SDL_GetTicks64();
        const char* lim = getenv("CV_MOCHI_TIMEOUT");
        const Uint64 limit = lim ? static_cast<Uint64>(std::atoi(lim)) * 1000 : 240000;
        bool finished = false;
        while (!finished && SDL_GetTicks64() - start < limit) {
            BrainEvent e;
            while (!finished && ctx->brain->poll(e)) {
                if (e.kind == BrainEvent::Order) {
                    tool = e.order.tool;
                    animalLog("order", animal, e.order.tool, e.order.arg);
                    for (const MochiResult& r : animalOrder(e.order)) ctx->brain->result(r);
                } else if (e.kind == BrainEvent::Text) {
                    speech = e.delta ? speech + e.text : e.text;
                } else if (e.kind == BrainEvent::Done) {
                    finished = true;
                }
            }
            if (!finished) SDL_Delay(15);
        }
        if (!finished) ctx->brain->cancel();
        if (!speech.empty()) {
            animalLog("say", animal, speech, "");
            animalSay(speech);
        }
        char secs[64];
        std::snprintf(secs, sizeof(secs), "%.1f s", (SDL_GetTicks64() - start) / 1000.0);
        report += "[" + animal + " (Tryll, " + secs + "): " + (tool.empty() ? "no move" : tool) +
                  (speech.empty() ? "" : " - \"" + speech + "\"") + (finished ? "" : " (timed out)") + "]\n";
        animalLastAsk = st.clock.tick;
    };
    auto keysOf = [](const std::string& list) {
        std::vector<std::string> keys;
        std::string k;
        for (char c : list + ",") {
            if (c == ',') { if (!k.empty()) keys.push_back(k); k.clear(); }
            else k += c;
        }
        return keys;
    };
    auto shot = [&](const std::string& name) {
        std::string path = outDir + "/" + name + ".png";
        if (renderTo(path, 0.1f, 40)) report += "[screenshot saved: " + path + "]\n";
        ++shots;
    };
    // Mochi in a playtest: the words go to the brain (the Tryll bridge when the
    // bridge started us), the order is carried out at this tick, and his answer
    // is awaited with time stopped — the same as for a player.
    auto mochiReport = [&](const std::string& words, const std::string& tool, const std::string& arg,
                           const std::string& done, const std::string& reply) {
        report += "You whisper to Mochi: \"" + words + "\"\n";
        if (!tool.empty()) report += "  Mochi casts " + tool + (arg.empty() ? "" : " (" + arg + ")") + ": " + done + "\n";
        else report += "  (no spell)\n";
        report += "  Mochi says: " + reply + "\n";
    };
    auto showReply = [&](const std::string& reply) {
        setSpeech(ctx, reply);
        bubbleOffAt = ctx->sim->clock.tick + 150 + 3 * reply.size();
    };
    auto whisperLive = [&](const std::string& words) {
        if (!ctx->brain) { report += "[no Mochi in this scene]\n"; return; }
        hideSpeech(ctx);
        bubbleOffAt = 0;
        ctx->spell.clear();
        ctx->brain->ask(words, mochiSituation(scene, *ctx->sim));
        std::string tool, arg, done, reply;
        const Uint64 start = SDL_GetTicks64();
        const char* lim = getenv("CV_MOCHI_TIMEOUT");
        const Uint64 limit = lim ? static_cast<Uint64>(std::atoi(lim)) * 1000 : 240000;
        bool finished = false;
        while (!finished && SDL_GetTicks64() - start < limit) {
            BrainEvent e;
            while (ctx->brain->poll(e)) {
                if (e.kind == BrainEvent::Order) {
                    tool = e.order.tool; arg = e.order.arg;
                    ctx->spell = tool + (arg.empty() ? "" : " (" + arg + ")");
                    ctx->sim->game.mochi.orders.push_back(e.order);
                    InputFrame f; f.down = held; tick(f);
                    for (const MochiResult& r : ctx->sim->game.mochi.results) {
                        done = r.text; arg = r.tool == tool ? arg : arg;
                        ctx->brain->result(r);
                    }
                    ctx->sim->game.mochi.results.clear();
                } else if (e.kind == BrainEvent::Text) {
                    reply = e.delta ? reply + e.text : e.text;
                } else if (e.kind == BrainEvent::Done) {
                    finished = true;
                } else if (e.kind == BrainEvent::Status) {
                    report += "[Mochi's mind: " + e.text + "]\n";
                }
            }
            if (!finished) SDL_Delay(15);
        }
        if (!finished) report += "[Mochi did not answer in time]\n";
        mochiReport(words, tool, arg, done, reply);
        char secs[48];
        std::snprintf(secs, sizeof(secs), "  (%s, %.1f s)\n", ctx->brain->name().c_str(),
                      (SDL_GetTicks64() - start) / 1000.0);
        report += secs;
        showReply(reply);
        auto oneLine = [](std::string t) {
            for (char& c : t) if (c == '\n' || c == '\t' || c == '\r') c = ' ';
            return t;
        };
        std::ofstream(outDir + "/mochi_transcript.txt", std::ios::app)
            << "mochi\t" << oneLine(words) << "\t" << tool << "\t" << arg << "\t" << oneLine(reply) << "\n";
    };
    // A recorded exchange played back (for videos): the box, the order, the words.
    auto whisperReplay = [&](const std::string& words, const std::string& tool, const std::string& arg,
                             const std::string& reply) {
        hideSpeech(ctx);
        bubbleOffAt = 0;
        ctx->spell = tool.empty() ? "" : tool + (arg.empty() ? "" : " (" + arg + ")");
        if (!recDir.empty()) {
            const int before = recFrame;
            for (size_t n = 1; n <= words.size(); n += 2) {
                Diff d;
                showWhisperBox(scene, *ctx->sim, words.substr(0, n), false, n, d);
                applyUi(ctx, d);
                recordFrame();
            }
            for (int i = 0; i < 18; ++i) {
                Diff d;
                showWhisperBox(scene, *ctx->sim, words, true, static_cast<uint64_t>(i * 2), d);
                applyUi(ctx, d);
                recordFrame();
            }
            recPauses.push_back({ctx->sim->clock.tick, recFrame - before});
            Diff d;
            hideWhisperBox(*ctx->sim, d);
            applyUi(ctx, d);
        }
        std::string done;
        if (!tool.empty()) {
            MochiOrder o;
            o.tool = tool; o.arg = arg; o.callId = "replay";
            ctx->sim->game.mochi.orders.push_back(o);
            InputFrame f; f.down = held; tick(f);
            for (const MochiResult& r : ctx->sim->game.mochi.results) done = r.text;
            ctx->sim->game.mochi.results.clear();
        }
        mochiReport(words, tool, arg, done, reply);
        showReply(reply);
    };

    std::string line;
    int lineNo = 0;
    while (std::getline(in, line)) {
        ++lineNo;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (line.compare(0, 6, "mochi\t") == 0) {
            std::vector<std::string> f;
            size_t a = 6;
            for (;;) {
                size_t b = line.find('\t', a);
                f.push_back(line.substr(a, b == std::string::npos ? std::string::npos : b - a));
                if (b == std::string::npos) break;
                a = b + 1;
            }
            while (f.size() < 4) f.push_back("");
            whisperReplay(f[0], f[1], f[2], f[3]);
            continue;
        }
        if (line.compare(0, 8, "whisper ") == 0) {
            whisperLive(line.substr(8));
            continue;
        }
        std::vector<std::string> w = splitWords(line);
        if (w.empty() || w[0][0] == '#') continue;
        const std::string& cmd = w[0];
        auto seconds = [&](size_t i, float dflt) {
            return w.size() > i ? static_cast<float>(std::atof(w[i].c_str())) : dflt;
        };
        if (cmd == "hold" && w.size() >= 2) {
            std::vector<std::string> keys = keysOf(w[1]);
            int ticks = static_cast<int>(std::lround(seconds(2, 0.5f) * 60.0f));
            InputFrame f;
            f.down = held;
            for (const auto& k : keys) { f.down.insert(k); f.pressed.insert(k); }
            tick(f);
            for (const auto& k : keys) held.insert(k);
            idle(ticks - 1);
            InputFrame up;
            for (const auto& k : keys) { held.erase(k); up.released.insert(k); }
            up.down = held;
            tick(up);
        } else if (cmd == "fight") {
            // A deterministic autopilot that fights like a careful player: step out of
            // any lunge line it sees coming, close in and strike dazed creatures, and
            // otherwise hold a lunge's length away to draw the next one. Reads only the
            // sim, so the same session always plays the same way.
            // `fight <seconds> won`: stop as soon as the room's animal is beaten.
            const int ticks = static_cast<int>(std::lround(seconds(1, 3.0f) * 60.0f));
            const bool untilWon = w.size() > 2 && w[2] == "won";
            std::unordered_set<std::string> prev;
            for (int i = 0; i < ticks; ++i) {
                const SimState& st = *ctx->sim;
                if (untilWon && (st.game.roomWon || st.game.room < 0)) break;
                const float now = static_cast<float>(st.clock.time());
                const Vec3 me = gi::heroPos(scene, st);
                Vec3 move = {0, 0, 0};
                bool strike = false;
                float bestD = 1e9f;
                Vec3 bestP = me;
                Foe bestState = Foe::Idle;
                for (const auto& kv : st.game.enemies) {
                    auto it = st.entities.find(kv.first);
                    if (it == st.entities.end()) continue;
                    const EnemyAI& ai = kv.second;
                    const Vec3 p = motionAt(it->second, now);
                    if (ai.state == Foe::Windup || ai.state == Foe::Lunge) {
                        // Distance from Clare to the lunge's line; step sideways out of it.
                        Vec3 a = ai.lungeFrom, b = ai.lungeTo;
                        Vec3 ab = gi::flat(b - a);
                        float L = length(ab);
                        if (L > 1e-3f) {
                            Vec3 u = ab * (1.0f / L);
                            Vec3 am = gi::flat(me - a);
                            float t = std::max(0.0f, std::min(L + 0.6f, dot(am, u)));
                            Vec3 off = am - u * t;
                            if (length(off) < 1.5f) {
                                Vec3 side = {-u.z, 0, u.x};
                                move = move + (dot(off, side) >= 0 ? side : side * -1.0f) * 2.0f;
                            }
                        }
                    }
                    const float d = gi::dist2D(p, me);
                    if (d < bestD) { bestD = d; bestP = p; bestState = ai.state; }
                }
                if (length(move) < 1e-3f && bestD < 10.0f) {
                    Vec3 to = gi::flat(bestP - me);
                    to = length(to) > 1e-3f ? normalize(to) : to;
                    const bool dazed = bestState == Foe::Recover || bestState == Foe::Stagger;
                    if (dazed) {
                        if (bestD > 1.15f) move = to; else strike = true;
                        if (bestD <= 1.15f && (st.clock.tick % 3) == 0) move = to * 0.5f;
                    } else if (bestD < 2.3f) {
                        move = to * -1.0f;
                    } else if (bestD > 3.4f) {
                        move = to;
                    }
                }
                Vec3 fwd, right;
                rigAxes(st.rig, fwd, right);
                std::unordered_set<std::string> keys;
                if (length(move) > 1e-3f) {
                    Vec3 m = normalize(move);
                    float f = dot(m, gi::flat(fwd)), r = dot(m, gi::flat(right));
                    if (f > 0.38f) keys.insert("w");
                    if (f < -0.38f) keys.insert("s");
                    if (r > 0.38f) keys.insert("d");
                    if (r < -0.38f) keys.insert("a");
                }
                InputFrame fr;
                fr.down = keys;
                for (const auto& k : keys) if (!prev.count(k)) fr.pressed.insert(k);
                for (const auto& k : prev) if (!keys.count(k)) fr.released.insert(k);
                if (strike && st.clock.tick >= st.game.attackReady) {
                    fr.down.insert("j");
                    fr.pressed.insert("j");
                    keys.insert("j");
                }
                prev = keys;
                prev.erase("j");
                tick(fr);
                if (fr.pressed.count("j")) {
                    InputFrame up;
                    up.down = prev;
                    up.released.insert("j");
                    tick(up);
                    ++i;
                }
            }
            InputFrame up;
            for (const auto& k : prev) up.released.insert(k);
            up.down = held;
            tick(up);
        } else if (cmd == "press" && w.size() >= 2) {
            int times = w.size() > 2 ? std::max(1, std::atoi(w[2].c_str())) : 1;
            for (int i = 0; i < times; ++i) {
                InputFrame f;
                f.down = held;
                f.down.insert(w[1]);
                f.pressed.insert(w[1]);
                tick(f);
                InputFrame up;
                up.down = held;
                up.released.insert(w[1]);
                tick(up);
                idle(4);
            }
        } else if (cmd == "animal-replay" && w.size() >= 2) {
            // The animals' recorded moves and taunts (`animal` lines of a mochi_transcript.txt),
            // put back at the ticks they happened: the same fight, frame for frame, no model.
            std::ifstream rf(line.substr(line.find(w[1])));
            std::string l;
            animalReplay.clear();
            while (std::getline(rf, l)) {
                if (!l.empty() && l.back() == '\r') l.pop_back();
                if (l.compare(0, 7, "animal\t") != 0) continue;
                std::vector<std::string> f;
                size_t a = 7;
                for (;;) {
                    size_t b = l.find('\t', a);
                    f.push_back(l.substr(a, b == std::string::npos ? std::string::npos : b - a));
                    if (b == std::string::npos) break;
                    a = b + 1;
                }
                while (f.size() < 5) f.push_back("");
                animalReplay.push_back({std::strtoull(f[0].c_str(), nullptr, 10), f[1], f[2], f[3], f[4]});
            }
            std::stable_sort(animalReplay.begin(), animalReplay.end(),
                             [](const AnimalEvent& x, const AnimalEvent& y) { return x.tick < y.tick; });
            animalNext = 0;
            replayingAnimals = true;
            report += "[replaying " + std::to_string(animalReplay.size()) + " recorded animal moves and lines]\n";
        } else if (cmd == "await-mochi") {
            // Until the Tryll model is loaded (or the time runs out). No bridge: at once.
            const Uint64 start = SDL_GetTicks64();
            const Uint64 limit = static_cast<Uint64>(seconds(1, 600.0f) * 1000.0f);
            while (ctx->brain && ctx->brain->name().find("(waking)") != std::string::npos &&
                   SDL_GetTicks64() - start < limit) {
                BrainEvent e;
                while (ctx->brain->poll(e))
                    if (e.kind == BrainEvent::Status) report += "[Mochi's mind: " + e.text + "]\n";
                SDL_Delay(50);
            }
            report += "[Mochi's mind: " + (ctx->brain ? ctx->brain->name() : std::string("none")) + "]\n";
        } else if (cmd == "record" && w.size() >= 2) {
            if (w[1] == "off") {
                recDir.clear();
                ctx->recording = false;
                // The sound of what was filmed, synthesised as it was heard.
                Audio a;
                const int perTick = 44100 / 60;
                std::vector<float> buf(static_cast<size_t>(perTick) * 2);
                std::vector<int16_t> pcm;
                size_t si = 0, mi = 0, vi = 0;
                a.restartMusicOffline();
                speechHooks().record = false;
                for (uint64_t t = recFirstTick; t <= ctx->sim->clock.tick; ++t) {
                    for (; vi < ctx->recVoices.size() && ctx->recVoices[vi].first <= t; ++vi)
                        a.speakOffline(ctx->recVoices[vi].second.text, ctx->recVoices[vi].second.voice);
                    while (mi < ctx->recMoods.size() && ctx->recMoods[mi].first <= t) a.setMoodOffline(ctx->recMoods[mi++].second);
                    while (si < ctx->recSounds.size() && ctx->recSounds[si].first <= t) a.playOffline(ctx->recSounds[si++].second);
                    int extra = 0;
                    for (const auto& pz : recPauses) if (pz.first == t) extra += pz.second * 2;
                    for (int k = 0; k <= extra; ++k) {
                        a.renderOffline(buf.data(), perTick);
                        for (float v : buf) pcm.push_back(static_cast<int16_t>(std::max(-1.0f, std::min(1.0f, v)) * 32000.0f));
                    }
                }
                std::ofstream wav(outDir + "/sound.wav", std::ios::binary);
                auto u32 = [&](uint32_t v) { wav.write(reinterpret_cast<const char*>(&v), 4); };
                auto u16 = [&](uint16_t v) { wav.write(reinterpret_cast<const char*>(&v), 2); };
                const uint32_t bytes = static_cast<uint32_t>(pcm.size() * 2);
                wav.write("RIFF", 4); u32(36 + bytes); wav.write("WAVEfmt ", 8); u32(16); u16(1); u16(2);
                u32(44100); u32(44100 * 4); u16(4); u16(16); wav.write("data", 4); u32(bytes);
                wav.write(reinterpret_cast<const char*>(pcm.data()), bytes);
                report += "[recorded " + std::to_string(recFrame) + " frames at 30 fps, and sound.wav]\n";
            } else {
                recDir = w[1];
                recFrame = 0;
                recFirstTick = ctx->sim->clock.tick;
                recPauses.clear();
                ctx->recording = true;
                ctx->recSounds.clear();
                ctx->recMoods.clear();
                ctx->recMoods.push_back({recFirstTick, ctx->sim->game.mood});
                ctx->recVoices.clear();
                speechHooks().record = true;
                speechHooks().recorded.clear();
            }
        } else if (cmd == "say" && w.size() >= 3) {
            // say <voice 0..12> <words>: an animal speaks (heard in a recording's sound.wav).
            audioSpeak(line.substr(line.find(w[2], line.find(w[1]) + w[1].size())), std::atoi(w[1].c_str()));
        } else if (cmd == "wait") {
            idle(static_cast<int>(std::lround(seconds(1, 1.0f) * 60.0f)));
        } else if (cmd == "look") {
            if (lineNo >= fromLine) report += describeForPlayer(scene, *ctx->sim);
        } else if (cmd == "shot") {
            if (lineNo >= fromLine) shot(w.size() > 1 ? w[1] : "shot" + std::to_string(shots));
        } else if (cmd == "cheat" && w.size() >= 3) {
            // QA only — a real player cannot do this. For reaching late features.
            Diff d;
            SimState& st = *ctx->sim;
            if (w[1] == "shards" || w[1] == "coins" || w[1] == "charms") {
                const char* item = w[1] == "shards" ? "shard" : w[1] == "coins" ? "coin" : "charm";
                st.inventory[item] = std::atoi(w[2].c_str());
                st.ui.inventoryDirty = true;
            } else if (w[1] == "teleport" && w.size() >= 4) {
                auto it = st.entities.find(scene.rigFollow);
                if (it != st.entities.end()) {
                    it->second.pos = {static_cast<float>(std::atof(w[2].c_str())), it->second.pos.y,
                                      static_cast<float>(std::atof(w[3].c_str()))};
                    setMotion(it->second, {0, 0, 0}, {0, 0, 0}, static_cast<float>(st.clock.time()));
                    emitEntity(scene, st, scene.rigFollow, d);
                }
            } else if (w[1] == "hp") {
                st.game.hp = std::atoi(w[2].c_str());
            } else if (w[1] == "beaten" && w.size() >= 3) {   // ZODIAC: animals beaten, a bit mask (4095 = all twelve)
                st.game.cleared = static_cast<uint32_t>(std::strtoul(w[2].c_str(), nullptr, 0));
            }
            applyUi(ctx, d);
            idle(1);
        } else {
            report += "[line " + std::to_string(lineNo) + ": unknown command '" + line + "']\n";
        }
    }
    report += describeForPlayer(scene, *ctx->sim);
    shot("now");
    std::ofstream(outDir + "/report.txt") << report;
    std::fputs(report.c_str(), stdout);
    return 0;
}
#endif

int main(int, char**) {
    // --- Parse test-mode env vars -------------------------------------------
    int   testFrames  = 0;
    float fixedTime   = -1.0f;
    bool  doScreenshot = false;
    std::string scenePath;   // CV_SCENE=path → run the data-driven scene instead of the demo
    std::string viewName;    // CV_VIEW=topdown|dungeon → starting camera-rig view
    std::string playtestPath, playtestOut = ".";
    bool mute = false;

#ifdef __EMSCRIPTEN__
    // Read test params from URL query string directly — ENV scoping in
    // Emscripten 6.0 closures makes getenv() unreliable from pre.js.
    {
        char buf[256] = {};
        EM_ASM({
            var p = new URLSearchParams(location.search);
            var v;
            if ((v = p.get('CV_TEST_FRAMES'))) stringToUTF8(v, $0, 64);
            if ((v = p.get('CV_FIXED_TIME')))  stringToUTF8(v, $1, 64);
            if ((v = p.get('CV_SCREENSHOT')))  stringToUTF8(v, $2, 64);
            if ((v = p.get('CV_SCENE')))       stringToUTF8(v, $3, 128);
            if ((v = p.get('CV_VIEW')))        stringToUTF8(v, $4, 16);
        }, buf, buf + 16, buf + 32, buf + 48, buf + 192);
        if (buf[0])    testFrames   = std::atoi(buf);
        if (buf[16])   fixedTime    = std::atof(buf + 16);
        if (buf[32])   doScreenshot = (std::atoi(buf + 32) != 0);
        if (buf[48])   scenePath    = (buf + 48);
        if (buf[192])  viewName     = (buf + 192);
        SDL_Log("Test mode: frames=%d fixedTime=%.1f screenshot=%d",
                testFrames, fixedTime, doScreenshot ? 1 : 0);
    }
#else
    if (const char* v = getenv("CV_TEST_FRAMES"))  testFrames   = std::atoi(v);
    if (const char* v = getenv("CV_FIXED_TIME"))   fixedTime    = std::atof(v);
    if (const char* v = getenv("CV_SCREENSHOT"))   doScreenshot = (std::atoi(v) != 0);
    if (const char* v = getenv("CV_SCENE"))        scenePath    = v;
    if (const char* v = getenv("CV_VIEW"))         viewName     = v;
    if (const char* v = getenv("CV_PLAYTEST"))     playtestPath = v;
    if (const char* v = getenv("CV_PLAYTEST_OUT")) playtestOut  = v;
    if (const char* v = getenv("CV_MUTE"))         mute         = (std::atoi(v) != 0);
#endif
#if defined(_WIN32)
    // The Windows release: the game is a folder; run from it, and play the game.
    if (char* base = SDL_GetBasePath()) { _chdir(base); SDL_free(base); }
    if (scenePath.empty()) scenePath = "src/levels/game.json";
#endif
    const bool playtest = !playtestPath.empty();

#if !defined(__EMSCRIPTEN__)
    // Headless playtest: the simulation alone, no window and no GPU (a build
    // machine, or the Tryll recording run). Screenshots are skipped.
    if (playtest && getenv("CV_HEADLESS") && std::atoi(getenv("CV_HEADLESS")) != 0) {
        if (SDL_Init(SDL_INIT_TIMER) != 0) { SDL_Log("SDL_Init failed: %s", SDL_GetError()); return 1; }
        Scene* hs = new Scene();
        std::string err;
        if (scenePath.empty() || !loadScene(scenePath.c_str(), *hs, err)) {
            SDL_Log("Scene load failed (%s): %s", scenePath.c_str(), err.c_str());
            return 1;
        }
        LoopContext* hc = new LoopContext{
            nullptr, nullptr, 0, 0, 0, 0, 0, true, 0, -1.0f, false, 0, false, hs, nullptr, nullptr
        };
        startScene(hc);
        const char* from = getenv("CV_PLAYTEST_FROM");
        int rc = runPlaytest(hc, playtestPath, playtestOut, from ? std::atoi(from) : 0);
        SDL_Quit();
        std::fflush(stdout);
        std::_Exit(rc);   // the bridge's reader thread may still be blocked on stdin
    }
#endif

    int viewOverride = -1;
    if (viewName == "topdown")      viewOverride = RIG_TOPDOWN;
    else if (viewName == "dungeon") viewOverride = RIG_DUNGEON;
    else if (!viewName.empty())
        SDL_Log("Ignoring CV_VIEW='%s' (expected topdown or dungeon)", viewName.c_str());

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        SDL_Log("SDL_Init failed: %s", SDL_GetError());
        return 1;
    }

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 3);
#ifdef __EMSCRIPTEN__
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 0);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_ES);
#else
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 3);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_CORE);
#endif

    SDL_Window* window = SDL_CreateWindow(
        "Clarevoyance",
        SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED,
        WINDOW_W, WINDOW_H, SDL_WINDOW_OPENGL | (playtest ? SDL_WINDOW_HIDDEN : SDL_WINDOW_SHOWN));
    if (!window) { SDL_Quit(); return 1; }

    SDL_GLContext glCtx = SDL_GL_CreateContext(window);
    if (!glCtx) { SDL_DestroyWindow(window); SDL_Quit(); return 1; }
    SDL_GL_SetSwapInterval(1);
    SDL_StopTextInput();   // the keyboard writes words only in Mochi's whisper box

#if !defined(__EMSCRIPTEN__) && !defined(__APPLE__)
    glewExperimental = GL_TRUE;
    GLenum glewErr = glewInit();
    if (glewErr != GLEW_OK) {
        SDL_Log("GLEW init failed: %s", glewGetErrorString(glewErr));
        SDL_GL_DeleteContext(glCtx); SDL_DestroyWindow(window); SDL_Quit();
        return 1;
    }
#endif

    SDL_Log("OpenGL: %s", glGetString(GL_VERSION));

    // --- Optionally load a data-driven scene (the script layer) -------------
    // Heap-allocated so they outlive main() on the WASM async loop. The Scene
    // is immutable after load; all runtime mutation lives in the SimState.
    Scene*       scene   = nullptr;
    SimState*    sim     = nullptr;
    InputSource* inputSrc = nullptr;  // set after scene is loaded

    if (!scenePath.empty()) {
        scene = new Scene();
        std::string err;
        if (!loadScene(scenePath.c_str(), *scene, err)) {
            SDL_Log("Scene load failed (%s): %s", scenePath.c_str(), err.c_str());
            delete scene;
            SDL_GL_DeleteContext(glCtx); SDL_DestroyWindow(window); SDL_Quit();
            return 1;
        }
        SDL_Log("Loaded scene '%s': %zu entities, %zu events, %zu bindings",
                scenePath.c_str(), scene->initialState.instances.size(),
                scene->events.size(), scene->bindings.size());
    }

    Renderer renderer;
    if (!renderer.init()) {
        SDL_Log("Renderer init failed");
        delete scene;
        SDL_GL_DeleteContext(glCtx); SDL_DestroyWindow(window); SDL_Quit();
        return 1;
    }
    renderer.setViewport(WINDOW_W, WINDOW_H);

    // Load sprite sheets after init — sheets are runtime resources now, one
    // texture-array layer each (scene sheets, or the stress-test penguin sheet).
    bool sheetsOk = scene
        ? loadSceneSheets(renderer, *scene)
        : renderer.loadSheet(SHEET_PATH, SHEET_COLS, SHEET_ROWS) >= 0;
    if (!sheetsOk) {
        SDL_Log("Sprite sheet load failed");
        renderer.shutdown();
        delete scene;
        SDL_GL_DeleteContext(glCtx); SDL_DestroyWindow(window); SDL_Quit();
        return 1;
    }

    // --- Loop context: heap-allocated so it outlives main() on the web ------
    Uint64 startTicks = SDL_GetTicks64();
    LoopContext* ctx = new LoopContext{
        window, &renderer,
        startTicks, startTicks,
        0, 0, 0, true,
        testFrames, fixedTime, doScreenshot, 0, false,
        scene, sim, inputSrc
    };
    ctx->lastFrameTicks = startTicks;
    ctx->viewOverride = viewOverride;

    if (scene) {
        // --- Scene mode: upload the scene's world, prime the sim state ------
        size_t slash = scenePath.find_last_of('/');
        ctx->sceneName = slash == std::string::npos ? scenePath : scenePath.substr(slash + 1);
        startScene(ctx);
#if !defined(__EMSCRIPTEN__)
        if (playtest) {
            const char* from = getenv("CV_PLAYTEST_FROM");
            int rc = runPlaytest(ctx, playtestPath, playtestOut, from ? std::atoi(from) : 0);
            renderer.shutdown();
            SDL_GL_DeleteContext(glCtx);
            SDL_DestroyWindow(window);
            SDL_Quit();
            return rc;
        }
#endif
        // Sound, for people (not for tests).
        if (!mute && testFrames == 0 && scene->game.enabled) {
            static Audio audio;
            if (audio.init()) ctx->audio = &audio;
        }
    } else {
        // Stress-test demo has no scene; use a NullInputSource as placeholder.
        ctx->inputSrc = new NullInputSource();
        // --- Stress-test demo: a dense grid of penguins, uploaded once ------
        WorldState state;
        state.cameras     = buildCameras(0.0f);
        state.activeCamera = 0;

        int total = GRID_W * GRID_H;
        SDL_Log("Spawning %d penguins…", total);

        EntityId id = 1;
        for (int row = 0; row < GRID_H; ++row) {
            for (int col = 0; col < GRID_W; ++col, ++id) {
                float x = col * GRID_STEP;
                float z = row * GRID_STEP;
                float animOffset = -(col + row * GRID_W) * (1.0f / ANIM_FPS);
                int aIdx = (col + row) % NANIM;

                float s = GRID_STEP * 0.9f;
                Instance inst = makeBillboard({x, s * 0.5f, z}, {s, s});
                setAnimation(inst, ANIMS[aIdx].first, ANIMS[aIdx].count,
                             ANIM_FPS, animOffset);
                state.instances[id] = inst;
            }
        }

        // A few translucent ghosts floating over the crowd (shim-style tint).
        for (int g = 0; g < NGHOSTS; ++g, ++id) {
            float x = GRID_EXTENT * (0.3f + 0.2f * g);
            float z = GRID_EXTENT * 0.5f;
            Instance ghost = makeBillboard(
                {x, GHOST_SCALE * 0.5f + 0.5f, z}, {GHOST_SCALE, GHOST_SCALE});
            ghost.tint = {1.0f, 1.0f, 1.0f, GHOST_TINT_ALPHA};
            setAnimation(ghost, ANIMS[0].first, ANIMS[0].count, ANIM_FPS,
                         -0.13f * g);
            state.instances[id] = ghost;
        }
        total += NGHOSTS;
        ctx->total = total;

        renderer.applyState(state);  // one upload — never touched again
    }
    SDL_Log("Buffer uploaded. Rendering %d instances per frame.", ctx->total);

    // --- Run loop -----------------------------------------------------------
    // CV_FIXED_TIME maps to a fixed tick count: tick = round(T / SIM_DT).
    if (fixedTime >= 0.0f) {
        uint64_t fixedTick = static_cast<uint64_t>(std::llround(fixedTime / SIM_DT));
        ctx->clock.tick = fixedTick;
        if (ctx->sim) ctx->sim->clock.tick = fixedTick;
    }

#ifdef __EMSCRIPTEN__
    // fps=0  → requestAnimationFrame (display-synced, pauses in background) — interactive
    // fps=60 → setTimeout at 60 fps (runs even in hidden tabs)           — test mode
    // simulate_infinite_loop=1: main() never returns; exit(0) terminates and
    // signals emrun with EXIT_STATUS:0. Required with EXIT_RUNTIME=1 + --emrun.
    int loopFps = (ctx->testFrames > 0) ? 60 : 0;
    emscripten_set_main_loop_arg(frame, ctx, loopFps, 1);
#else
    if (scene) {
        ctx->scenePath = scenePath;
        struct stat st{};
        if (stat(scenePath.c_str(), &st) == 0) ctx->sceneMtime = st.st_mtime;
    }
    while (ctx->running) frame(ctx);

    renderer.shutdown();
    SDL_GL_DeleteContext(glCtx);
    SDL_DestroyWindow(window);
    SDL_Quit();
    delete ctx->inputSrc;
    delete ctx->sim;
    delete scene;
    delete ctx;
#endif
    return 0;
}
