%% title: Two, three, four
%% instructions: Eighth notes, triplets, sixteenth notes: two, three, then four hits for one beat. The click never moves. The hands alternate, the right one begins. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 75 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"1" sn16^"2" sn^"e" sn^"&" sn^"a" \tuplet 3/2 { sn8^"3" sn^"&" sn^"a" } sn8^"4" sn^"&" | sn16^"1" sn^"e" sn^"&" sn^"a" sn8^"2" sn^"&" sn4^"3" \tuplet 3/2 { sn8^"4" sn^"&" sn^"a" } | sn8 sn \tuplet 3/2 { sn8 sn sn } sn16 sn sn sn sn16 sn sn sn | \tuplet 3/2 { sn8 sn sn } sn4 \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } | \break
    sn16 sn sn sn sn16 sn sn sn sn8 sn sn16 sn sn sn | \tuplet 3/2 { sn8 sn sn } \tuplet 3/2 { sn8 sn sn } sn16 sn sn sn sn4 | sn16 sn sn sn sn4 sn16 sn sn sn \tuplet 3/2 { sn8 sn sn } | \tuplet 3/2 { sn8 sn sn } sn8 sn \tuplet 3/2 { sn8 sn sn } sn4 |
    \bar "|."
  }
  \layout { }
}
