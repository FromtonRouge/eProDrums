%% title: Three ghost notes of four
%% instructions: Only one normal hit in the beat. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    \ghost sn16_"1" \ghost sn_"e" \ghost sn_"&" sn_"a" \ghost sn16_"2" \ghost sn_"e" \ghost sn_"&" sn_"a" sn16_"3" sn_"e" sn_"&" sn_"a" sn4_"4" | \ghost sn16_"1" sn_"e" \ghost sn_"&" \ghost sn_"a" sn16_"2" sn_"e" sn_"&" sn_"a" \ghost sn16_"3" \ghost sn_"e" sn_"&" \ghost sn_"a" sn4_"4" | \break
    sn4 sn16 \ghost sn \ghost sn \ghost sn sn16 \ghost sn \ghost sn \ghost sn \ghost sn16 \ghost sn \ghost sn sn | \ghost sn16 \ghost sn sn \ghost sn \ghost sn16 \ghost sn sn \ghost sn \ghost sn16 \ghost sn \ghost sn sn sn4 | \break
    sn16 \ghost sn \ghost sn \ghost sn sn4 \ghost sn16 \ghost sn sn \ghost sn sn16 \ghost sn \ghost sn \ghost sn | \ghost sn16 \ghost sn \ghost sn sn \ghost sn16 sn \ghost sn \ghost sn sn4 \ghost sn16 sn \ghost sn \ghost sn | \break
    sn4 \ghost sn16 \ghost sn \ghost sn sn \ghost sn16 sn \ghost sn \ghost sn \ghost sn16 \ghost sn sn \ghost sn | sn16 sn sn sn \ghost sn16 sn \ghost sn \ghost sn \ghost sn16 \ghost sn \ghost sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
