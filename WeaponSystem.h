#pragma once
#include "UpgradeSystem.h"
#include "WaveSpawner.h"
#include <cmath>
#include <cstdlib>

// One instance per run. Actions copy their ranks so swapping cannot rewrite a live attack.
class WeaponSystem {
    using Style = upgrades::Style;
    using Levels = upgrades::Levels;
    using Id = std::uint64_t;
    struct Action {
        Style style;
        Levels lv;
        float damage;
    };
    struct Ball {
        Action skill;
        Vec2 p, dir;
        float remaining = 650;
        int depth = 0;
        std::vector<Id> history{};
        float radius() const {
            int sizeRank = skill.lv[skill.style==upgrades::Fire ? 5 : 3];
            return 9*(1+0.25f*sizeRank);
        }
    };
    struct Field {
        Style style;
        Vec2 p;
        float radius, life, power;
        float tick = 0;
        float pull = 0;
        int spread = 0;
    };
    struct Event {
        Action skill;
        Vec2 p;
        float delay;
        int repeats;
    };
    struct Flash {
        Style style;
        Vec2 p, end;
        float radius, angle, life = 0.24f;
    };
    WaveSpawner& world;
    std::vector<Ball> balls, children;
    std::vector<Field> fields;
    std::vector<Field> embers;
    std::vector<Event> events;
    std::vector<Flash> flashes;
    std::vector<Vec2> orbs;
    float autoTimer=0, rotation=0, boost=0;
    bool primed=false;
    int streak=0;
    static constexpr float pi=3.14159265f;
    static Vec2 offset(Vec2 p, Vec2 d, float amount) {
        return {p.x+d.x*amount,p.y+d.y*amount};
    }
    static Vec2 unit(float angle) { return {std::cos(angle),std::sin(angle)}; }
    static float distance(Vec2 a, Vec2 b) { return std::hypot(a.x-b.x,a.y-b.y); }
    static Vec2 toward(Vec2 a,Vec2 b) {
        float d=distance(a,b);
        return d>0.001f ? Vec2{(b.x-a.x)/d,(b.y-a.y)/d} : Vec2{1,0};
    }
    template<class T> static void expire(std::vector<T>& items) {
        items.erase(std::remove_if(items.begin(),items.end(),[](auto& item){return item.life<=0.00001f;}),items.end());
    }
    Enemy* nearest(Vec2 p,float range,const std::vector<Id>& skip={}) {
        Enemy* target=nullptr;
        for (auto& e:world.enemies) {
            if (!e.isAlive() || std::find(skip.begin(),skip.end(),e.id)!=skip.end()) continue;
            float d=distance(e.pos,p);
            if (d<=range) { range=d; target=&e; }
        }
        return target;
    }
    void hit(Enemy& e,float damage) {
        if (!e.isAlive()) return;
        if (e.frozen>0) damage*=1+e.vulnerability;
        if (!e.takeDamage(damage)) return;
        world.onEnemyKilled(e);
        if (e.burnTicks && e.fireSpread)
            embers.push_back({upgrades::Fire,e.pos,35.f+15*e.fireSpread,2,e.burnDamage});
        if (e.frozen>0 && e.shards>0) {
            for (int i=0;i<e.shards;++i)
                children.push_back({{upgrades::Ice,{},20},e.pos,unit(2*pi*i/e.shards),220});
        }
    }
    void move(Enemy& e,Vec2 dir,float amount) {
        if (e.isBoss()) amount*=0.15f;
        e.pos=offset(e.pos,dir,amount);
        e.pos.x=std::clamp(e.pos.x,e.radius,world.screenW-e.radius);
        e.pos.y=std::clamp(e.pos.y,e.radius,world.screenH-e.radius);
    }
    void volley(Vec2 p,Vec2 target,Action a) {
        float center=std::atan2(target.y-p.y,target.x-p.x);
        int count=1+a.lv[0];
        for (int i=0;i<count;++i) {
            // Keep one guaranteed center ray even when the count is even.
            float degrees=(i-(count-1)*0.5f)*10;
            if (count%2==0 && i==count/2) degrees=0;
            balls.push_back({a,p,unit(center+degrees*pi/180)});
        }
    }
    void ignite(Enemy& e,const Field& f) {
        if (e.isAlive() && !e.burnTicks) {
            e.burnTicks=6; e.burnNext=0.5f; e.burnDamage=f.power;
            e.fireSpread=f.spread;
        }
    }
    void impact(Ball& b,Enemy& e) {
        using namespace upgrades;
        auto& a=b.skill;
        auto l=a.lv;
        b.history.push_back(e.id);
        int hits=static_cast<int>(b.history.size());
        float blast= a.style==Energy && (l[1]||l[2]) ? 50+30*l[1] : 0;
        if (a.style==Energy && e.burnTicks>0) {
            a.damage+=e.burnTicks*e.burnDamage;
            e.burnTicks=0;
            blast=std::max(blast,85.f);
        }
        flashes.push_back({a.style,b.p,b.p,blast>0?blast:45,0});
        hit(e,a.damage);
        switch (a.style) {
        case Fire: {
            float radius=85*(1+0.25f*l[1]);
            for (auto& f:fields) if (f.style==Gravity && distance(f.p,b.p)<=f.radius) {
                radius*=1.5f; break;
            }
            fields.push_back({Fire,b.p,radius,3.f+l[2],a.damage*(0.5f+0.1f*l[3])/6,0,0,l[4]});
            for (auto& other:world.enemies)
                if (other.getCollider().overlaps({b.p,radius})) ignite(other,fields.back());
            break;
        }
        case Gravity:
            fields.push_back({Gravity,b.p,110.f+25*l[1],1.5f+0.5f*l[2],115});
            break;
        case Frost:
            e.slow=0.25f+0.1f*l[1]; e.slowTime=2;
            if (l[2] && ++e.frostHits>=3) {
                e.frostHits=0; e.frozen=0.5f*l[2]*(e.isBoss()?0.25f:1.f);
                e.vulnerability=0; e.shards=0;
            }
            break;
        case Energy:
            if (blast>0) for (auto& other:world.enemies)
                if (&other!=&e && other.getCollider().overlaps({b.p,blast}))
                    hit(other,a.damage*(0.45f+0.2f*l[2]));
            break;
        case Split:
            if (b.depth<1+l[1]) {
                float angle=std::atan2(b.dir.y,b.dir.x);
                for (float spread:{-0.48f,0.48f}) {
                    Ball child=b;
                    child.dir=unit(angle+spread);
                    child.remaining=360;
                    child.skill.damage*=0.6f+0.1f*l[2];
                    ++child.depth;
                    children.push_back(std::move(child));
                }
            }
            break;
        case Pierce:
            if (hits<=1+l[1]) { a.damage*=1+0.1f*l[2]; return; }
            break;
        case Bounce:
            if (hits<=1+l[1]) {
                if (auto* next=nearest(b.p,210+50*l[2],b.history)) {
                    b.dir=toward(b.p,next->pos);
                    b.remaining=400;
                    return;
                }
            }
            break;
        default: break;
        }
        b.remaining=0;
    }
    void updateBalls(float dt) {
        for (auto& b:balls) {
            float step=std::min(600*dt,b.remaining);
            Enemy* first=nullptr;
            // Sweep the entire step against each expanded circle, keeping the first contact.
            for (auto& e:world.enemies) {
                if (!e.isAlive() || std::find(b.history.begin(),b.history.end(),e.id)!=b.history.end()) continue;
                float dx=e.pos.x-b.p.x, dy=e.pos.y-b.p.y;
                float along=dx*b.dir.x+dy*b.dir.y;
                float side=dx*b.dir.y-dy*b.dir.x, r=e.radius+b.radius();
                if (std::abs(side)>r) continue;
                float half=std::sqrt(std::max(0.f,r*r-side*side));
                if (along+half<0 || along-half>step) continue;
                step=std::max(0.f,along-half);
                first=&e;
            }
            b.p=offset(b.p,b.dir,step);
            b.remaining-=step;
            if (first) impact(b,*first);
        }
        balls.erase(std::remove_if(balls.begin(),balls.end(),[](auto& b){return b.remaining<=0;}),balls.end());
        for (auto& child:children) balls.push_back(std::move(child));
        children.clear();
    }
    void updateFields(float dt) {
        using namespace upgrades;
        // Finish the previous burn before checking contact with still-live patches.
        for (auto& e:world.enemies) {
            e.orbitDelay-=dt;
            e.marked-=dt;
            if (!e.burnTicks) continue;
            e.burnNext-=dt;
            while (e.isAlive() && e.burnTicks && e.burnNext<=0.00001f) {
                hit(e,e.burnDamage);
                --e.burnTicks;
                e.burnNext+=0.5f;
            }
        }
        for (auto& f:fields) {
            f.life-=dt;
            f.tick-=dt;
            bool collapse=f.life<=0.00001f && f.style==Hole;
            for (auto& e:world.enemies) {
                if (!e.isAlive() || !e.getCollider().overlaps({f.p,f.radius})) continue;
                if (collapse) hit(e,f.power);
                else if (f.life<=0.00001f) continue;
                else if (f.style==Fire) {
                    ignite(e,f);
                } else if (f.style==Wave) {
                    if (f.tick<=0) hit(e,f.power);
                } else {
                    float speed=f.style==Gravity?f.power:f.pull;
                    move(e,toward(e.pos,f.p),std::min(distance(e.pos,f.p),speed*dt));
                }
            }
            if (collapse) flashes.push_back({Hole,f.p,{},f.radius,0});
            if (f.style==Wave && f.tick<=0) f.tick+=0.5f;
        }
        expire(fields);
    }

