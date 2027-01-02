%% title: Half notes
%% instructions: Two hits in each measure, on 1 and 3. Count the four beats aloud, also between the hits. The hands alternate, the right one begins. Goal: 90 % at 100 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 90 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn2_"1" sn2_"3" | sn2_"1" sn2_"3" | sn2 sn2 | sn2 sn2 | \break
    sn2 sn2 | sn2 sn2 | sn2 sn2 | sn2 sn2 |
    \bar "|."
  }
  \layout { }
}
