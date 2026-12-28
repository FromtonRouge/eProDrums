%% title: Hands, then feet
%% instructions: Fills with the four limbs: two and two, four and four, then in triplets. The hands do R L, the feet do R L. The first hit of the feet is often late: think of them as two more hands. Goal: 90 % at 85 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 60
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | \alternative { \volta 1 { sn16 sn s8 sn16 sn s8 sn16 sn s8 sn16 sn s8 | } \volta 2 { sn16 sn sn sn s4 tomh16 tomh tomh tomh s4 | } } } \break
    \repeat volta 2 { cymr4 <cymr sn> cymr <cymr sn> | \alternative { \volta 1 { \tuplet 3/2 { sn8 sn s } \tuplet 3/2 { tomfl8 tomfl s } \tuplet 3/2 { sn8 tomh s } \tuplet 3/2 { sn8 tomfl s } | } \volta 2 { sn16 tomfl s8 sn16 tomfl s8 tomh16 tomfl s8 sn16 sn s8 | } } } cymc1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | \alternative { \volta 1 { s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | } \volta 2 { s4 bd16 bda bd bda s4 bd16 bda bd bda | } } }
    \repeat volta 2 { bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda bd16 bda bd bda | \alternative { \volta 1 { \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } \tuplet 3/2 { s4 bd8 } | } \volta 2 { s8 bd16 bda s8 bd16 bda s8 bd16 bda s8 bd16 bda | } } } bd1 |
    }
  >>
  \layout { }
}
