%% title: Your first beat
%% instructions: Everything together. If it is too difficult, play first the foot and the snare only, then add the hi-hat. When it works, do not stop: turn around with the repeat bars, with x 2 or x 3. Goal: 90 % at 80 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 4 { hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \textEndMark "x 4" }
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { bd4 s bd s | bd4 s bd s | }
    }
  >>
  \layout { }
}
