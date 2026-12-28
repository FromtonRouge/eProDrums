%% title: The same sound with both feet
%% instructions: Four hits with a foot, then four with the other one, then two and two. Close your eyes: you must not hear when the foot changes. If the left one is softer, lift its beater higher, do not press more. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | } \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" } \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd4 bd bd bd | bda4 bda bda bda | } \repeat volta 4 { bd8 bd bd bd bda bda bda bda | } \repeat volta 4 { bd8 bd bda bda bd bd bda bda | }
    }
  >>
  \layout { }
}
