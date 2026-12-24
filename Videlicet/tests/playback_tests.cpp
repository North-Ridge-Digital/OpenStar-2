#include "videlicet/playback.hpp"
#include "videlicet/presentation_timing.hpp"
#include <array>
#include <cmath>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <source_location>
#include <string>

using videlicet::runtime::DirectorPlayback;
void check(bool ok,std::source_location at=std::source_location::current()) { if (!ok) throw std::runtime_error("playback assertion failed at line "+std::to_string(at.line())); }
void close(double a, double b) { check(std::abs(a-b) < 1e-8); }
template<class F> void rejects(F f) {
    try { f(); } catch (const std::invalid_argument&) { return; }
    throw std::runtime_error("invalid playback input accepted");
}
// AN_DIRECTOR::set_timeline_action 437AC0 / AN_CHANNEL_ACTION::check_for_event 416A40 / Reset 4168E0 / ResetAll 4166C0 /
// Reset_all_action_CountDown 416710 / AN_KEY_ACTION::execute 448060 (count down, command split).
void test_actions() {
    using videlicet::scene::ActionChannel;using videlicet::scene::ActionKey;
    const auto key=[](double time,std::string text,std::int32_t direction=0) {ActionKey k;k.time=time;k.text=std::move(text);k.direction=direction;return k;};
    ActionChannel channel{"actions",{key(0,"A0"),key(0.5,"A1"),key(1,"FWD",1),key(1,"REV",2),key(1.5,"")}};
    const auto texts=[](DirectorPlayback& p) {std::string all;for(const auto& f:p.take_fired_actions()) all+=f.text+",";return all;};
    {
        DirectorPlayback p(0.25,0,2,0);p.set_actions({channel});
        p.start(0);check(texts(p).empty());
        p.tick(0);check(texts(p)=="A0,");                  // first Update at time 0: the key at 0 (within 0.01) fires
        p.tick(1);check(texts(p).empty());
        p.tick(2);check(texts(p)=="A1,");                  // 0.5: within 0.01
        p.tick(4);check(texts(p)=="FWD,");                 // 1.0: forward fires direction <= 1 (0 and 1); REV is passed silently
        p.tick(6);check(texts(p).empty());                 // 1.5: empty text does nothing
        p.tick(8);check(texts(p).empty());p.tick(9);check(!p.active());
        // SHOW 0.75 then CONTINUE: Show_animation resets at 0.75 - offset (keys behind it passed), Continue at the same time
        p.show(0.75);p.resume(10);p.tick(11);check(texts(p)=="FWD,");
        // SHOW 0 then CONTINUE: event_reset_time -0.1 makes the key at 0 fire again
        p.show(0);p.take_fired_actions();p.resume(20);p.tick(20);check(texts(p)=="A0,");
    }
    {
        // reverse: START REVERSE from the end, keys visited backwards, direction 0 or 2 fires
        DirectorPlayback p(0.25,0,2,0);p.set_actions({channel});
        p.start(0,true);p.tick(2);check(texts(p).empty());  // 1.5 (empty text)
        p.tick(4);check(texts(p)=="REV,");                  // 1.0: REV (2) fires, FWD (1) does not
        p.tick(6);check(texts(p)=="A1,");
        p.tick(8);check(texts(p)=="A0,");
        // several keys in one field: visited backwards
        DirectorPlayback q(0.25,0,2,0);q.set_actions({channel});
        q.start(0,true);q.tick(8);check(texts(q)=="REV,A1,A0,");
    }
    {
        // offset: the action time is time - offset (clamped at 0)
        DirectorPlayback p(0.25,1,3,1);p.set_actions({ActionChannel{"a",{key(0.5,"X")}}});
        p.start(0);p.tick(4);check(texts(p).empty());p.tick(6);check(texts(p)=="X,");
    }
    {
        // count down: fires count_down_value times between START resets
        ActionKey limited=key(0,"C");limited.use_count_down=true;limited.count_down_value=1;
        DirectorPlayback p(0.25,0,1,0);p.set_actions({ActionChannel{"c",{limited}}});
        p.start(0);p.tick(0);check(texts(p)=="C,");
        p.show(0);p.resume(1);p.tick(1);check(texts(p).empty());   // count exhausted (passed again, no command)
        p.start(2);p.tick(2);check(texts(p)=="C,");                  // Start resets the count down
    }
    {
        using videlicet::runtime::split_action_text;
        const auto c=split_action_text(" THIS_SCENE*STAGE*DIRECTOR*A START ; X SET a\\;b;;THIS_EDITOR GET",0,"SCENE*s","RENDERER");
        check(c.size()==3 && c[0].text=="SCENE*s*STAGE*DIRECTOR*A START" && c[1].text=="X SET a;b" && c[2].text=="RENDERER GET" && !c[0].task);
        const auto t=split_action_text("THIS_SCENE X",1,"SCENE*s","RENDERER");
        check(t.size()==1 && t[0].text=="THIS_SCENE X" && t[0].task);
    }
}
// AN_DIRECTOR::AN_DIRECTOR 43B9B0 sets master_time_reverse = 0; only Show_animation 43AA20 (also via Stop_animation),
// START REVERSE, CONTINUE REVERSE and continueIgnoreNextStop write it -- scene load and a forward START do not.
// Continue_animation 43A680 clamps the time to it, so CONTINUE after a STOP event of a never-shown director re-poses at 0.
void test_master_time_reverse_initial() {
    DirectorPlayback p(0.25,0,4,0);
    p.set_events({{1,0,0,0,"Stop"}});
    check(p.reverse_span()==0);
    p.start(0);p.tick(4);check(!p.active());close(p.timeline(),1);
    p.resume(5);close(p.pose_time(),0);                       // clamped to master_time_reverse 0
    DirectorPlayback shown(0.25,0,4,0);
    shown.set_events({{1,0,0,0,"Stop"}});
    shown.show(0);check(shown.reverse_span()==4);             // Show_animation: master_time_reverse = get_end()
    shown.start(0);shown.tick(4);check(!shown.active());
    shown.resume(5);close(shown.pose_time(),1);               // continues from the stop
}
int main() {
    try {
        test_actions();
        test_master_time_reverse_initial();
        {
            DirectorPlayback events(0.25,0,4,0);
            events.set_events({{0,0,0,0,"Start"},{1,3,0,0.5f,"Delay"},{2,0,0,0,"End"}});
            events.show(0);events.resume(0);
            close(*events.tick(4),1);check(events.active());
            check(!events.tick(5));close(events.pose_time(),1);
            close(*events.tick(6),1);check(events.frames()==4);
            close(*events.tick(8),1.5);
            close(*events.tick(10),2);check(!events.active() && events.frames()==8);
            events.resume(12);close(*events.tick(14),2.5);check(events.active());
            events.start(20);close(*events.tick(21),0);check(!events.active());
            DirectorPlayback offset(0.25,2,6,2);
            offset.set_events({{1,0,0,0,"Stop"}});offset.start(0);
            close(*offset.tick(12),3);check(offset.frames()==12 && !offset.active());
        }
        using videlicet::presentation::Pause;
        {
            videlicet::scene::Timeline timeline;timeline.events={{1,3,0,99,"Hold"}};
            const std::array pauses{Pause{4,7,"Hold"}};
            videlicet::presentation::configure_pause_lengths(timeline,12,8,pauses,0.25);
            close(timeline.events[0].pause_length,1);
            DirectorPlayback native(0.25,0,2,0);native.set_events(timeline.events);native.start(0);
            for(unsigned frame=1;frame<=8;++frame) native.tick(frame);
            close(native.pose_time(),1);native.tick(9);close(native.pose_time(),1.25);
            videlicet::presentation::configure_pause_lengths(timeline,4,8,pauses,0.25);
            close(timeline.events[0].pause_length,0);
            timeline.events={{1,3,0,5,"A"},{2,3,0,6,"B"}};
            const std::array weighted{Pause{4,1,"A"},Pause{8,3,"B"}};
            videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0.25);
            close(timeline.events[0].pause_length,1);close(timeline.events[1].pause_length,3);
            const auto before=timeline.events;
            const auto unchanged=[&]{check(timeline.events[0].pause_length==before[0].pause_length && timeline.events[1].pause_length==before[1].pause_length);};
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,
                std::array{Pause{4,1,"A"},Pause{7,3,"Z"}},0.25);});unchanged();
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0);});
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,
                std::array{Pause{4,1,"A"},Pause{8,3,""}},0.25);});unchanged();
            timeline.events[0].value=0;
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0.25);});unchanged();
            timeline.events[0].value=3;timeline.events[0].name.clear();
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0.25);});unchanged();
            timeline.events[0].name="A";timeline.events[1].name="A";
            rejects([&]{videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0.25);});unchanged();
            timeline.events[1].name="B";
            timeline.events[0].time=1.005; // engine float seconds sit off the layout frame position
            videlicet::presentation::configure_pause_lengths(timeline,28,12,weighted,0.25);
            close(timeline.events[0].pause_length,1);close(timeline.events[1].pause_length,3);
        }
        {
            DirectorPlayback section(0.25,0,4,0);
            close(section.goto_trio(1,2,100),1);
            close(*section.tick(104),2);check(section.active());
            close(*section.tick(105),2);check(!section.active());
            check(section.frames()==9); // target clamp changes pose, not clock
            section.set_events({{1,0,0,0,"Start"},{1.5,0,0,0,"Stop"}});
            section.goto_trio(1,2,200);
            close(*section.tick(202),1.5);check(!section.active());
            section.resume(210);close(*section.tick(213),2.25); // stop cleared target
            section.goto_trio(1,2,220);section.show(1);
            section.resume(230);close(*section.tick(232),1.5);
            section.set_events({});
            section.goto_trio(1,2,240);section.show(1);
            section.resume(250);close(*section.tick(255),2.25);check(section.active());
            // Restart an active section whose source already equals the clock.
            section.goto_trio(1,2,260);section.goto_trio(1,2,270);
            close(*section.tick(271),1.25);
            // Event handling precedes target clamping, even on a coarse tick.
            section.set_events({{3,0,0,0,"Stop"}});
            section.goto_trio(1,2,280);
            close(*section.tick(288),3);check(!section.active());
        }
        {
            // Reverse GOTO_TRIO (43BEA0: to <= from plays backwards, master_time_reverse = end).
            DirectorPlayback back(0.25,0,4,0);
            close(back.goto_trio(3,1,100),3);
            check(back.active() && back.reverse());
            check(back.frames()==4);             // Continue 43A680: clock = M - pose = 1
            close(*back.tick(102),2.5);          // pose = M - clock
            close(*back.tick(106),1.5);
            close(*back.tick(108),1);check(back.active()); // the target clamp is strict
            close(*back.tick(109),1);            // 0.75 clamps to the target: END_REVERSE
            check(!back.active() && !back.reverse() && back.frames()==4); // clock = pose again
            // Equal endpoints count as reverse and stop on the first tick past them.
            close(back.goto_trio(2,2,200),2);check(back.reverse() && back.frames()==8);
            close(*back.tick(201),2);check(!back.active() && back.frames()==8);
            // Stop events in reverse: unpassed after the reverse Reset, met from above.
            back.set_events({{2,0,0,0,"Stop"}});
            back.goto_trio(3,1,300);
            close(*back.tick(302),2.5);
            close(*back.tick(304),2);check(!back.active() && !back.reverse() && back.frames()==8);
            check(back.resume(310)==2);close(*back.tick(312),2.5); // forward again from the stop
            // Timed pause in reverse: ends at key - length, then the clock restarts at M - key.
            back.set_events({{2,3,0,0.5f,"Hold"}});
            back.goto_trio(3,0,400);
            close(*back.tick(404),2);check(back.frames()==8);
            check(!back.tick(405));close(back.pose_time(),2);
            close(*back.tick(406),2);check(back.frames()==8);
            close(*back.tick(408),1.5);
            close(*back.tick(414),0);check(back.active()); // clock snaps to end: pose 0 = start
            close(*back.tick(415),0);check(!back.active());
            // The clock restarts at M - key on entering and leaving the pause.
            back.set_events({{1.5,3,0,0.5f,"Hold"}});
            back.goto_trio(3,0,500);
            close(*back.tick(505),1.75);
            close(*back.tick(507),1.5);check(back.frames()==10);
            check(!back.tick(508));
            close(*back.tick(510),1.5);check(back.frames()==10);
            close(*back.tick(511),1.25);
            // START REVERSE poses the end; CONTINUE REVERSE spans max(end, clock).
            DirectorPlayback r(0.25,0,2,0);
            close(r.start(10,true),2);check(r.reverse() && r.frames()==0);
            close(*r.tick(12),1.5);
            close(*r.tick(18),0);check(r.active());
            close(*r.tick(19),-0.25);check(!r.active() && !r.reverse()); // pose below start ends it
            r.show(1.5);check(r.resume_reverse(30)==2 && r.reverse());
            close(r.reverse_span(),2);check(r.frames()==2);
            close(*r.tick(32),1);
            close(r.stop(),1);check(!r.reverse() && r.frames()==4);
            {
                // Stop_animation 43B010 in reverse: the clock becomes the pose (M - clock), rounded
                // up to the next field when the grid lies more than 0.01 below it; STOP answers it.
                DirectorPlayback s(0.25,0,4,0);
                s.start(0,true);s.tick(4);                  // clock 1, pose 3
                close(s.stop(),3);check(s.frames()==12 && !s.reverse() && !s.active());
                s.show(1.5);s.set_reverse_span(2.1);s.resume(10,true); // clock 0.6 -> 2 frames (0.5)
                close(s.stop(),1.75);check(s.frames()==7);  // pose 1.6: 6 frames + 0.1 -> 7
            }
            // A clock past the end widens master_time_reverse; poses above end are not drawn.
            r.show(3);check(r.resume_reverse(40)==3);close(r.reverse_span(),3);
            check(!r.tick(42));close(*r.tick(44),2);
            // A stage START REVERSE (45D030) passes the stage's end as master_time_reverse:
            // the director poses its own end, then M - clock; poses above its end are not drawn.
            DirectorPlayback staged(0.25,0,2,0);
            close(staged.start(50,true,4.0),2);close(staged.reverse_span(),4);
            check(!staged.tick(54));                       // clock 1: pose 3 > end
            close(*staged.tick(60),1.5);                    // clock 2.5
            staged.stop();
            // Stage CONTINUE REVERSE (45D0C0) writes the span before Continue_animation.
            staged.show(1);staged.set_reverse_span(4);
            check(staged.resume(70,true)==2);close(staged.reverse_span(),4);check(staged.frames()==12);
        }
        using videlicet::presentation::pause_timeline_frame;
        const std::array back{Pause{27,150}};
        close(pause_timeline_frame(26,1950,101,back),26);
        close(pause_timeline_frame(27,1950,101,back),27);
        close(pause_timeline_frame(174,1950,101,back),27);
        close(pause_timeline_frame(1876,1950,101,back),27);
        close(pause_timeline_frame(1877,1950,101,back),28);
        close(pause_timeline_frame(1950,1950,101,back),101);
        const std::array now{Pause{55,1},Pause{93,1}};
        close(pause_timeline_frame(100,270,107,now),55);
        close(pause_timeline_frame(137,270,107,now),55.5);
        close(pause_timeline_frame(200,270,107,now),93);
        close(pause_timeline_frame(270,270,107,now),107);
        close(pause_timeline_frame(60,80,107,now),60); // no spare time
        close(pause_timeline_frame(60,200,100,std::array{Pause{20,0}}),60);
        rejects([&]{pause_timeline_frame(-1,1950,101,back);});
        rejects([&]{pause_timeline_frame(1,1950,101,std::array{Pause{30,1},Pause{20,1}});});
        DirectorPlayback p(0.04,0,1,0.2);
        check(!p.active() && !p.tick(50));
        close(p.show(0.013),0.013);
        check(p.frames() == 1 && p.show_state() == 1); // rounded 0, then correction
        close(p.timeline(),0.04);
        p.show(0.005); check(p.frames() == 0); // within 0.01: no correction
        p.show(0.4); check(p.show_state() == 0);
        check(p.resume(101) == 2);
        close(*p.tick(102),0.48); // trimmed retrace latch = 100
        check(p.resume(999) == 1); // already playing: no latch reset
        close(p.stop(),0.48);
        check(!p.active());
        check(p.resume(500) == 2);
        close(*p.tick(501),0.52); // stopped time is not accumulated
        close(p.start(600),0);
        close(*p.tick(625),1);
        check(p.active());
        close(*p.tick(626),1.04);
        check(!p.active() && !p.tick(700));
        p.show(1); check(p.show_state() == 2 && p.resume(800) == 3 && p.active());
        p.show(0); check(p.resume(900) == 0);
        check(!p.tick(899)); // counter rollback: latch changes, frames do not
        close(*p.tick(900),0.04);
        p.start(0xfffffffeu);
        close(*p.tick(0),0.08); // counter wrap
        DirectorPlayback delayed(0.02,0.5,1,0);
        delayed.start(0); check(!delayed.tick(10));
        close(*delayed.tick(25),0.5);
        rejects([&]{ p.show(-1); });
        rejects([&]{ p.show(std::numeric_limits<double>::infinity()); });
        rejects([&]{ p.show(1e20); });
        rejects([]{ DirectorPlayback bad(0,0,1,0); });
        std::cout << "Playback tests passed\n";
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
