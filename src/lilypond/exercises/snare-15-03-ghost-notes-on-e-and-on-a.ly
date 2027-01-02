%% title: Ghost notes on e and on a
%% instructions: The left hand is soft, the right one is normal. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" sn16_"2" \ghost sn_"e" sn_"&" \ghost sn_"a" sn16_"3" sn_"e" sn_"&" sn_"a" sn16_"4" \ghost sn_"e" sn_"&" sn_"a" | sn16_"1" \ghost sn_"e" sn_"&" sn_"a" sn16_"2" sn_"e" sn_"&" sn_"a" sn16_"3" sn_"e" sn_"&" \ghost sn_"a" sn4_"4" | \break
    sn4 sn16 \ghost sn sn \ghost sn sn16 \ghost sn sn \ghost sn sn16 \ghost sn sn sn | sn16 \ghost sn sn sn sn16 sn sn \ghost sn sn16 sn sn \ghost sn sn4 | \break
    sn16 \ghost sn sn \ghost sn sn4 sn16 \ghost sn sn sn sn16 \ghost sn sn \ghost sn | sn16 sn sn \ghost sn sn16 \ghost sn sn sn sn4 sn16 sn sn \ghost sn | \break
    sn16 \ghost sn sn \ghost sn sn16 sn sn \ghost sn sn16 \ghost sn sn \ghost sn sn4 | sn16 sn sn sn sn16 \ghost sn sn sn sn16 \ghost sn sn sn sn4 |
    \bar "|."
  }
  \layout { }
}
