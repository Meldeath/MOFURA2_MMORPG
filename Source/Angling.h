#pragma once
#include "FishBook.h"
namespace angling {
struct Input {
    bool press = false, held = false;
    int steer = 0;
};
struct Session {
    enum Phase { Aim, Charging, Flight, Waiting, Bite, Fight, Landed, Missed } phase = Aim;
    enum Cause { OffCourse, TooSoon, TooLate, Broken, Loose, Escaped } cause = OffCourse;
    static constexpr int hz = 120, swing = 168, flightTime = 69;
    static constexpr int order[] = {1, 0, 2};
    static constexpr float bearings[] = {0, -.472f, .418f};
    bool active = false, paused = false, journal = false, dirty = false, press = false, personal = false,
         first = false;
    int spot = 0, lane = 1, page = 0, age = 0, ticks = 0, pulse = 0, slack = 0, attempt = 0, notice = 0;
    int mm = 0, reward = 0, hookTicks = 0;
    int steering = 0;
    float clock = 0, range = 0, accuracy = 0, tension = 0, progress = 0, splashAge = 2;
    double carry = 0;
    Journal book;
    int id() const { return spot * 3 + order[lane]; }
    int rank() const { return order[lane]; }
    int display() const { return journal ? page : id(); }
    bool idle() const { return phase == Aim || phase == Landed || phase == Missed; }
    float radius() const { return 2.33f - .43f * rank(); }
    int window() const { return 145 - 29 * rank(); }
    int delay() const { return 139 + (attempt * 73 + id() * 39) % 113; }
    float arc() const { return bearings[rank()]; }
    float power() const { return 1 - abs((age % (2 * swing)) / float(swing) - 1); }
    float castDistance() const { return 5 + power() * 16; }
    float depth(int index) const {
        return 9.18f + index * 4.16f + .67f * sin(.91f * attempt + spot * 1.38f + 1.13f * index);
    }
    V shoal(int index) const { return dir(bearings[index]) * depth(index); }
    V strikePoint() const { return dir(arc()) * range; }
    int period() const { return 225 - 27 * rank(); }
    int firstPull() const { return lane == 0 ? 1 : lane == 2 ? -1 : (attempt + id()) % 2 ? 1 : -1; }
    int pull() const { return age / period() % 2 ? -firstPull() : firstPull(); }
    bool surge() const { return age % period() >= period() - (52 + 7 * rank()); }
    bool warning() const { return !surge() && age % period() >= period() - (89 + 7 * rank()); }
    float hookQuality() const { return sat(1 - hookTicks / float(window())); }
    V hooked() const {
        float r = lerp(range, 2.64f, progress);
        float phaseTime = age / float(period());
        // Cross from the cast bearing toward the middle before alternating between the banks.
        float angle = -.46f * firstPull() * cos(phaseTime * pi);
        float a = phaseTime < 1 ? lerp(arc(), .46f * firstPull(), .5f - .5f * cos(pi * phaseTime)) : angle;
        V p = dir(a) * r;
        if (surge()) {
            float t = 1 - float(period() - age % period()) / (52 + 7 * rank());
            p.y = (.92f + .32f * rank()) * 4 * t * (1 - t);
        }
        return p;
    }
    void set(Phase next) {
        phase = next;
        age = slack = 0;
        press = false;
    }
    void prepare() {
        set(Aim);
        progress = tension = range = 0;
        steering = 0;
        personal = first = false;
        reward = mm = notice = 0;
        splashAge = 2;
    }
    void open(const Journal &records) {
        *this = {};
        book = records;
        active = true;
        prepare();
    }
    void visit(int area) {
        if (!idle() || area < 0 || area > 2)
            return;
        spot = area;
        lane = 1;
        prepare();
    }
    void turn(int delta) {
        if (!idle())
            return;
        lane = (lane + 3 + delta) % 3;
        prepare();
    }
    void toggleBook() {
        if (!idle() || paused)
            return;
        journal = !journal;
        page = id();
        notice = 0;
    }
    void selectPage() {
        if (!journal)
            return;
        journal = false;
        spot = page / 3;
        lane = order[page % 3];
        prepare();
    }
    bool purchase(int item) {
        if (!journal || !book.buy(item)) {
            notice = hz;
            return false;
        }
        dirty = true;
        notice = 0;
        return true;
    }
    void pause() {
        if (journal || phase == Landed || phase == Missed)
            return;
        paused = !paused;
        press = false;
    }
    template <class Emit> void fail(Cause what, Emit &emit) {
        cause = what;
        set(Missed);
        emit("unfold", .33f, .69f);
    }
    template <class Emit> void land(Emit &emit) {
        first = !book.fish[id()].best;
        float quality = .55f * accuracy + .34f * hookQuality() + .11f * sat(1.f - age / (20.f * hz));
        mm = int(round(maximum[id()] * (.61f + .39f * quality)));
        reward = 2 + rank() * 2 + int(accuracy > .8f) + int(hookQuality() > .74f) + int(first) * 2;
        personal = book.land(id(), mm, reward);
        dirty = true;
        set(Landed);
        emit("lakeSplash", .56f, .91f);
        emit(first ? "resonance" : "accept", .49f, 1.12f);
    }
    template <class Emit> void step(Input in, Emit &emit) {
        ++age;
        ++ticks;
        clock = ticks / float(hz);
        splashAge += 1.f / hz;
        if (pulse > 0)
            --pulse;
        if (notice > 0)
            --notice;
        if (journal) {
            press = false;
            return;
        }
        bool hit = press;
        press = false;
        switch (phase) {
        case Aim:
            if (hit) {
                if (!book.unlocked(id())) {
                    notice = 160;
                    emit("menu", .3f, .76f);
                    break;
                }
                set(Charging);
                emit("ratchet", .32f, 1.22f);
            }
            break;
        case Charging:
            if (!in.held) {
                range = castDistance();
                accuracy = 1 - abs(range - depth(rank())) / radius();
                set(Flight);
                emit("unfold", .46f, 1.2f);
            }
            break;
        case Flight:
            if (age >= flightTime) {
                emit("lakeSplash", .51f, 1.16f);
                splashAge = 0;
                if (accuracy < 0)
                    fail(OffCourse, emit);
                else
                    set(Waiting);
            }
            break;
        case Waiting:
            if (age == 56 || age == delay() - 38) {
                splashAge = 0;
                emit("lakeSplash", .21f, 1.55f);
            }
            if (hit)
                fail(TooSoon, emit);
            else if (age >= delay()) {
                set(Bite);
                splashAge = 0;
                emit("facet", .69f, 1.27f);
                emit("lakeSplash", .45f, 1.1f);
            }
            break;
        case Bite:
            if (hit) {
                hookTicks = age;
                tension = .42f;
                progress = .035f + .09f * accuracy + .065f * hookQuality();
                set(Fight);
                splashAge = 0;
                emit("ratchet", .58f, .95f);
            } else if (age >= window())
                fail(TooLate, emit);
            break;
        case Fight: {
            float dt = 1.f / hz;
            steering = in.steer;
            bool aligned = in.steer == pull(), wrong = in.steer == -pull();
            bool rush = surge();
            if (age % period() == period() - (89 + 7 * rank()))
                emit("comet", .39f, 1.24f);
            if (age % period() == period() - (52 + 7 * rank())) {
                emit("lakeSplash", .54f, 1.04f);
                splashAge = 0;
            }
            float force = .345f + .077f * rank() + .017f * spot;
            if (aligned)
                force *= .66f;
            if (wrong)
                force *= 1.34f;
            if (book.silk)
                force *= .79f;
            float drag = rush ? (.39f + rank() * .09f) * (aligned ? .56f : 1.f) : 0.f;
            tension = max(0.f, tension + dt * ((in.held ? force : -.65f) + drag));
            if (in.held && !pulse) {
                emit("lakeReel", .24f, 1.13f + tension * .23f);
                pulse = 24;
            }
            if (tension < .065f)
                ++slack;
            else
                slack = 0;
            float gain = (.294f - rank() * .047f - spot * .014f) *
                         (aligned ? 1.34f
                          : wrong ? .74f
                                  : 1.f) *
                         (book.spool ? 1.24f : 1.f);
            if (in.held && tension > .08f)
                progress += gain * dt * (rush ? .54f : 1.f);
            else
                progress = max(0.f, progress - dt * (rush ? .072f : .024f));
            if (tension >= 1)
                fail(Broken, emit);
            else if (slack > 104)
                fail(Loose, emit);
            else if (age >= hz * 32)
                fail(Escaped, emit);
            else if (progress >= 1)
                land(emit);
            break;
        }
        case Landed:
        case Missed:
            break;
        }
    }
    template <class Emit> void tick(float dt, Input in, Emit emit) {
        if (paused)
            return;
        press |= in.press;
        carry += double(dt) * hz;
        while (carry >= 1) {
            carry -= 1;
            step(in, emit);
        }
    }
    void retry() {
        ++attempt;
        prepare();
    }
    void render(Meshes &m, Scene &scene, float w, float h) const;
};
} // namespace angling
#include "AnglingWorld.inl"
