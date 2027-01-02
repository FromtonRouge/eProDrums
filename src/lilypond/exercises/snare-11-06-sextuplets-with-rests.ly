%% title: Sextuplets with rests
%% instructions: The beginning is silent. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \tuplet 6/4 { r8 sn16^"&" sn sn^"a" sn } \tuplet 6/4 { sn16^"2" sn sn^"&" sn sn^"a" sn } \tuplet 6/4 { r16 sn sn^"&" sn sn^"a" sn } sn4^"4" | sn4^"1" \tuplet 6/4 { r16 sn sn^"&" sn sn^"a" sn } \tuplet 6/4 { r16 sn sn^"&" sn sn^"a" sn } \tuplet 6/4 { r8 sn16^"&" sn sn^"a" sn } | \break
    sn8 sn r8 \tuplet 3/2 { sn16 sn sn } r8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { r16 sn sn sn sn sn } | \tuplet 6/4 { r16 sn sn sn sn sn } sn8 sn \tuplet 6/4 { r8 sn16 sn sn sn } \tuplet 6/4 { r8 sn16 sn sn sn } | \break
    \tuplet 6/4 { r8 sn16 sn sn sn } sn4 \tuplet 6/4 { r8 sn16 sn sn sn } \tuplet 6/4 { r16 sn sn sn sn sn } | r8 \tuplet 3/2 { sn16 sn sn } \tuplet 6/4 { r8 sn16 sn sn sn } r8 \tuplet 3/2 { sn16 sn sn } sn8 sn | \break
    \tuplet 6/4 { r16 sn sn sn sn sn } r8 \tuplet 3/2 { sn16 sn sn } sn4 r8 \tuplet 3/2 { sn16 sn sn } | \tuplet 6/4 { sn16 sn sn sn sn sn } \tuplet 6/4 { r8 sn16 sn sn sn } sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
