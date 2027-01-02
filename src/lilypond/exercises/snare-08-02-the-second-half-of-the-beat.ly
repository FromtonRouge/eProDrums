%% title: The second half of the beat
%% instructions: Two hits, or only one, after a rest: & a, then a. The hands alternate, the right one begins. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 70 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" r8._"2" sn16_"a" r8._"3" sn16_"a" r8_"4" sn16_"&" sn_"a" | sn8_"1" sn_"&" r8_"2" sn16_"&" sn_"a" r8._"3" sn16_"a" r8._"4" sn16_"a" | r8. sn16 sn4 r8 sn16 sn sn4 | r8 sn16 sn sn8 sn sn4 r8 sn16 sn | \break
    r8. sn16 r8 sn16 sn r8 sn16 sn sn8 sn | r8 sn16 sn r8 sn16 sn sn4 r8. sn16 | r8 sn16 sn r8. sn16 sn8 sn r8. sn16 | r8. sn16 sn8 sn r8. sn16 sn4 |
    \bar "|."
  }
  \layout { }
}
