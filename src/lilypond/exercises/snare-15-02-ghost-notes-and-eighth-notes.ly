%% title: Ghost notes and eighth notes
%% instructions: One normal hit, one soft hit. The rhythm does not move. The hands alternate, the right one begins. Goal: 90 % at 70 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" \ghost sn8_"2" sn_"&" sn8_"3" sn_"&" sn4_"4" | sn8_"1" \ghost sn_"&" sn4_"2" \ghost sn8_"3" sn_"&" sn8_"4" sn_"&" | \break
    \ghost sn8 sn \ghost sn8 sn sn4 \ghost sn8 sn | sn8 \ghost sn sn8 sn sn8 \ghost sn sn8 \ghost sn | \break
    \ghost sn8 sn sn8 \ghost sn sn8 \ghost sn sn4 | sn8 \ghost sn sn8 sn \ghost sn8 sn \ghost sn8 sn | \break
    sn4 sn8 \ghost sn \ghost sn8 sn sn8 \ghost sn | \ghost sn8 sn sn8 \ghost sn \ghost sn8 sn sn4 |
    \bar "|."
  }
  \layout { }
}
