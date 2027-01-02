%% title: Eighth notes
%% instructions: Two hits for each beat: count 1 & 2 & 3 & 4 &. Both are as loud. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn8_"1" sn_"&" sn8_"2" sn_"&" sn8_"3" sn_"&" sn8_"4" sn_"&" | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn | \break
    sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn | sn8 sn sn8 sn sn8 sn sn8 sn |
    \bar "|."
  }
  \layout { }
}
