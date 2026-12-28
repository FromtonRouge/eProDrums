%% title: The left foot alone
%% instructions: The left foot has everything to learn: it was only closing the hi-hat. Play the same lines as on the first day with the right one: slow, heavy, with the same sound. It is written on the bottom line of the staff, just under the right one. Do not look for speed here, it is the most useful exercise of this list. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 60
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | \break
    cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr | cymr4 cymr cymr cymr |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bda2 bda | bda2 bda | bda2 bda | bda2 bda |
    bda4 bda bda bda | bda4 bda bda bda | bda4 bda bda bda | bda4 bda bda bda |
    bda4 bda8 bda bda4 bda8 bda | bda4 bda8 bda bda4 bda8 bda | bda4 bda8 bda bda4 bda8 bda | bda4 bda8 bda bda4 bda8 bda |
    }
  >>
  \layout { }
}