    void arc(Vec2 p,float range,int count,float damage,float factor,Id skip=0) {
        std::vector<Id> seen{skip};
        for (int i=0;i<count;++i) {
            Enemy* e=nearest(p,range,seen);
            if (!e) break;
            seen.push_back(e->id);
            flashes.push_back({upgrades::Chain,p,e->pos,0,0});
            p=e->pos;
            e->marked=2;
            hit(*e,damage);
            damage*=factor;
        }
    }
    bool execute(Action a,Vec2 player,Vec2 point,bool last) {
        using namespace upgrades;
        auto l=a.lv;
        if (a.style==Wave || a.style==Ice) {
            float radius=150*(1+(a.style==Wave?0.2f:0.25f)*l[1]);
            flashes.push_back({a.style,player,{},radius,0});
            for (auto& e:world.enemies) {
                if (!e.isAlive() || !e.getCollider().overlaps({player,radius})) continue;
                bool shatter=a.style==Wave && e.frozen>0;
                hit(e,a.damage*(shatter?2:1));
                if (a.style==Ice) {
                    e.frozen=(1+0.4f*l[0])*(e.isBoss()?0.25f:1.f);
                    e.vulnerability=0.15f*l[2]; e.shards=2*l[3];
                } else {
                    if (shatter) e.frozen=0;
                    move(e,toward(player,e.pos),25*l[2]);
                }
            }
            if (a.style==Wave && last && l[3])
                fields.push_back({Wave,player,radius,float(l[3]),a.damage*0.2f});
            return true;
        }
        if (a.style==Thunder) {
            flashes.push_back({Thunder,point,{},68,0});
            for (auto& e:world.enemies) {
                if (!e.isAlive() || !e.getCollider().overlaps({point,68})) continue;
                hit(e,a.damage);
                e.stun=0.25f*l[3]*(e.isBoss()?0.25f:1.f);
                int jumps=l[2]+(e.marked>0?2:0);
                if (jumps) arc(e.pos,145,jumps,a.damage*0.35f,0.8f,e.id);
            }
            return true;
        }
        float range=a.style==Slash?150+30*l[2]:280;
        Enemy* target=nearest(player,range);
        if (!target) return false;
        if (a.style==Shot) {
            std::vector<Id> seen;
            for (int i=0;i<=l[0];++i) {
                Enemy* e=nearest(player,range,seen);
                if (!e) break;
                seen.push_back(e->id);
                hit(*e,a.damage*(l[1] && std::rand()%10<l[1]?2:1));
                flashes.push_back({Shot,player,e->pos,0,0,0.09f});
            }
        } else if (a.style==Chain) {
            flashes.push_back({Chain,player,target->pos,0,0});
            target->marked=2;
            hit(*target,a.damage);
            float factor=0.8f+0.05f*l[2];
            arc(target->pos,160+40*l[1],2+l[0],a.damage*factor,factor,target->id);
        } else if (a.style==Slash) {
            Vec2 d=toward(player,target->pos);
            float half=(60+15*l[0])*pi/180;
            flashes.push_back({Slash,player,d,range,half});
            for (auto& e:world.enemies) {
                Vec2 u=toward(player,e.pos);
                if (distance(player,e.pos)<=range+e.radius && u.x*d.x+u.y*d.y>=std::cos(half))
                    hit(e,a.damage);
            }
        } else if (a.style==Frost) volley(player,target->pos,a);
        return true;
    }
    bool cast(Action a,Vec2 p) {
        using namespace upgrades;
        auto l=a.lv;
        if (a.style==Wave || a.style==Ice) {
            int extra=a.style==Wave?l[0]:0;
            execute(a,p,p,!extra);
            if (extra) { a.damage*=0.6f; events.push_back({a,p,0.3f,extra}); }
            return true;
        }
        Enemy* e=nearest(p,500);
        if (!e) return false;
        if (a.style==Thunder) {
            std::vector<Id> seen;
            for (int i=0;i<=l[0] && e;++i) {
                events.push_back({a,e->pos,0.3f,1+l[1]});
                seen.push_back(e->id);
                e=nearest(p,500,seen);
            }
        } else if (a.style==Hole) {
            fields.push_back({Hole,e->pos,160.f+30*l[1],1.5f+0.5f*l[2],
                              a.damage*(1+0.25f*l[3]),0,110.f+40*l[0]});
        } else volley(p,e->pos,a);
        return true;
    }
    void autoAttack(float dt,Vec2 p,const upgrades::Build& build,float power) {
        using namespace upgrades;
        Style s=build.equipped[Auto];
        auto l=build.rank[s];
        orbs.clear();
        boost=std::max(0.f,boost-dt);
        autoTimer-=dt;
        if (s==Orbit) {
            rotation+=dt*2.8f*(1+0.25f*l[1])*(boost>0?2:1)/build.tempo();
            for (int i=0;i<2+l[0];++i) {
                Vec2 orb=offset(p,unit(rotation+2*pi*i/(2+l[0])),92+15*l[2]);
                orbs.push_back(orb);
                for (auto& e:world.enemies)
                    if (e.isAlive() && e.orbitDelay<=0 && e.getCollider().overlaps({orb,17})) {
                        hit(e,32*power);
                        e.orbitDelay=0.28f*build.tempo();
                    }
            }
        } else if (autoTimer<=0) {
            Action a{s,l,(s==Slash?30.f:18.f)*power};
            if (execute(a,p,p,true)) {
                autoTimer=0.55f*build.tempo();
                int extra=s==Shot?l[2]:s==Slash?l[1]:0;
                if (extra) events.push_back({a,p,0.1f,extra});
            }
        }
    }
public:
    explicit WeaponSystem(WaveSpawner& w):world(w) {}
    static float autoRange(const upgrades::Build& b) {
        using namespace upgrades;
        if (b.equipped[Auto]==Slash) return 150+30*b.rank[Slash][2];
        if (b.equipped[Auto]==Orbit) return 109+15*b.rank[Orbit][2];
        return 280;
    }
    void reset() {
        balls.clear(); children.clear(); fields.clear(); events.clear(); flashes.clear(); orbs.clear();
        embers.clear();
        autoTimer=rotation=boost=0;
        miss();
    }
    void miss() { primed=false; streak=0; }
    bool readyCombo() const { return primed; }
    size_t projectileCount() const { return balls.size(); }
    int perfectCount() const { return streak; }
    bool strong(bool perfect,Vec2 p,const upgrades::Build& build,float meta) {
        using namespace upgrades;
        Style s=build.equipped[perfect?Green:Yellow];
        float damage=(perfect?80.f:40.f)*meta*build.power();
        if (perfect && primed) damage*=1+0.3f*build.combo;
        Action a{s,build.rank[s],damage};
        if (!cast(a,p)) return false;
        primed=!perfect;
        streak=perfect?(streak+1)%3:0;
        if (perfect && build.equipped[Auto]==Orbit) boost=3;
        if (perfect && streak==0 && build.resonance) {
            a.damage*=build.resonance==1?0.7f:1.f;
            events.push_back({a,p,0.16f,0});
        }
        return true;
    }
    void update(float dt, Vec2 p,const upgrades::Build& build,float meta) {
        using namespace upgrades;
        for (auto& f:flashes) f.life-=dt;
        expire(flashes);
        updateFields(dt);
        // Process only events already queued. Echo casts can schedule their own waves.
        for (size_t i=events.size();i>0;--i) {
            Event& ev=events[i-1];
            ev.delay-=dt;
            if (ev.delay>0.00001f) continue;
            if (!ev.repeats) {
                Action echo=ev.skill;
                events.erase(events.begin()+i-1);
                cast(echo,p);
            } else {
                execute(ev.skill,p,ev.p,ev.repeats==1);
                if (--ev.repeats==0) events.erase(events.begin()+i-1);
                else ev.delay+=ev.skill.style==Wave?0.3f:ev.skill.style==Thunder?0.25f:0.1f;
            }
        }
        autoAttack(dt,p,build,meta*build.power());
        updateBalls(dt);
        fields.insert(fields.end(),embers.begin(),embers.end());
        embers.clear();
    }

