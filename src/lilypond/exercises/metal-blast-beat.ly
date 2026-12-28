%% title: Metal: first blast beat
%% instructions: The right hand and the right foot play together, and the left hand plays the snare between them. It is only one movement, very small and very relaxed. Never force: the speed comes in months. Goal: 90 % at 100 bpm, then go on 5 by 5.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { <cymr bd>16 sn <cymr bd> sn <cymr bd>4 <cymr bd>16 sn <cymr bd> sn <cymr bd>4 | } \repeat volta 2 { <cymr bd>16 sn <cymr bd> sn <cymr bd>16 sn <cymr bd> sn <cymr bd>4 <cymr bd> | } \repeat volta 4 { <cymr bd>16 sn <cymr bd> sn <cymr bd>16 sn <cymr bd> sn <cymr bd>16 sn <cymr bd> sn <cymr bd>16 sn <cymr bd> sn | \textEndMark "x 4" }
  }
  \layout { }
}
