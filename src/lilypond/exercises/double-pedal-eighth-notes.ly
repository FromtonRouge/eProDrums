%% title: Eighth notes: right, left
%% instructions: The feet walk: R L R L. The right foot is on the click with the ride, the left one is exactly in the middle. Sit a little higher than usual, and keep the back straight: the weight is on the stool, not on the feet. Goal: 90 % at 130 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> | \break
    cymr4 <cymr sn> cymr <cymr sn> | cymr4 <cymr sn> cymr <cymr sn> |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    }
  >>
  \layout { }
}
