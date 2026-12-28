%% title: Rests: do not play
%% instructions: The sign which looks like a small lightning is a rest of one beat: nobody plays, but the time goes on. Continue to count aloud: you also say the number of the rests. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4_"1" r_"2" sn_"3" r_"4" | sn4_"1" r_"2" sn_"3" r_"4" | sn4_"1" sn_"2" sn_"3" r_"4" | sn4_"1" sn_"2" sn_"3" r_"4" | \break
    sn4_"1" r_"2" r_"3" r_"4" | sn4_"1" r_"2" r_"3" r_"4" | sn4_"1" r_"2" sn_"3" r_"4" | sn4_"1" sn_"2" sn_"3" r_"4" |
    \bar "|."
  }
  \layout { }
}
