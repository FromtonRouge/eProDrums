%% title: Ghost notes on the click and on &
%% instructions: Now the right hand is soft. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" \ghost sn16_"2" sn_"e" \ghost sn_"&" sn_"a" \ghost sn16_"3" sn_"e" \ghost sn_"&" sn_"a" sn16_"4" sn_"e" sn_"&" sn_"a" | sn16_"1" sn_"e" \ghost sn_"&" sn_"a" sn16_"2" sn_"e" sn_"&" sn_"a" \ghost sn16_"3" sn_"e" sn_"&" sn_"a" sn4_"4" | \break
    sn4 \ghost sn16 sn sn sn sn16 sn sn sn \ghost sn16 sn \ghost sn sn | sn4 \ghost sn16 sn \ghost sn sn \ghost sn16 sn sn sn \ghost sn16 sn sn sn | \break
    \ghost sn16 sn sn sn sn16 sn \ghost sn sn sn16 sn \ghost sn sn sn4 | \ghost sn16 sn \ghost sn sn sn4 sn16 sn \ghost sn sn \ghost sn16 sn \ghost sn sn | \break
    sn4 \ghost sn16 sn sn sn \ghost sn16 sn \ghost sn sn sn16 sn \ghost sn sn | sn16 sn sn sn sn16 sn \ghost sn sn sn4 sn4 |
    \bar "|."
  }
  \layout { }
}
