%% title: Rock: the floor tom beat
%% instructions: The right hand leaves the hi-hat for the floor tom: the sound becomes dark, for a verse or an introduction. A tom gives less help to the stick than a cymbal, so the wrist works more. Goal: 90 % at 115 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 85
    tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl tomfl tomfl <tomfl sn> tomfl | tomfl8 tomfl <tomfl sn> tomfl sn16 sn sn sn tomfl tomfl tomfl tomfl | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s bd s |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd s | bd4 s bd s | bd4 s bd s | bd4 s s2 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    }
  >>
  \layout { }
}
