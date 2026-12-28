%% title: The left foot alone
%% instructions: The left foot has everything to learn: it was only closing the hi-hat. Play the same lines as on the first day with the right one: slow, heavy, with the same sound. It is written on the bottom line of the staff, just under the right one. Do not look for speed here, it is the most useful exercise of this pack. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" } \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" } \repeat volta 4 { cymr4 cymr cymr cymr | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bda2 bda | } \repeat volta 4 { bda4 bda bda bda | } \repeat volta 4 { bda4 bda8 bda bda4 bda8 bda | }
    }
  >>
  \layout { }
}
