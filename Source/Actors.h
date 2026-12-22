#pragma once
#include "Adventure.h"
struct View {
    Adventure &g;
    Meshes &m;
    Scene scene{};
    float rotation = 0, photoFov = 54;
    bool photo = false;
    float boom=-1, cameraTime=-1, bossLift=0;
    V previousFocus{};
    void camera(float w, float h, bool creation) {
        auto &a = g.hero;
        float pitch = g.pitch;
        V focus = a.p + V{0, (g.riding ? 2.16f : 1.26f), 0};
        V r = dir(g.yaw + pi / 2), f = dir(g.yaw);
        float elapsed=clamp(g.clock-cameraTime,0.f,.125f);
        bool cut=creation||boom<0||dist(previousFocus,focus)>3.4f||photo;
        float lift=(!creation&&g.target>=0&&g.enemies[g.target].type==2)?1.24f:0;
        bossLift=lerp(bossLift,lift,cut?1.f:1-exp(-elapsed*8));
        focus.y+=bossLift;
        previousFocus=focus;
        cameraTime=g.clock;
        V eye = focus - f * (g.zoom * cos(pitch)) + V{0, g.zoom * sin(pitch), 0};
        float fov = photo ? photoFov : g.glide ? 63.f : 54.f;
        if (creation) {
            boom=-1;
            focus = land(0, 0) + V{0, 1.293f, 0};
            eye = focus + V{0, .296f, -4.83f};
            fov = 41;
        } else {
            V backwards=(eye-focus).unit();
            float limit=g.world.cameraLimit(focus,backwards,g.zoom);
            // Try a high angle before compressing the camera into the avatar.
            if(limit<1.55f){
                V above=(V{0,1,0}-f*.055f).unit();
                float high=g.world.cameraLimit(focus,above,min(3.6f,g.zoom));
                if(high>limit+.3f){backwards=above;limit=high;}
            }
            boom=cut||limit<boom?limit:lerp(boom,limit,1-exp(-elapsed*6.2f));
            eye=focus+backwards*max(.11f,boom);
            eye+=r*(g.shake*.19f*sin(g.clock*97));
        }
        float s = creation ? 0 : g.solar;
        scene.camera(eye, focus, focus + f * 11, g.clock, smooth(.55f + .81f * cos(s)), s, fov, w, h);
        int l = 0;
        for (auto p : g.world.lamps)
            if (dist(p, eye) < 16 && l < 7)
                scene.lights[l++] = {p.x, p.y, p.z, 2.7f - scene.sun.w * 2.45f};
        scene.frame.z = creation ? 1.f : 0.f;
        if (creation)
            scene.lights[7] = {2, focus.y + 1.8f, -2, 3.8f};
    }
    bool obscuresPlayer(V feet,float height)const{
        V o=scene.pos(),d=scene.forward();
        V center=feet+V{0,height*.55f,0};
        float along=dot(center-o,d);
        if(along<-.6f||along>=boom-.45f)return false;
        V gap=o+d*along-center;
        return flat(gap).length()<.82f&&abs(gap.y)<height*.66f;
    }
    void line(V a, V b, float width, V color, float alpha) {
        V d = b - a;
        m.draw("fxbar",
               S({width, width, d.length()}) * X(-atan2(d.y, flat(d).length())) * Y(heading(d)) *
                   T(mix(a, b, .5f)),
               color, alpha);
    }
    void actor(V p, float face, int race, int body, int job, V tint, float size, float walk, float moving,
               float attack, bool ride = false, bool glide = false) {
        float t = g.clock;
        float stride = sin(walk) * moving;
        float swing = attack > 0 ? sin(pi * sat(attack / .47f)) : 0;
        float bob = moving * .049f * abs(cos(walk));
        float seat = 0;
        if (ride) {
            Mat mount = Y(face) * T(p);
            seat = 1.12f + .055f * cos(2 * walk) * moving;
            m.draw("mount" + to_string(g.hero.mount), T({0, seat, 0}) * mount);
            V hide =
                rgb(array<unsigned, 6>{0xbab7a7, 0x80412a, 0x96866b, 0xce662f, 0x4d3a45, 0xddd0ba}[g.hero.mount]);
            for (float side : {-1, 1})
                for (float z : {-.59f, .62f}) {
                    float phase = walk + (side * z < 0 ? pi : 0);
                    float a = sin(phase) * moving * .62f;
                    V hip{side * .229f, seat - .026f, z};
                    V foot = point(hip + V{0, 0, -sin(a) * .92f}, mount);
                    float delta = clamp(floorY(foot.x, foot.z) - p.y, -.26f, .28f);
                    float lift = max(0.f, cos(phase)) * moving * .31f;
                    float h = clamp(seat - .11f - delta - lift, .49f, 1.32f);
                    float bend = acos(clamp(sqrt(h * h + sq(sin(a) * .86f)) / 1.15f, 0.f, 1.f)) * (z > 0 ? -1 : 1);
                    float rotation = atan2(sin(a) * .86f, h);
                    Mat leg = X(rotation + bend) * T(hip) * mount;
                    m.draw("haunch", leg, hide);
                    m.draw("hoof", X(-2 * bend) * T({0, -.52f, -.063f}) * leg, hide);
                }
        }
        float scale = size * array<float, 5>{1, 1.036f, .86f, 1.092f, .94f}[race];
        Mat root = S(scale) * Y(face) * T(p);
        float hips = ride ? (seat + .56f) / scale : .966f + bob;
        Mat pelvis = T({0, hips, 0}) * root;
        float width = (body ? 1.16f : .96f) * (race == 2 ? 1.19f : 1);
        Mat core = S({width, 1, 1}) * Y(stride * .12f - swing * .49f) *
                   X(moving * .098f + .012f * sin(2 * t) + (glide ? .35f : 0)) * pelvis;
        m.draw("coat", core, tint);
        m.draw("head" + to_string(race),
               Y(-.12f * stride + .062f * sin(t)) * T({0, .633f + .007f * sin(t * 2), .009f}) * core);
        m.draw("cape", X((ride ? .62f : .08f) + .36f * moving + .06f * sin(3 * t)) * T({0, .46f, -.016f}) * core,
               tint);
        if (glide)
            m.draw("kite", X(.13f) * T({0, .685f, -.15f}) * core, tint);
        for (float s : {-1, 1}) {
            float hip = ride ? -1.29f : s * stride * .64f - .095f;
            float knee = ride ? 1.62f : .12f + sat(cos(walk) * s) * moving * .82f;
            Mat thigh = X(hip) * Z(s * (ride ? .78f : .081f)) * T({s * .131f * width, 0, 0}) * pelvis;
            m.draw("leg", thigh);
            m.draw("boot", X(knee) * T({0, -.457f, 0}) * thigh);
            float up = glide ? -1.76f : ride ? -.71f : .116f - s * stride * .58f;
            if (s > 0)
                up -= swing * 1.68f;
            Mat arm = X(up) * Z(s * (glide ? .71f : .156f + swing * .19f)) * T({s * .305f, .395f, 0}) * core;
            m.draw("arm", arm);
            Mat hand = X(-.279f - .36f * moving - .49f * swing) * T({0, -.328f, 0}) * arm;
            m.draw("glove", hand);
            if (s > 0 && !glide) {
                Mat weapon;
                weapon = Z(-.59f) * X(.08f) * T({-.24f, -.114f, -.337f}) * core;
                if (attack > .01f)
                    weapon = S(scale) * X(.46f + swing * 1.27f) * Z(-.88f + swing * 1.53f) * Y(face) *
                             T(point({0, -.36f, 0}, hand));
                m.draw("relic" + to_string(job), weapon);
            }
        }
    }
    void creature(const Enemy &e){
        float t=g.clock;
        float step=sin(e.pace)*e.motion;
        float stagger=max(0.f,e.hit);
        float impact=e.recoil>0?sin(pi*e.recoil/.48f):0;
        Mat base=Y(e.yaw)*T(e.p);
        if(e.type!=2){
            Mat body=T({0,-.58f,0})*X(stagger*.46f+impact*.23f)*T({0,.58f+abs(step)*.052f,impact*.27f})*base;
            m.draw("boar"+to_string(e.type),body);
            for(float s:{-1,1})for(float z:{-.41f,.37f}){
                float phase=e.pace+(s*z<0?pi:0);
                float lift=max(0.f,cos(phase))*.16f*e.motion;
                m.draw("trotter",X(sin(phase)*e.motion*.71f)*T({s*.31f,.51f+lift,z})*base);
            }
            return;
        }
        base=S(1.12f)*base;
        float anticipation=e.wind>0?1-e.wind/1.26f:0;
        float raise=smooth(anticipation*2.8f)*(1-smooth((anticipation-.81f)*5.26f));
        float torso=.012f*sin(3*t)-.23f*raise+.41f*impact-.28f*stagger;
        Mat spine=T({0,-1.69f,0})*X(torso)*Y(step*.095f)*T({0,1.69f+.09f*abs(step)-.34f*impact,0})*base;
        m.draw("warden",spine);
        for(int j=0;j<2;j++){
            float s=j*2.f-1;
            V socket{s*1.14f,2.965f,0};
            float a=-raise*2.44f+.33f*s*step-.8f*impact;
            Mat shoulder=T(socket*-1)*X(a)*Z(s*.24f*raise)*T(socket)*spine;
            m.draw(j?"sentinelArm1":"sentinelArm0",shoulder);
            V knee{s*.45f,1.65f,0};
            float lift=e.motion*max(0.f,s*cos(e.pace))*.31f;
            m.draw(j?"sentinelLeg1":"sentinelLeg0",T(knee*-1)*X(-s*step*.36f)*T(knee+V{0,lift,0})*base);
            if(raise>0||e.enraged())
                m.draw("fxmist",S(1.51f)*T(point({s*1.8f,1.29f,.93f},shoulder)),rgb(0xff5b21),.24f+raise*.46f);
        }
        V heart=point({0,2.56f,.97f},spine);
        m.draw("fxmist",S(1.55f+.53f*raise)*T(heart),rgb(e.enraged()?0xff4119:0xffa629),.32f+raise*.55f);
        if(e.wind>0){
            V hue=rgb(e.comet?0xff47cb:0xff4623);
            V center=e.strike+V{0,.14f,0};
            for(int k=0;k<3;k++)
                m.draw("fxring",S(e.blast()*(k==0?1:k==1?.92f:anticipation))*T(center),hue,k==0?1:.64f);
            for(int k=0;k<32;k++){
                float a=t*.62f+k*tau/32;
                V p=center+dir(a)*e.blast()*.96f;
                float altitude=.22f+anticipation*.63f;
                m.draw("fxbar",S({.04f,altitude,.04f})*T(p+V{0,altitude*.5f,0}),hue,.36f);
                m.draw("fxmist",S(.58f)*T(p),hue,.47f);
            }
            if(e.comet){
                float y=(1-sq(anticipation))*10.5f;
                V q=center+V{0,y,0};
                m.draw("crystal",S({1.4f,2.44f,1.4f})*Y(t*6)*T(q),hue);
                m.draw("fxmist",S(2.52f)*T(q),hue,.81f);
                line(center,q,.074f,hue,.6f);
            }
        }
    }
    void submit(bool creation) {
        auto &a = g.hero;
        float t = g.clock;
        m.start();
        g.world.submit(m, scene, t);
        if (creation) {
            m.draw("plinth", T(land(0, 0) + V{0, .21f, 0}));
            actor(land(0, 0) + V{0, .29f, 0}, pi - .32f + rotation, a.race, a.body, a.job, rgb(dyes[a.dye]), 1, 0,
                  0, 0);
            for (int i = 0; i < 3; i++)
                m.draw("fxring", S(.83f + .14f * i) * T(land(0, 0) + V{0, .293f, 0}), rgb(0xffd779), .5f);
        } else {
            if(boom>.8f)actor(a.p, g.face, a.race, a.body, a.job, rgb(dyes[a.dye]), 1, g.pace, g.running ? 1.f : 0.f, g.attack,
                  g.riding, g.glide);
            for (int k = 0; k < g.alliesCount(); k++) {
                auto &f = g.party[k];
                if (dist(f.p, scene.pos()) < 1.25f||obscuresPlayer(f.p,2))
                    continue;
                if (f.hp <= 0) {
                    m.draw("crystal", S({.23f, .77f, .23f}) * Y(t) * T(f.p + V{0, .75f, 0}), rgb(0x67ebff));
                    continue;
                }
                actor(f.p, f.yaw, (k + 2) % 5, k == 0, k, rgb(dyes[k + 1]), .95f, f.pace, f.running ? 1.f : 0.f,
                      f.atk);
            }
            for (int i = 0; i < int(quests.size()); i++) {
                auto &q = quests[i];
                if (dist(q.pos, a.p) > 75)
                    continue;
                if (q.kind == Talk && !(i == 2 && a.quest > 2 || i == 6 && a.quest > 6 || i == 7 && a.quest > 7)) {
                    actor(q.pos, heading(a.p - q.pos), i % 5, i % 2, i % 3, rgb(dyes[(i + 2) % 5]), .97f, 0, 0, 0);
                }
                if (i == a.quest && q.kind != Boss && q.kind != Hunt) {
                    V p = q.pos + V{0, .14f, 0};
                    V col = rgb(q.kind == Talk ? 0xffc545 : 0x48ebff);
                    float radius = q.kind == Talk ? 1.09f : 1.7f;
                    m.draw("fxring", S(radius) * T(p), col, .69f);
                    m.draw("fxring", S(radius * .84f) * T(p), col, .28f);
                    m.draw("crystal",
                           S({.29f, .57f, .29f}) * Y(t * 2) *
                               T(q.pos + V{0, (q.kind == Talk ? 2.94f : 1.32f) + sin(t * 3) * .11f, 0}),
                           col);
                    if (q.kind != Talk) {
                        for (int k = 0; k < 21; k++) {
                            float v = fmodf(k * .762f + t * .44f, 1.f);
                            m.draw("fxball", S(.06f * (1 - v)) * T(p + dir(k * 2.4f + t) * v + V{0, v * 3, 0}),
                                   col, .87f);
                        }
                    }
                }
            }
            for (int i = 0; i < 18; i++) {
                float z = 9 + fmodf(5.45f * i + t * (i % 2 ? 1.26f : -1.26f) + 9900, 99.f);
                V p = land(road(z) + (i % 2 ? 1.37f : -1.37f), z);
                if (dist(p, a.p) < 37 && dist(p, a.p) > 1.55f && dist(p, scene.pos()) > 1.62f && !obscuresPlayer(p,2))
                    actor(p, i % 2 ? 0 : pi, i % 5, i % 2, i % 3, rgb(dyes[i % 5]), .94f, t * 5 + i, .52f, 0);
            }
            for (auto &e : g.enemies) {
                if (!g.visible(e) || e.hp <= 0 || dist(e.p, a.p) > 65)
                    continue;
                creature(e);
                if (e.hit > 0)
                    m.draw("fxmist", S(1.63f) * T(e.p + V{0, 1, 0}), rgb(0xff8141), e.hit);
            }
            if (dist(a.p, {72, 0, 69}) < 38) {
                for (int k = 0; k < 3; k++)
                    m.draw("fxring", S(10.5f - .33f * k) * T({72, 8.492f, 69}), rgb(0xffb65d),
                           .18f + .08f * sin(t));
            }
            if (g.target >= 0)
                m.draw("fxring", S(1.34f) * T(g.enemies[g.target].p + V{0, .12f, 0}), rgb(0xff7431), .81f);
            for (auto &e : g.effects) {
                float f = e.elapsed / e.duration;
                if (e.type == 0) {
                    V p = mix(e.p, e.q, sat(f * 2));
                    line(mix(e.p, p, f), p, .096f, e.color, 1 - f);
                    m.draw("fxball", S(.207f) * T(p), e.color, 1 - f);
                } else if (e.type == 3) {
                    for (int j = 0; j < 18; j++) {
                        V p = e.p + dir(heading(e.q - e.p) + f * 3.8f - 2 - j * .071f) * 1.91f;
                        p.y += .65f - f * 1.16f;
                        m.draw("fxball", S(.14f - .005f * j) * T(p), e.color, (1 - f) * .67f);
                    }
                } else {
                    V p = e.p + V{0, .23f, 0};
                    if (e.type == 2 && f < .7f)
                        scene.lights[7] = {p.x, p.y + 1.1f, p.z, 12 * (1 - f)};
                    for (int k = 0; k < 4; k++)
                        m.draw("fxring", S((.32f + 4.9f * f) * (1 - k * .068f)) * T(p + V{0, .11f * k, 0}),
                               e.color, 1 - f);
                    for (int j = 0; j < 45; j++) {
                        V q = p + dir(j * 2.4f + f) * f * (2 + 2 * sin(j * 7.f));
                        q.y += sin(f * pi) * (1.71f + sin(j * 1.45f));
                        m.draw("fxball", S({.057f, .25f * (1 - f), .057f}) * T(q), e.color, 1 - f);
                    }
                    m.draw("fxball", S(.34f + 1.81f * f) * T(p), e.color, (1 - f) * .27f);
                }
            }
        }
        for (int i = 0; i < 120; i++) {
            V p = a.p + V{sin(i * 42.f + t * .21f) * 10, .14f + abs(sin(2.44f * i + t * .38f)) * 4,
                          cos(8.31f * i + t * .14f) * 11};
            m.draw("fxball", S(.014f + .009f * sin(t * 2 + i)) * T(p), rgb(0xffdf73), .71f);
        }
    }
};
