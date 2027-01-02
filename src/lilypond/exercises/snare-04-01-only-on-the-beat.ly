%% title: Only on the beat
%% instructions: An eighth note then an eighth rest: it sounds like a quarter note. Learn to know it at first sight. The hands alternate, the right one begins. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 80 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn8_"2" r sn8_"3" sn_"&" sn8_"4" sn_"&" | sn8 r sn4 sn4 sn8 sn | sn8 sn sn8 sn sn8 r sn8 r | sn8 sn sn4 sn8 r sn8 r | \break
    sn8 r sn8 sn sn8 r sn4 | sn8 r sn8 r sn4 sn8 r | sn8 r sn8 r sn8 sn sn8 r | sn8 sn sn8 r sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
