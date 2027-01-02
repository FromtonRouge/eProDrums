%% title: Bossa nova
%% instructions: The left stick lies on the snare and hits its rim (cross-stick), the ride never stops, the foot plays long, short. The fills are soft, with the sound of the toms, and without any crash. Goal: 90 % at 130 bpm.
\version "2.24.0"
\score {
  \new DrumStaff <<
    \new DrumVoice \drummode {
    \voiceOne \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 100
    \repeat volta 4 { \oneVoice \stemUp r8 sn16 sn tomh8 r r tomfl16 tomfl sn4 \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { <cymr ss>8 cymr cymr <cymr ss> cymr cymr <cymr ss> cymr | cymr8 cymr <cymr ss> cymr cymr <cymr ss> cymr cymr | <cymr ss>8 cymr cymr <cymr ss> cymr cymr <cymr ss> cymr | \oneVoice \stemUp r8 sn16 sn tomh8 r r tomfl16 tomfl sn4 \voiceOne | } \break
    \repeat volta 4 { \oneVoice \stemUp sn8 r16 sn tomh8 tomh r8 tomfl r8 sn \voiceOne | \textEndMark "x 4" } \break
    \repeat volta 2 { <cymr ss>8 cymr cymr <cymr ss> cymr cymr <cymr ss> cymr | cymr8 cymr <cymr ss> cymr cymr <cymr ss> cymr cymr | <cymr ss>8 cymr cymr <cymr ss> cymr cymr <cymr ss> cymr | \oneVoice \stemUp sn8 r16 sn tomh8 tomh r8 tomfl r8 sn \voiceOne | } \break
    <cymr ss>1 |
    \bar "|."
    }
    \new DrumVoice \drummode {
    \voiceTwo
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4. bd8 bd4. bd8 | bd4. bd8 bd4. bd8 | bd4. bd8 bd4. bd8 | s1 | }
    \repeat volta 4 { s1 | }
    \repeat volta 2 { bd4. bd8 bd4. bd8 | bd4. bd8 bd4. bd8 | bd4. bd8 bd4. bd8 | s1 | }
    bd1 |
    }
  >>
  \layout { }
}