    void drawGround() const {
        using namespace upgrades;
        for (const auto& f:fields) {
            float x=f.p.x,y=f.p.y,r=f.radius;
            if (f.style==Fire) {
                float fade=std::min(1.f,f.life*2);
                al_draw_filled_circle(x,y,r,al_map_rgba_f(0.32f*fade,0.06f*fade,0,0.55f*fade));
                al_draw_circle(x,y,r,al_map_rgba_f(fade,0.4f*fade,0,fade),2);
                for(int i=0;i<22;++i) {
                    float age=std::fmod(f.life*1.7f+i*0.39f,1.f);
                    Vec2 p=offset(f.p,unit(i*2.4f),r*std::sqrt(i/24.f));
                    al_draw_filled_triangle(p.x-4,p.y,p.x+4,p.y,p.x+std::sin(age*6)*3,p.y-18*age,
                                            al_map_rgba_f(fade,(0.2f+0.6f*age)*fade,0,fade));
                }
            } else if (f.style==Wave) {
                al_draw_circle(x,y,r,al_map_rgb(50,165,105),2);
                al_draw_circle(x,y,r*std::max(0.f,1-f.tick*2),al_map_rgb(70,220,145),2);
            } else {
                al_draw_filled_circle(x,y,r,al_map_rgba(22,10,48,125));
                al_draw_filled_circle(x,y,r*0.22f,al_map_rgb(6,3,18));
                for(int i=0;i<4;++i) {
                    float t=std::fmod(f.life+i*0.25f,1.f);
                    al_draw_arc(x,y,r*(0.25f+0.75f*t),f.life*5+i*2,3.8f,al_map_rgb(165,110,255),3);
                }
            }
        }
        for (auto& ev:events) if(ev.skill.style==Thunder && ev.repeats)
            al_draw_circle(ev.p.x,ev.p.y,68,al_map_rgb(245,217,80),2);
    }
    void draw() const {
        using namespace upgrades;
        auto cyan=al_map_rgb(105,235,255), gold=al_map_rgb(255,193,35);
        for(auto p:orbs) {
            al_draw_filled_circle(p.x,p.y,17,al_map_rgb(104,60,205));
            al_draw_circle(p.x,p.y,17,al_map_rgb(215,160,255),2);
            al_draw_filled_circle(p.x,p.y,7,cyan);
        }
        for (auto& b:balls) {
            auto s=b.skill.style;
            auto color=s==Fire?al_map_rgb(255,87,20):s==Ice||s==Frost?cyan:gold;
            for (int i=4;i>=1;--i) {
                Vec2 tail=offset(b.p,b.dir,-6*i);
                float spread=std::sin(b.remaining*0.1f+i)*i*1.4f;
                for(float side:{-spread,spread})
                    al_draw_filled_circle(tail.x-b.dir.y*side,tail.y+b.dir.x*side,5-i,color);
            }
            al_draw_filled_circle(b.p.x,b.p.y,b.radius(),color);
            al_draw_filled_circle(b.p.x,b.p.y,b.radius()*0.56f,al_map_rgb(255,248,202));
        }
        for (auto& f:flashes) {
            float x=f.p.x,y=f.p.y;
            if (f.style==Shot) al_draw_line(x,y,f.end.x,f.end.y,cyan,3);
            else if (f.style==Chain || f.style==Thunder) {
                Vec2 prev=f.p, end=f.style==Thunder?Vec2{x,y-240}:f.end;
                for (int i=1;i<=8;++i) {
                    float shift=i==8?0:std::sin(i*14.f+f.life*65)*8;
                    Vec2 next{x+(end.x-x)*i/8+shift,y+(end.y-y)*i/8-shift};
                    al_draw_line(prev.x,prev.y,next.x,next.y,cyan,3);
                    prev=next;
                }
                if (f.style==Thunder) al_draw_circle(x,y,f.radius,gold,4);
            } else if (f.style==Slash) {
                float start=std::atan2(f.end.y,f.end.x)-f.angle;
                al_draw_filled_pieslice(x,y,f.radius,start,2*f.angle,al_map_rgba(32,72,91,100));
                al_draw_arc(x,y,f.radius,start,2*f.angle,cyan,4);
            } else {
                auto color=f.style==Wave?al_map_rgb(70,255,130):f.style==Hole?al_map_rgb(191,105,255):
                           f.style==Ice||f.style==Frost?cyan:gold;
                al_draw_circle(x,y,f.radius*(1-f.life/0.24f),color,2+9*f.life);
            }
        }
    }
};
