CXX      := clang++
# -ffp-contract=off: never fuse a*b+c into one FMA instruction. arm64 would,
# WASM cannot — and the sim must compute the same floats on both.
CXXFLAGS := -std=c++17 -Wall -Wextra -O2 -ffp-contract=off -DGL_SILENCE_DEPRECATION -Isrc/engine -Isrc/game
SDL2     := $(shell sdl2-config --cflags --libs)
UNAME_S  := $(shell uname -s)
ifeq ($(UNAME_S),Darwin)
GL_FLAGS := -framework OpenGL
KEY_FLAGS := -framework ApplicationServices
else
GL_FLAGS := -lGL -lGLEW
endif

# Emscripten — invoked via subshell so emsdk_env.sh is sourced per call.
EMSDK_ENV := source $(HOME)/emsdk/emsdk_env.sh 2>/dev/null || true
WASM_OUT  := build/web
SOL_WEB   := $(WASM_OUT)/tv
WASM_FLAGS := -std=c++17 -O2 -ffp-contract=off -Isrc/engine -Isrc/game \
              -sUSE_SDL=2 -sUSE_WEBGL2=1 -sFULL_ES3=1 \
              -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
              -sALLOW_MEMORY_GROWTH=1 -sEXIT_RUNTIME=1 \
              --emrun \
              --preload-file art --exclude-file '*art/solstice*' \
              --preload-file src/levels@scenes \
              --preload-file assets/audio \
              --preload-file assets/voices \
              --shell-file web/shell.html \
              --pre-js web/pre.js

