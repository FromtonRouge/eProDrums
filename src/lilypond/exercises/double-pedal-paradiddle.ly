%% title: Paradiddle with the feet
%% instructions: R L R R, L R L L: you know it with the hands, now the feet learn it. It teaches each foot to follow the other one, and to play twice. The accent is on the first note of each group. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bd bda bd bda bda | bd8 bda bd bd bda bd bda bda |
    bd8 bda bd bd bda bd bda bda | bd8 bda bd bd bda bd bda bda |
    bd16 bda bd bd bda16 bd bda bda bd16 bda bd bd bda16 bd bda bda | bd16 bda bd bd bda16 bd bda bda bd16 bda bd bd bda16 bd bda bda |
    bd16 bda bd bd bda16 bd bda bda bd16 bda bd bd bda16 bd bda bda | bd16 bda bd bd bda16 bd bda bda bd16 bda bd bd bda16 bd bda bda |
    }
  >>
  \layout { }
}
