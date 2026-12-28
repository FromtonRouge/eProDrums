%% title: Study: hard rock song
%% instructions: Introduction on the crash, verse, half-time bridge and a big chorus. Everything comes from the exercises above. Keep some strength for the last chorus, and record yourself: the tempo must be the same at the end. Goal: 90 % at 120 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \numericTimeSignature \time 4/4 \tempo 4 = 100
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | \break
    <sn tomfl>8 <sn tomfl> <sn tomfl> <sn tomfl> sn16 sn sn sn sn sn sn sn | \break
    cymc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | \break
    hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc hhc hhc <hhc sn> hhc | hhc8 hhc <hhc sn> hhc sn16 sn tomh tomh tomml tomml tomfl tomfl | \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | \break
    cymc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | hhc8 hhc hhc hhc <hhc sn> hhc hhc hhc | \break
    sn8 sn16 sn tomh8 tomh16 tomh tomml8 tomml16 tomml tomfl8 tomfl16 tomfl | \break
    cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc4 <cymc sn> cymc <cymc sn> | cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    s1 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 |
    bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s bd8 bd s4 | bd4 s s2 |
    bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s | bd4 s8 bd bd4 s |
    bd4 s s s8 bd | bd4 s s s8 bd | bd4 s s s8 bd |
    s1 |
    bd8 bd s4 bd8 bd s4 | bd8 bd s4 bd8 bd s4 | bd8 bd s4 bd8 bd s4 | bd8 bd s4 bd8 bd s4 | bd1 |
    }
  >>
  \layout { }
}
