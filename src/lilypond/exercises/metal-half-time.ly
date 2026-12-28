%% title: Metal: half-time and double bass
%% instructions: The feet are fast, the hands are slow: only one snare, on the 3. It is the biggest sound of the metal. Listen to the hands to stay calm, the legs follow. Double pedal needed. Goal: 90 % at 110 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    cymr4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | \break
    cymc4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | \break
    cymc4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | \break
    cymc4 cymr <cymr sn> cymr | cymr4 cymr <cymr sn> cymr | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd8 bda bd bda bd bda bd bda | bd8 bda bd bda bd bda bd bda |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  |
    bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda  | bd1 |
    }
  >>
  \layout { }
}
