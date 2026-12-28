%% title: Paradiddle with the feet
%% instructions: R L R R, L R L L: you know it with the hands, now the feet learn it. It teaches each foot to follow the other one, and to play twice. The accent is on the first note of each group. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { cymr4 cymr cymr cymr | } \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | } \repeat volta 4 { cymr4 <cymr sn> cymr <cymr sn> | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd8 bda bd bd bda bd bda bda | } \repeat volta 2 { bd8 bda bd bd bda bd bda bda | } \repeat volta 4 { bd16 bda bd bd bda16 bd bda bda bd16 bda bd bd bda16 bd bda bda | }
    }
  >>
  \layout { }
}