# Clarevoyance: Solstice — its own renderer (src/stage) and game (src/solstice).
SOL_SRC  := $(wildcard src/stage/*.cpp) $(wildcard src/solstice/*.cpp)
SOL_HDR  := $(wildcard src/stage/*.h) $(wildcard src/solstice/*.h)
SOL_OBJ  := $(SOL_SRC:src/%.cpp=build/obj/%.o)
SOL_BIN  := build/solstice
SOL_WOBJ := $(SOL_SRC:src/%.cpp=build/obj-wasm/%.o)
SOL_WCXX := -std=c++17 -O2 -ffp-contract=off -sUSE_SDL=2
# The third package, solstice.town.data: the white city, its voices, and the life they may have there
TOWN := vo_* cla[123]_* deb[123]_* debn[123]_* carry* afloat* eats* close[ab]_* city?_* wheel*_* gown_*
SOL_WASM := $(SOL_WCXX) -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 \
            -sINITIAL_MEMORY=268435456 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 \
            --preload-file art/solstice --exclude-file '*/face_*' --exclude-file '*/arc_*' $(foreach g,$(TOWN),--exclude-file '*/$(g)') --preload-file src/levels/solstice \
            --shell-file web/solstice.html --pre-js web/pre.js --pre-js build/obj-wasm/drawings.js --pre-js build/obj-wasm/town.js
# Cloudflare Pages refuses a file of more than 25 MiB (the whole deployment then fails, silently): the portraits and the
# pages of the great techniques go in a package of their own, and so does the white city (TOWN). `make build-solstice-wasm` stops if one grows too big again.
PAGES_MAX := 26214400

SRC      := $(wildcard src/engine/*.cpp) $(wildcard src/game/*.cpp)
GAME_SRC := $(wildcard src/game/*.cpp)
TEST_SRC := $(wildcard tests/*.cpp)

BIN      := build/clarevoyance
APP       := build/Clarevoyance.app
EXE       := $(APP)/Contents/MacOS/clarevoyance

# Browser for `make test-wasm`. It is launched as its own instance with a
# throwaway profile and background throttling off: a test tab that opens behind
# other windows is otherwise clamped to 1 frame per second and times out.
CHROME ?= /Applications/Google Chrome.app/Contents/MacOS/Google Chrome

TEST_DIR  := build/test
TEST_UNIT := build/test_unit
IMGDIFF   := tools/imgdiff

# Test parameters — deterministic fixed frame, enough frames to get past upload.
TEST_FRAMES := 120
TEST_TIME   := 2.0

.PHONY: faces statues all build bundle run demo demo-controls demo-events demo-menu demo-world demo-quest \
        demo-explore demo-dungeon demo-village play clean \
        build-wasm run-wasm \
        deploy \
        test test-unit test-wasm test-parity

# Scene to run with `make demo` — override on the command line:
#   make demo SCENE=src/levels/other.json
SCENE ?= src/levels/demo.json

all: bundle

build: $(BIN)

# Run the data-driven scene demo (the script layer) in an interactive window.
# The player penguin walks toward Mochi; a proximity event fires, printing
# dialogue and making Mochi leap away. Watch the terminal for CV_DIALOGUE.
demo: $(BIN)
	CV_SCENE=$(SCENE) $(BIN)

# Keyboard-controls demo: WASD / arrows move the player penguin freely; press
# space to toggle the buddy penguin into the controlled set so both move together.
demo-controls: $(BIN)
	CV_SCENE=src/levels/controls.json $(BIN)

# Events demo: the player walks toward Mochi; a proximity event fires dialogue
# and sends Mochi leaping away.
demo-events: $(BIN)
	CV_SCENE=src/levels/demo.json $(BIN)

# Menu demo: Up/Down (or W/S) navigate between two options; selection state
# is tracked via flags and expressed through sprite animation.
demo-menu: $(BIN)
	CV_SCENE=src/levels/menu.json $(BIN)

# World demo: a small room — tiled floor (pitched quads), brick walls (upright
# quads, second sprite sheet), the controlled player, and a translucent ghost
# penguin rendered by the translucent pass (a shim preview teaser).
demo-world: $(BIN)
	CV_SCENE=src/levels/world.json $(BIN)

# Quest demo (flagship): find 3 keys, open the gated door, dodge a patrolling
# enemy (with a real shim preview 1s ahead), reach the win room. Bitmap-font
# text, archetypes, flags/conditions, and set_motion all in one scene.
demo-quest: $(BIN)
	CV_SCENE=src/levels/quest.json $(BIN)

# Explore demo: a world to walk around in — hand-drawn ruins, roads, a village
# and a pond set in endless procedural wilds. Top-down view (45°).
# WASD/arrows move, Q/E turn the camera 90°, V (or space) switches view.
demo-explore: $(BIN)
	CV_SCENE=src/levels/explore.json CV_VIEW=topdown $(BIN)

# The same world, starting in the dungeon-crawl view (third person, low camera).
demo-dungeon: $(BIN)
	CV_SCENE=src/levels/explore.json CV_VIEW=dungeon $(BIN)

# THE GAME: Clarevoyance, from the title screen to the end. Everything —
# world, people, creatures, words, sound — is generated as you play.
play: $(BIN)
	CV_SCENE=src/levels/game.json $(BIN)

# Village demo: talk to the villagers (old-school dialogue box with the
# speaker's face, choices that set variables, lines filtered on variables and
# on what you carry) and pick things up. A small quest from start to finish.
# WASD/arrows move, SPACE/ENTER talk and confirm, Q/E turn the camera, V view.
demo-village: $(BIN)
	CV_SCENE=src/levels/village.json $(BIN)

$(BIN): $(SRC) $(wildcard src/engine/*.h) $(wildcard src/game/*.h)
	@mkdir -p build
	$(CXX) $(CXXFLAGS) $(SDL2) $(GL_FLAGS) $(SRC) -o $@

bundle: $(BIN)
	@mkdir -p $(APP)/Contents/MacOS
	@cp $(BIN) $(EXE)
	@printf '<?xml version="1.0" encoding="UTF-8"?>\n\
<!DOCTYPE plist PUBLIC "-//Apple//DTD PLIST 1.0//EN" "http://www.apple.com/DTDs/PropertyList-1.0.dtd">\n\
<plist version="1.0"><dict>\n\
  <key>CFBundleIdentifier</key>    <string>com.clarevoyance.game</string>\n\
  <key>CFBundleName</key>          <string>Clarevoyance</string>\n\
  <key>CFBundleExecutable</key>    <string>clarevoyance</string>\n\
  <key>CFBundlePackageType</key>   <string>APPL</string>\n\
  <key>CFBundleVersion</key>       <string>1</string>\n\
  <key>NSHighResolutionCapable</key><true/>\n\
  <key>NSPrincipalClass</key>      <string>NSApplication</string>\n\
</dict></plist>\n' > $(APP)/Contents/Info.plist

run: bundle
	@cp -r art $(APP)/Contents/MacOS/
	@mkdir -p $(APP)/Contents/MacOS/assets && cp -r assets/audio assets/voices $(APP)/Contents/MacOS/assets/
	open $(APP)

# ---------------------------------------------------------------------------
# Clarevoyance: Solstice
# ---------------------------------------------------------------------------

build/obj/%.o: src/%.cpp $(SOL_HDR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) $(shell sdl2-config --cflags) -c $< -o $@

$(SOL_BIN): $(SOL_OBJ)
	$(CXX) $(SOL_OBJ) $(SDL2) $(GL_FLAGS) $(KEY_FLAGS) -o $@

build-solstice: $(SOL_BIN)

solstice: $(SOL_BIN)
	./$(SOL_BIN)

# The bot plays every chapter, without a window. Each chapter is its own test, so
# `make -j4 test-solstice` runs them side by side. Fails if one cannot be finished.
SOL_CHAPTERS := 0 1 2 3 4 5 6 7 8 9 10 11 12 13
SOL_PLACES := woods glade camp library fair attic under market whale well home reverse woods+ fair+ attic+ whale+ well+ home+ reverse+ cafe photo hifi bakery optic toys dojo laundry ramen hair tearoom arcade cinema square museum stalls lobby corridor party flat buffet roof park beach pier outskirts beach-g optic-g day1 day2 day3 day4 day5 day7 day8   # +: later in the story; -g: Deborah has her glasses
SOL_SIDES := 1 5 8 9 10 11
SOL_LATER := threads=8;twins=1;truth=1;mochi=2;skiv=1;raced=1;bells=1;hiri=1;slabs=1;flake=1;voice=1;
.PHONY: speed balance
# how hard each fight is, for four kinds of players (scripts/balance.py)
pacing: $(SOL_BIN)
	@python3 scripts/pacing.py --places

balance: $(SOL_BIN)
	python3 scripts/balance.py $(ARGS)
# Where the time of a picture goes, place by place, in milliseconds (ARGS="--only 7,8"): 16.7 is 60 pictures a second. Alone on the computer, or the numbers are wrong
speed: $(SOL_BIN)
	python3 scripts/speed.py $(ARGS)
test-solstice: $(SOL_CHAPTERS:%=test-solstice-%) test-end-solstice-1 test-end-solstice-2 test-end-solstice-3 test-places-solstice test-side-solstice test-door-solstice test-telly-solstice test-mill-solstice test-life-solstice test-years-solstice test-third-solstice test-late-solstice test-crown-solstice test-memory-solstice test-sound-solstice test-cat-solstice test-beside-solstice test-marks-solstice
	@echo "Solstice: every chapter can be finished"

# The duel with Desiris is meant to be lost a few times: what is tested is that it ends.
SOL_LONG_4 := 560    # the way home, then the journey on the whale
SOL_LONG_7 := 1200
SOL_LONG_9 := 700
SOL_LONG_12 := 620   # the gallery, then the King three times
SOL_SIDE_LONG_9 := 700
test-solstice-%: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/$*
	@SOL_BOT=1 SOL_ONE=1 SOL_CHAPTER=$* SOL_SHOTS=$(TEST_DIR)/solstice/$* SOL_TIME=$(or $(SOL_LONG_$*),400) SOL_EVERY=20 ./$(SOL_BIN) > $(TEST_DIR)/solstice/$*.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/$*.log
	@grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/$*.log && ! grep "too many sheets" $(TEST_DIR)/solstice/$*.log

# Whoever leaves in the middle of a chapter comes back to the same moment: from every landmark that the bot met, the story goes on.
test-marks-solstice: $(SOL_CHAPTERS:%=test-marks-solstice-%)
test-marks-solstice-%: test-solstice-%
	@scripts/test_marks.sh ./$(SOL_BIN) $(TEST_DIR)/solstice/marks-$* 1 $(TEST_DIR)/solstice/$*.log

# The demo, with its own files only: every chapter ends, every place can be visited, and nothing is asked for that it does not have.
DEMO_CHAPTERS := 0 1 2 3 4
DEMO_PLACES   := woods glade camp library market whale home
DEMO_RUN      = cd $(DEMO) && SOL_BOT=1 SOL_EVERY=20 SOL_W=640
DEMO_BAD      := missing\|story:\|world:\|too many sheets\|no statues
test-demo-solstice: $(DEMO_CHAPTERS:%=test-demo-chapter-%) $(DEMO_PLACES:%=test-demo-place-%)
	@echo "The demo can be finished"
demo-files: $(SOL_BIN)
	@python3 scripts/make_demo.py $(DEMO)
test-demo-chapter-%: demo-files
	@mkdir -p $(DEMO)/test/$*
	@$(DEMO_RUN) SOL_SIDE=$(if $(filter 1,$*),1) SOL_ONE=1 SOL_CHAPTER=$* SOL_SHOTS=test/$* SOL_TIME=600 $(CURDIR)/$(SOL_BIN) > test/$*.log 2>&1
	@tail -1 $(DEMO)/test/$*.log
	@grep -q "finished=1 gl=0" $(DEMO)/test/$*.log && ! grep "$(DEMO_BAD)" $(DEMO)/test/$*.log
test-demo-place-%: demo-files
	@mkdir -p $(DEMO)/test/$*
	@$(DEMO_RUN) SOL_PLACE=$* SOL_SHOTS=test/$* SOL_TIME=400 $(CURDIR)/$(SOL_BIN) > test/$*.log 2>&1
	@tail -1 $(DEMO)/test/$*.log
	@grep -q "finished=1 gl=0" $(DEMO)/test/$*.log && ! grep "$(DEMO_BAD)\|cannot reach" $(DEMO)/test/$*.log

# Every noise at every edge of the screen: none may leave the game silent.
test-sound-solstice: tests/sound/sound_solstice.cpp src/stage/synth.cpp src/stage/synth.h src/stage/songs.h src/stage/midi.h
	@mkdir -p $(TEST_DIR)
	@$(CXX) -std=c++17 -O1 -w tests/sound/sound_solstice.cpp src/stage/synth.cpp $(shell sdl2-config --cflags --libs) -o $(TEST_DIR)/sound_solstice
	@$(TEST_DIR)/sound_solstice

# Out by the door of the Haberdasher every time: what was refused is never shown again at once, and the
# last scene, with all fourteen things in it, comes only to whoever has never taken any.
# The game over after the White City: she stands still until the thread breaks, the ward is shown, then the main menu: the saved place is gone, and one begins the same chapter again.
test-late-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/late
	@SOL_BOT=4 SOL_SEED=1 SOL_CHAPTER=9 SOL_MARK="9 fight 1 0 0 0 0 0" SOL_VARS="giveup=1;" SOL_PRESS="142 s" SOL_SHOTS=$(TEST_DIR)/solstice/late SOL_TIME=148 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/late.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/late.log
	@grep -q "^NOTE over" $(TEST_DIR)/solstice/late.log && test $$(grep -c "^VOICE doctor" $(TEST_DIR)/solstice/late.log) = 2 && grep -q "^END.*ch=9 mode=1.*gl=0" $(TEST_DIR)/solstice/late.log && ! grep -q "^END.*op=fight" $(TEST_DIR)/solstice/late.log && ! grep -q "sheet\|missing" $(TEST_DIR)/solstice/late.log

# The mill of the great field: in by its arch, the ear between the stones, up to the balcony, and on to the bridge.
# A whole life in the White City (docs/specs/a-whole-life.md): the bot sleeps there, lives the eight mornings and comes
# out old; then, at the very end, whoever has lived all that may turn round.
test-life-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/life
	@SOL_BOT=1 SOL_CHAPTER=8 SOL_VARS="longlife=1;" SOL_NEXT=9 SOL_SHOTS=$(TEST_DIR)/solstice/life SOL_TIME=1500 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/life.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/life.log
	@grep -q "lived=1" $(TEST_DIR)/solstice/life.log && ! grep -q "^story:\|^LOST\|has no face\|too many sheets" $(TEST_DIR)/solstice/life.log

test-third-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/third
	@SOL_BOT=1 SOL_CHAPTER=13 SOL_VARS="lived=1;third=1;" SOL_SHOTS=$(TEST_DIR)/solstice/third SOL_TIME=200 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/third.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/third.log
	@grep -q "finished=1" $(TEST_DIR)/solstice/third.log && ! grep -q "^story:\|^LOST" $(TEST_DIR)/solstice/third.log

# The television of the hifi shop: somebody plays this very game there, loses each time, never to get past anybody, and one goes back to the shop
test-telly-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/telly
	@SOL_BOT=1 SOL_PLACE=hifi SOL_VARS="watch=420;" SOL_SHOTS=$(TEST_DIR)/solstice/telly SOL_TIME=460 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/telly.log 2>&1
	@grep "RELAY" $(TEST_DIR)/solstice/telly.log; tail -1 $(TEST_DIR)/solstice/telly.log
	@grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/telly.log && test `grep -c "RELAY try" $(TEST_DIR)/solstice/telly.log` -ge 4 && ! grep -q "^story:\|^LOST\|got past\|too many sheets" $(TEST_DIR)/solstice/telly.log

test-mill-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/mill
	@SOL_BOT=1 SOL_CHAPTER=9 SOL_VARS="tryarch=1;" SOL_SHOTS=$(TEST_DIR)/solstice/mill SOL_TIME=200 SOL_NEXT=6 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/mill.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/mill.log
	@grep -q "MARK 9 set 1 .*f_mill=1.*f_turn=1.*f_up=1" $(TEST_DIR)/solstice/mill.log && ! grep -q "^story:\|^LOST" $(TEST_DIR)/solstice/mill.log

# Mochi at her side (catsees.cpp): he sits in the duels and says what he notices after a defeat, and with him there is still room for the drawings of everybody.
test-beside-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/beside5 $(TEST_DIR)/solstice/beside10
	@SOL_BOT=4 SOL_ONE=1 SOL_CHAPTER=5 SOL_MARK="5 fight 1 0 0 0 0 0" SOL_VARS="catgoes=1;" SOL_SHOTS=$(TEST_DIR)/solstice/beside5 SOL_TIME=20 SOL_EVERY=10 ./$(SOL_BIN) > $(TEST_DIR)/solstice/beside5.log 2>&1
	@SOL_BOT=1 SOL_ONE=1 SOL_CHAPTER=10 SOL_VARS="catgoes=1;" SOL_SHOTS=$(TEST_DIR)/solstice/beside10 SOL_TIME=500 SOL_EVERY=20 ./$(SOL_BIN) > $(TEST_DIR)/solstice/beside10.log 2>&1
	@grep -h "CATSEES\|^END" $(TEST_DIR)/solstice/beside5.log $(TEST_DIR)/solstice/beside10.log
	@grep -q "CATSEES ch=5" $(TEST_DIR)/solstice/beside5.log && grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/beside10.log && ! grep "too many sheets" $(TEST_DIR)/solstice/beside10.log

# The secret of the cat: the bot makes peace with him by standing still; then the whole game of the cat, from the bell in the dungeon to his ending (chapters 0 to 4)
test-cat-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/cat
	@SOL_BOT=1 SOL_ONE=1 SOL_CHAPTER=3 SOL_MARK="3 set 1 0 0 0 0 0" SOL_VARS="still=1;" SOL_SHOTS=$(TEST_DIR)/solstice/cat SOL_TIME=300 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/peace.log 2>&1
	@grep -q "^CAT spared" $(TEST_DIR)/solstice/peace.log
	@SOL_BOT=1 SOL_CHAPTER=0 SOL_VARS="bell=1;" SOL_SHOTS=$(TEST_DIR)/solstice/cat SOL_TIME=1800 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/cat.log 2>&1
	@grep "^CAT" $(TEST_DIR)/solstice/cat.log | tail -1
	@grep -q "^CAT home" $(TEST_DIR)/solstice/cat.log && ! grep -q "^MEMORY.*iscat" $(TEST_DIR)/solstice/cat.log && ! grep -q "too many sheets\|no label" $(TEST_DIR)/solstice/cat.log

test-door-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/door
	@SOL_BOT=1 SOL_CHAPTER=9 SOL_VARS="refuse=1;" SOL_SHOTS=$(TEST_DIR)/solstice/door SOL_TIME=1500 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/door.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/door.log
	@grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/door.log && test $$(grep -c "^LEAVES" $(TEST_DIR)/solstice/door.log) = 3 && test $$(grep -c "^SHOWS" $(TEST_DIR)/solstice/door.log) = 16
	@awk '/^GIFT/ { k = $$0; sub(/^GIFT ch=[0-9]+ /, "", k); r = int(n++ / 3); if (k in at && at[k] == r - 1) { print "shown again: " k; exit 1 } at[k] = r }' $(TEST_DIR)/solstice/door.log

# A chapter played again goes back to before it: what was learnt since is forgotten, what was learnt before and what is hers is not.
test-memory-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/memory
	@SOL_BOT=1 SOL_CHAPTER=9 SOL_VARS="before=1;@before=3;after=1;@after=10;rope=1;slabs=1;t_x=1;gift9=2;" SOL_SHOTS=$(TEST_DIR)/solstice/memory SOL_TIME=2 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > $(TEST_DIR)/solstice/memory.log 2>&1
	@grep "^MEMORY" $(TEST_DIR)/solstice/memory.log
	@grep "^MEMORY" $(TEST_DIR)/solstice/memory.log | tr ' ;' '\n\n' > $(TEST_DIR)/solstice/memory.txt; for v in before=1 t_x=1 gift9=2; do grep -qx "$$v" $(TEST_DIR)/solstice/memory.txt || { echo "forgot $$v"; exit 1; }; done; for v in after=1 rope=1 slabs=1; do ! grep -qx "$$v" $(TEST_DIR)/solstice/memory.txt || { echo "still knows $$v"; exit 1; }; done

# After the end: the credits, the title, and the story from the start, by each of the last roads.
test-places-solstice: $(SOL_PLACES:%=test-place-solstice-%)

# A visitor who talks to everybody, solves everything, wins every game and looks
# for every loose end of one side place; fails if something cannot be reached.
test-place-solstice-%: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/place-$*
	@SOL_BOT=1 SOL_PLACE=$(subst -g,,$(subst +,,$*)) SOL_VARS="$(if $(findstring +,$*),$(SOL_LATER))$(if $(findstring -g,$*),sees=1;)" SOL_SHOTS=$(TEST_DIR)/solstice/place-$* SOL_TIME=400 SOL_EVERY=15 SOL_W=640 ./$(SOL_BIN) > $(TEST_DIR)/solstice/place-$*.log 2>&1
	@grep "^PLACE\|^GAME\|story:\|world:" $(TEST_DIR)/solstice/place-$*.log; tail -1 $(TEST_DIR)/solstice/place-$*.log
	@grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/place-$*.log && ! grep -q "cannot reach\|GAME lost\|story:\|world:\|too many sheets" $(TEST_DIR)/solstice/place-$*.log

# The same town in later years (a whole life, life.txt): everybody is spoken to and every door tried, three years later, ten, and thirty.
SOL_TOWN := corridor lobby stalls square park beach pier roof buffet dojo museum tearoom cinema arcade party cafe photo hifi bakery optic toys laundry ramen hair
test-years-solstice: $(foreach y,1 2 3 4 5 7,$(SOL_TOWN:%=test-year-solstice-$(y)@%))
test-year-solstice-%: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/years
	@SOL_BOT=1 SOL_PLACE=$(word 2,$(subst @, ,$*)) SOL_VARS="life=$(word 1,$(subst @, ,$*));age=$(if $(filter 7@%,$*),3,$(if $(filter 4@% 5@%,$*),2,1));eve=1;woke=1;told=1;lesson=1;ate=1;has_id_a=1;has_id_b=1;$(if $(filter-out 1@% 2@%,$*),$(shell awk '/^.life==3 let/{printf "%s=%s;",$$3,$$4}' src/levels/solstice/world.txt))" SOL_SHOTS=$(TEST_DIR)/solstice/years SOL_TIME=300 SOL_EVERY=9999 SOL_W=320 ./$(SOL_BIN) > "$(TEST_DIR)/solstice/years/$*.log" 2>&1
	@grep -q "finished=1 gl=0" "$(TEST_DIR)/solstice/years/$*.log" && ! grep "cannot reach\|has no face\|story:\|world:\|too many sheets" "$(TEST_DIR)/solstice/years/$*.log"

SOL_SIDE_LONG_8 := 800   # there are many doors in the White City
# Through every gate of a chapter, back again, and on to the end of it.
SOL_GATES_1 := 2
SOL_GATES_5 := 2
SOL_GATES_8 := 14   # ten shops, the square twice (once to look, once on her way out of the town), and the two of the lake, before the end
SOL_GATES_9 := 1
SOL_GATES_10 := 2
SOL_GATES_11 := 1
test-side-solstice: $(SOL_SIDES:%=test-side-solstice-%)
test-side-solstice-%: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/side$*
	@SOL_BOT=1 SOL_SIDE=1 SOL_ONE=1 SOL_CHAPTER=$* SOL_SHOTS=$(TEST_DIR)/solstice/side$* SOL_TIME=$(or $(firstword $(SOL_SIDE_LONG_$*)),400) SOL_EVERY=20 ./$(SOL_BIN) > $(TEST_DIR)/solstice/side$*.log 2>&1
	@grep "^SIDE" $(TEST_DIR)/solstice/side$*.log; tail -1 $(TEST_DIR)/solstice/side$*.log
	@! grep "too many sheets" $(TEST_DIR)/solstice/side$*.log
	@grep -q "finished=1 gl=0" $(TEST_DIR)/solstice/side$*.log && test `grep -c "^SIDE" $(TEST_DIR)/solstice/side$*.log` = $(SOL_GATES_$*)

test-end-solstice-%: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/after$*
	@SOL_BOT=1 SOL_AFTER=$* SOL_CHAPTER=13 SOL_SHOTS=$(TEST_DIR)/solstice/after$* SOL_TIME=300 SOL_EVERY=5 ./$(SOL_BIN) > $(TEST_DIR)/solstice/after$*.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/after$*.log
	@grep -q "again=1 finished=1 gl=0" $(TEST_DIR)/solstice/after$*.log

# What follows the credits is played to its last picture, and then comes the title.
test-crown-solstice: $(SOL_BIN)
	@mkdir -p $(TEST_DIR)/solstice/crown
	@SOL_BOT=1 SOL_AFTER=1 SOL_EPILOGUE=1 SOL_CHAPTER=13 SOL_SHOTS=$(TEST_DIR)/solstice/crown SOL_TIME=75 SOL_EVERY=10 ./$(SOL_BIN) > $(TEST_DIR)/solstice/crown.log 2>&1
	@tail -1 $(TEST_DIR)/solstice/crown.log
	@grep -q "END .* mode=0 .* op=thetitle .* gl=0" $(TEST_DIR)/solstice/crown.log && ! grep -q "missing\|no face\|too many" $(TEST_DIR)/solstice/crown.log

# Redraw the faces of the dialogues, lit (needs Chrome, Pillow, numpy and scipy), and the index of their expressions.
faces: build/carve
	python3 tools/faces/relief.py
	python3 tools/faces/lips.py

# Draw the great techniques again (arc_<name>_a.png, _b.png).
# Hands are posed 3D hands lit by the power they hold (tools/faces/lit: carve.cpp says where the form is, light.py draws it
# in four flat tones and ink). Needs numpy, Pillow, scipy and Chrome. About ten minutes.
LIT = PYTHONPATH=../../tools/faces:../../tools/faces/lit:../../tools/faces/lit/second CARVE=../carve python3 ../../tools/faces/lit
build/carve: tools/faces/lit/carve.cpp
	@mkdir -p build
	$(CXX) -O2 -std=c++17 $< -o $@
arcana: build/carve
	@mkdir -p build/arcana
	cd build/arcana && $(LIT)/first/poses.py hiri_a hiri_b king_a king_b king_c amblico_a amblico_b
	cd build/arcana && $(LIT)/second/cast.py clare_a clare_b twins_a twins_b man_a man_b man_c man_d
	cd build/arcana && K=2 $(LIT)/first/flake.py
	cd build/arcana && K=2 $(LIT)/first/laid.py
	cd build/arcana && K=2 FURY=1 $(LIT)/first/flake.py && K=2 $(LIT)/first/mad.py mad_a mad_b
	for s in a b c d e f g; do for n in desiris fury laid; do cp build/arcana/$${n}_$$s.png art/solstice/arc_$${n}_$$s.png; done; done
	for n in hiri king amblico clare twins man mad; do for s in a b; do cp build/arcana/$${n}_$$s.png art/solstice/arc_$${n}_$$s.png; done; done
	cd build/arcana && $(LIT)/first/poses.py king_d && cp king_d.png ../../art/solstice/arc_read_b.png && cp king_a.png ../../art/solstice/arc_read_a.png
	for s in c d; do for n in man; do cp build/arcana/$${n}_$$s.png art/solstice/arc_$${n}_$$s.png; done; done
	python3 tools/faces/wake.py art/solstice
	python3 tools/faces/mirror.py art/solstice
	python3 tools/faces/heir.py art/solstice
	python3 tools/faces/fallen.py art/solstice
	python3 tools/faces/lastking.py art/solstice
	cd tools/faces && python3 poppet.py ../../art/solstice
	python3 tools/faces/breaks.py build/arcana && for s in a b c d; do cp build/arcana/seam_$$s.png art/solstice/arc_seam_$$s.png; done

# Carve the statues of the White City again (tools/statues).
statues: tools/statues/statues.cpp
	@mkdir -p build
	$(CXX) -std=c++17 -O3 -ffast-math -o build/statues $< && ./build/statues art/solstice/statues.bin

# Repaint every character sheet from its 3D model (tools/bake).
# the voices of the White City; MODELS is the folder of the two Piper models (see make_voices.py), VPY a python that has piper-tts and numpy
VPY ?= python3
voices:
	$(VPY) tools/voices/make_voices.py $(MODELS) art/solstice

# The achievements of the Steam version: words, pictures, and the check that the game knows the same ones
feats: build-solstice
	python3 tools/steam/feats.py

bake: tools/bake/bake.cpp
	@mkdir -p build
	$(CXX) -std=c++17 -O3 -ffast-math -Wno-deprecated -o build/bake $< && ./build/bake art/solstice
	python3 scripts/opt_png.py art/solstice

# ---------------------------------------------------------------------------
# WebAssembly
# ---------------------------------------------------------------------------

build-wasm: $(SRC) $(wildcard src/engine/*.h) $(wildcard src/game/*.h) web/pre.js web/shell.html
	@mkdir -p $(WASM_OUT)
	bash -c '$(EMSDK_ENV) && emcc $(WASM_FLAGS) $(SRC) -o $(WASM_OUT)/stress.html'

build/obj-wasm/%.o: src/%.cpp $(SOL_HDR)
	@mkdir -p $(dir $@)
	bash -c '$(EMSDK_ENV) && emcc $(SOL_WCXX) -c $< -o $@'

# The whole game is the page of Dobuki TV (tv/solstice.html), which nothing on the site links to: what anybody finds at solstice.html is the demo.
$(SOL_WEB)/solstice.html: $(SOL_WOBJ) web/solstice.html web/pre.js $(wildcard art/solstice/*) $(wildcard src/levels/solstice/*)
	@mkdir -p $(SOL_WEB)
	bash -c '$(EMSDK_ENV) && $${EMSDK_PYTHON:-python3} $$(dirname $$(which emcc))/tools/file_packager.py $(SOL_WEB)/solstice.drawings.data --preload art/solstice/face_* art/solstice/arc_* --js-output=build/obj-wasm/drawings.js'
	bash -c '$(EMSDK_ENV) && $${EMSDK_PYTHON:-python3} $$(dirname $$(which emcc))/tools/file_packager.py $(SOL_WEB)/solstice.town.data --preload $(foreach g,$(TOWN),$(wildcard art/solstice/$(g))) --js-output=build/obj-wasm/town.js'
	bash -c '$(EMSDK_ENV) && emcc $(SOL_WASM) $(SOL_WOBJ) -o $@'

build-solstice-wasm: $(SOL_WEB)/solstice.html
	python3 scripts/check_size.py $(PAGES_MAX) $(SOL_WEB)
	python3 scripts/check_packed.py art/solstice src/levels/solstice $(SOL_WEB)/solstice.js

# The free demo: the same program, fewer files (scripts/make_demo.py). It is a page of its own (solstice.html); index.html is the same
# page for itch.io, without the arrow that goes back to our site: there, zip the folder.
DEMO     := build/demo
DEMO_WEB := $(DEMO)/web
build-demo-solstice: $(SOL_WOBJ)
	python3 scripts/make_demo.py $(DEMO)
	@mkdir -p $(DEMO_WEB)
	sed -e 's/<title>.*<.title>/<title>Clarevoyance: Solstice (demo)<\/title>/' -e '/name="robots"/d' web/solstice.html > $(DEMO)/page.html
	bash -c '$(EMSDK_ENV) && emcc $(SOL_WCXX) -sMIN_WEBGL_VERSION=2 -sMAX_WEBGL_VERSION=2 -sINITIAL_MEMORY=268435456 -sALLOW_MEMORY_GROWTH=1 -sSTACK_SIZE=1048576 --preload-file $(DEMO)/art@art --preload-file $(DEMO)/src@src --shell-file $(DEMO)/page.html --pre-js web/pre.js $(SOL_WOBJ) -o $(DEMO_WEB)/solstice.html'
	sed -E 's/<a [^>]*id="?back[^>]*>[^<]*<.a>//' $(DEMO_WEB)/solstice.html > $(DEMO_WEB)/index.html
	! grep -q 'id="*back' $(DEMO_WEB)/index.html
	python3 scripts/check_size.py $(PAGES_MAX) $(DEMO_WEB)

# Both, where the site has them: the demo at solstice.html, the whole game at tv/solstice.html
build-site-solstice: build-solstice-wasm build-demo-solstice
	cp $(DEMO_WEB)/solstice.* $(WASM_OUT)/

run-wasm: build-wasm
	bash -c '$(EMSDK_ENV) && emrun $(WASM_OUT)/stress.html'

deploy: build-wasm build-site-solstice
	@mkdir -p docs-web/tv
	rm -f docs-web/solstice.* docs-web/tv/solstice.*
	cp $(WASM_OUT)/stress.html  docs-web/stress.html
	cp $(WASM_OUT)/stress.js    docs-web/stress.js
	cp $(WASM_OUT)/stress.wasm  docs-web/stress.wasm
	cp $(WASM_OUT)/stress.data  docs-web/stress.data
	cp $(WASM_OUT)/solstice.*   docs-web/
	cp $(SOL_WEB)/solstice.*    docs-web/tv/
	cp web/landing.html         docs-web/index.html
	@echo "Built to docs-web/ — commit and push to deploy"

# ---------------------------------------------------------------------------
# Tests
# ---------------------------------------------------------------------------

$(IMGDIFF): tools/imgdiff.c src/engine/third_party/stb_image.h
	clang -O2 -Isrc/engine -o $@ $< -lm

# Unit tests: pure CPU (json parser, event system, determinism replay, scene
# loading). Compiles the game layer only — no GL, no SDL, no window needed.
# One object per file, so that `make -j4 test-unit` compiles side by side and only what changed.
UNIT_OBJ := $(patsubst %.cpp,build/unit/%.o,$(TEST_SRC) $(GAME_SRC) src/solstice/sim.cpp src/solstice/catpeace.cpp src/solstice/catspell.cpp)
build/unit/%.o: %.cpp $(wildcard src/solstice/*.h) $(wildcard src/stage/*.h) $(wildcard tests/*.h) $(wildcard src/game/*.h) $(wildcard src/engine/*.h)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(TEST_UNIT): $(UNIT_OBJ)
	$(CXX) $(CXXFLAGS) $(UNIT_OBJ) -o $@

# Four processes side by side, each with a share of the tests; all of them always run, and one that fails fails the target.
UNIT_PARTS := 0 1 2 3
test-unit: $(TEST_UNIT)
	@d=$$(mktemp -d); for k in $(UNIT_PARTS); do (SOL_PART=$$k/4 ./$(TEST_UNIT) > $$d/$$k 2>&1; echo $$? > $$d/$$k.rc) & done; wait; bad=0; for k in $(UNIT_PARTS); do cat $$d/$$k; [ "$$(cat $$d/$$k.rc)" = 0 ] || bad=1; done; exit $$bad

test: build $(IMGDIFF)
	@mkdir -p $(TEST_DIR)
	@echo "--- Desktop test ($(TEST_FRAMES) frames, t=$(TEST_TIME)) ---"
	CV_TEST_FRAMES=$(TEST_FRAMES) CV_FIXED_TIME=$(TEST_TIME) CV_SCREENSHOT=1 \
	    $(BIN) 2>&1 | tee $(TEST_DIR)/desktop.log
	@if grep -q "CV_GLERROR" $(TEST_DIR)/desktop.log; then \
	    echo "FAIL: GL errors detected"; exit 1; fi
	@if grep -q "CV_BLANK" $(TEST_DIR)/desktop.log; then \
	    echo "FAIL: blank framebuffer"; exit 1; fi
	@bash scripts/extract_shot.sh $(TEST_DIR)/desktop.log $(TEST_DIR)/desktop.png
	@echo "Desktop test PASSED"

test-wasm: build-wasm
	@mkdir -p $(TEST_DIR)
	@echo "--- Web test ($(TEST_FRAMES) frames, t=$(TEST_TIME)) ---"
	bash -c '$(EMSDK_ENV) && emrun --kill-exit --timeout 60 \
	    --browser "$(CHROME)" \
	    --browser_args="--user-data-dir=/tmp/cv-emrun-profile --no-first-run --disable-background-timer-throttling --disable-backgrounding-occluded-windows --disable-renderer-backgrounding" \
	    "$(WASM_OUT)/stress.html?CV_TEST_FRAMES=$(TEST_FRAMES)&CV_FIXED_TIME=$(TEST_TIME)&CV_SCREENSHOT=1" \
	    2>&1 | tee $(TEST_DIR)/web.log'
	@if grep -q "CV_GLERROR" $(TEST_DIR)/web.log; then \
	    echo "FAIL: GL errors detected (web)"; exit 1; fi
	@if grep -q "CV_BLANK" $(TEST_DIR)/web.log; then \
	    echo "FAIL: blank framebuffer (web)"; exit 1; fi
	@bash scripts/extract_shot.sh $(TEST_DIR)/web.log $(TEST_DIR)/web.png
	@echo "Web test PASSED"

test-parity: $(TEST_DIR)/desktop.png $(TEST_DIR)/web.png $(IMGDIFF)
	@echo "--- Parity diff: desktop vs web ---"
	$(IMGDIFF) $(TEST_DIR)/desktop.png $(TEST_DIR)/web.png

clean:
	rm -rf build tools/imgdiff
