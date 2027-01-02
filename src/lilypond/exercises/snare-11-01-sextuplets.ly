%% title: Sextuplets
%% instructions: Six equal hits for one beat: a triplet, two times faster. The right hand is always on the click. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"1" sn4^"2" \tuplet 6/4 { sn16^"3" sn sn^"&" sn sn^"a" sn } \tuplet 6/4 { sn16^"4" sn sn^"&" sn sn^"a" sn } | sn4^"1" \tuplet 6/4 { sn16^"2" sn sn^"&" sn sn^"a" sn } \tuplet 6/4 { sn16^"3" sn sn^"&" sn sn^"a" sn } sn4^"4" | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 | \break
    sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } | \break
    \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { sn16 sn sn sn sn sn } sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
