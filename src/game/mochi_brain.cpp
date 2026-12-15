// mochi_brain.cpp — see mochi_brain.h.
#include "mochi_brain.h"
#include "json.h"
#include "mochi.h"

#include <cstdio>
#include <cstdlib>
#include <deque>
#include <iostream>

#if !defined(__EMSCRIPTEN__)
#include <mutex>
#include <thread>
#endif

namespace cv {

namespace {

// --- Offline: words matched by hand, lines from the grammar ----------------------------
class OfflineBrain : public MochiBrain {
public:
    OfflineBrain(const Scene* scene, const SimState* state) : scene_(scene), state_(state) {}

    void ask(const std::string& words, const std::string&) override {
        ++asks_;
        MochiOrder o = parseWhisper(words);
        if (o.tool.empty()) {
            push(BrainEvent::Text, mochiChat(*scene_, *state_, words, seed()));
            events_.push_back(BrainEvent{});
            return;
        }
        o.callId = "w" + std::to_string(asks_);
        BrainEvent e;
        e.kind = BrainEvent::Order;
        e.order = o;
        events_.push_back(e);
    }
    void result(const MochiResult& r) override {
        push(BrainEvent::Text, mochiLine(*scene_, *state_, r, seed()));
        events_.push_back(BrainEvent{});
    }
    void cancel() override { events_.clear(); }
    bool poll(BrainEvent& e) override {
        if (events_.empty()) return false;
        e = events_.front();
        events_.pop_front();
        return true;
    }
    std::string name() const override { return "offline words"; }

private:
    uint64_t seed() const { return state_->clock.tick * 31u + static_cast<uint64_t>(asks_); }
    void push(BrainEvent::Kind k, const std::string& text) {
        BrainEvent e;
        e.kind = k;
        e.text = text;
        events_.push_back(e);
    }
    const Scene* scene_;
    const SimState* state_;
    std::deque<BrainEvent> events_;
    int asks_ = 0;
};

#if !defined(__EMSCRIPTEN__)
// --- The Tryll Engine, through the bridge (stdin/stdout) ----------------------------------
class BridgeBrain : public MochiBrain {
public:
    BridgeBrain(const Scene* scene, const SimState* state) : offline_(scene, state) {
        std::thread([this]() { readLoop(); }).detach();
        send("{\"type\":\"hello\"}");
    }

    void ask(const std::string& words, const std::string& situation) override {
        ++askId_;
        if (!ready_) {
            // Still waking up (loading the model): Mochi answers with the old words.
            usingOffline_ = true;
            offline_.ask(words, situation);
            return;
        }
        usingOffline_ = false;
        std::string line = "{\"type\":\"ask\",\"id\":" + std::to_string(askId_) + ",\"text\":";
        detail::appendEscaped(line, words);
        line += ",\"situation\":";
        detail::appendEscaped(line, situation);
        send(line + "}");
    }
    void result(const MochiResult& r) override {
        if (usingOffline_ || r.callId.empty() || r.callId[0] == 'w') { offline_.result(r); return; }
        std::string line = "{\"type\":\"result\",\"call\":";
        detail::appendEscaped(line, r.callId);
        line += ",\"text\":";
        detail::appendEscaped(line, r.text);
        send(line + "}");
    }
    void cancel() override {
        ++askId_;   // answers to the old ask are dropped
        send("{\"type\":\"cancel\"}");
        offline_.cancel();
    }
    bool poll(BrainEvent& e) override {
        if (offline_.poll(e)) return true;
        std::lock_guard<std::mutex> lock(mu_);
        while (!events_.empty()) {
            auto p = events_.front();
            events_.pop_front();
            // Status always; the rest only for the current ask.
            if (p.second.kind != BrainEvent::Status && p.first != 0 && p.first != askId_) continue;
            e = p.second;
            return true;
        }
        return false;
    }
    std::string name() const override { return ready_ ? "Tryll Engine" : "Tryll Engine (waking)"; }
    bool live() const override { return ready_; }
    void askAnimal(const std::string& animal, const std::string& situation) override {
        if (!ready_) return;
        ++askId_;
        usingOffline_ = false;
        std::string line = "{\"type\":\"animal\",\"id\":" + std::to_string(askId_) + ",\"animal\":";
        detail::appendEscaped(line, animal);
        line += ",\"situation\":";
        detail::appendEscaped(line, situation);
        send(line + "}");
    }

private:
    static void send(const std::string& line) {
        std::fputs(("@mochi " + line + "\n").c_str(), stdout);
        std::fflush(stdout);
    }
    void readLoop() {
        std::string line;
        while (std::getline(std::cin, line)) {
            if (!line.empty() && line.back() == '\r') line.pop_back();
            JsonValue v;
            std::string err;
            if (!JsonParser::parse(line, v, err) || !v.isObject()) continue;
            const JsonValue* t = v.find("type");
            const std::string type = t ? t->string() : "";
            const JsonValue* idv = v.find("id");
            const int id = idv ? static_cast<int>(idv->number()) : 0;
            auto field = [&](const char* k) { const JsonValue* f = v.find(k); return f ? f->string() : std::string(); };
            BrainEvent e;
            if (type == "status") {
                e.kind = BrainEvent::Status;
                e.text = field("text");
                if (v.find("ready")) ready_ = v.find("ready")->boolean();
            } else if (type == "tool") {
                e.kind = BrainEvent::Order;
                e.order.tool = field("name");
                e.order.callId = field("call");
                JsonValue args;
                std::string aerr;
                if (JsonParser::parse(field("args"), args, aerr) && args.isObject())
                    for (const auto& kv : args.obj)
                        if (kv.second.type == JsonValue::Type::String) { e.order.arg = kv.second.strVal; break; }
            } else if (type == "text") {
                e.kind = BrainEvent::Text;
                e.text = field("text");
                e.delta = v.find("delta") && v.find("delta")->boolean();
            } else if (type == "done") {
                e.kind = BrainEvent::Done;
            } else {
                continue;
            }
            std::lock_guard<std::mutex> lock(mu_);
            events_.push_back({id, e});
        }
    }

    OfflineBrain offline_;
    std::mutex mu_;
    std::deque<std::pair<int, BrainEvent>> events_;
    volatile bool ready_ = false;
    bool usingOffline_ = false;
    int askId_ = 0;
};
#endif

} // namespace

std::unique_ptr<MochiBrain> makeOfflineBrain(const Scene* scene, const SimState* state) {
    return std::unique_ptr<MochiBrain>(new OfflineBrain(scene, state));
}

std::unique_ptr<MochiBrain> makeBridgeBrain(const Scene* scene, const SimState* state) {
#if !defined(__EMSCRIPTEN__)
    const char* v = std::getenv("CV_MOCHI_BRIDGE");
    if (v && std::atoi(v) != 0) return std::unique_ptr<MochiBrain>(new BridgeBrain(scene, state));
#else
    (void)scene; (void)state;
#endif
    return nullptr;
}

} // namespace cv
