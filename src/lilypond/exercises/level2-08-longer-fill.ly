%% title: A fill of two beats
%% instructions: The fill begins on the 3: first on the snare, then with the floor tom, then around all the drums with two hits on each one. The hands always alternate. Goal: 90 % at 90 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 70
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn sn sn sn sn sn sn | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn sn sn sn sn sn sn | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn sn sn tomfl tomfl tomfl tomfl | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn sn sn tomfl tomfl tomfl tomfl | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn tomh tomh tomml tomml tomfl tomfl | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn tomh tomh tomml tomml tomfl tomfl |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s bd8 bd s4 | bd4 s s2 | bd4 s bd8 bd s4 | bd4 s s2 |
    bd4 s bd8 bd s4 | bd4 s s2 | bd4 s bd8 bd s4 | bd4 s s2 |
    bd4 s bd8 bd s4 | bd4 s s2 | bd4 s bd8 bd s4 | bd4 s s2 |
    }
  >>
  \layout { }
}
