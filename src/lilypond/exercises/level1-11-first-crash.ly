%% title: A crash on the 1
%% instructions: The crash replaces the hi-hat on the first beat, always with the bass drum. The hand comes back at once: the next hi-hat hit must not be late. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 65
    \repeat volta 3 { cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 3" } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 3 { bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s | } bd1 |
    }
  >>
  \layout { }
}
