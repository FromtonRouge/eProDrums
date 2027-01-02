%% title: The very big review
%% instructions: Follow the hands: R is the right one, L the left one. All the rhythms, with the single hits, the doubles, the rolls, the flams, the accents and the ghost notes. Goal: 90 % at 60 bpm.
\version "2.24.0"
\score {
  \new DrumStaff \drummode {
    \autoBreaksOff \numericTimeSignature \time 4/4 \tempo 4 = 50 \override TextScript.font-size = #-1 \override TextScript.staff-padding = #3
    sn4^"R" r16 sn^"L" sn^"R" sn^"L" sn4.^"R" sn8^"L" | sn4.^"R" sn8^"L" sn8^"R" sn^"L" r8 \acciaccatura sn8 sn8^"lR" | \break
    sn8^"L" sn4^"R" sn8^"L" sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"R" r4 | r4 sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn8^"L" sn4^"R" sn8^"L" | \break
    sn16^"R" sn32^"L" sn^"R" sn8^"L" sn8.^"R" sn16^"L" sn8^"R" sn^"L" \ghost sn8^"R" sn^"L"-> | sn16:32^"R" sn:32^"L" sn:32^"R" sn:32^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"L" r4 | \break
    sn8^"R" sn^"L" sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"L" sn16^"R" \ghost sn^"L" sn^"R" \ghost sn^"L" sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"L" | \acciaccatura sn8 sn4^"lR" sn8^"L" sn32^"R" sn^"L" sn^"R" sn^"L" r4 sn16^"R" sn^"L" sn^"L" sn^"R" | \break
    \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn16^"L" sn^"R" sn^"L" sn^"L" sn4^"R" \tuplet 3/2 { sn8^"L" sn4^"R" } | sn16^"L" sn:32^"R" sn:32^"L" sn^"R" sn4^"L" sn16^"R"-> sn^"L" sn^"R" sn^"L"-> sn16^"R" \ghost sn^"L" sn^"R" \ghost sn^"L" | \break
    sn16:32^"R" sn:32^"L" sn:32^"R" sn^"L" \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } \ghost sn8^"L" sn^"R"-> sn4^"L" | sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"R" } \tuplet 3/2 { r8 sn^"L" sn^"R" } sn16^"L" sn^"L" sn^"R" sn^"R" | \break
    r8 \tuplet 3/2 { sn16^"L" sn^"R" sn^"L" } sn8^"R" sn^"L" sn16^"R" sn^"L" sn^"R" sn^"R" sn16^"L" sn:32^"R" sn:32^"L" sn^"R" | sn8^"L" sn16:32^"R" sn:32^"L" r8 \tuplet 3/2 { sn16^"R" sn^"L" sn^"R" } sn8^"L" sn16:32^"R" sn:32^"L" sn8^"R" sn^"L" | \break
    \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } r4 \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn16^"R" sn^"L" sn^"R"-> sn^"L" | \tuplet 3/2 { sn8^"R" sn4^"L" } \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn16^"R" sn^"R" sn^"L" sn^"L" r4 | \break
    sn16^"R" sn^"L" sn^"R" sn^"R" \tuplet 3/2 { sn8^"L"-> \ghost sn^"R" \ghost sn^"L" } sn4^"R" \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } | r8 \acciaccatura sn8 sn8^"lR" sn4^"L" r8 \acciaccatura sn8 sn8^"lR" sn16^"L" sn8^"R" sn16^"L" | \break
    sn16^"R" \ghost sn^"L" sn^"R" \ghost sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } r4 sn8^"R" sn16:32^"L" sn:32^"R" | \tuplet 3/2 { sn8^"L" sn^"R" sn^"L" } sn16^"R" sn^"R" sn^"L" sn^"L" \tuplet 3/2 { sn8^"R" sn4^"L" } sn4^"R" | \break
    sn16:32^"L" sn:32^"R" sn8^"L" r8 sn16^"R" sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } sn8^"R" sn^"L" | sn4^"R" sn16^"L" sn:32^"R" sn8^"L" sn16:32^"R" sn:32^"L" sn8^"R"-> r8 sn^"L"-> | \break
    \tuplet 3/2 { sn8^"R" sn^"L" sn^"L" } sn16^"R" sn^"L" sn^"L" sn^"R" sn8^"L" sn^"R" r8 sn16^"L" sn^"R" | sn8^"L" sn^"R" \acciaccatura sn8 sn8^"rL" sn^"R" sn8^"L" sn32^"R" sn^"L" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"L" | \break
    sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"L" sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"R" sn8^"L" sn^"R" sn8.^"L" sn16^"R" | sn16^"L" sn8^"R" sn16^"L" sn8^"R" sn16^"L" sn^"R" \acciaccatura sn8 sn8^"rL" sn^"R" r4 | \break
    sn8^"L" sn32^"R" sn^"L" sn^"R" sn^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR"-> \ghost sn^"L" \ghost sn^"R" } r16 sn^"L" sn^"R" sn^"L" sn4^"R" | sn16^"L" sn^"L" sn^"R" sn^"R" sn8^"L"-> \ghost sn16^"R" \ghost sn^"L" r4 \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" | \break
    \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"L" sn8^"R" sn^"L" sn16^"R" sn^"L" sn^"R"-> sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"R" | sn16^"L" sn:32^"R" sn8^"L" sn4^"R" sn16:32^"L" sn:32^"R" sn:32^"L" sn^"R" sn16:32^"L" sn:32^"R" sn8^"L"-> | \break
    sn8.^"R" sn16^"L" sn8^"R" sn16:32^"L" sn:32^"R" \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"R" sn8^"L" sn^"R" | sn8^"L" sn^"R" sn16^"L" sn8^"R" sn16^"L" sn8.^"R" sn16^"L" \tuplet 3/2 { r8 sn^"R" sn^"L" } | \break
    sn16^"R" sn^"L" sn^"R" sn^"L" sn16^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn8^"L" sn^"R" | sn8^"L"-> \ghost sn16^"R" \ghost sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } r4 \acciaccatura sn8 sn8^"rL" sn^"R" | \break
    sn4^"L" sn16^"R" sn^"L" sn^"R"-> sn^"L" \tuplet 3/2 { sn8^"R" sn^"L" sn^"R" } sn16^"L"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"L" | sn16:32^"R" sn:32^"L" sn8^"R"-> sn8^"L" sn^"R" \tuplet 3/2 { sn8^"L"-> \ghost sn^"R" \ghost sn^"L" } sn8^"R" sn32^"L" sn^"R" sn^"L" sn^"R" | \break
    \acciaccatura sn8 sn16^"rL"-> \ghost sn^"R" \ghost sn^"L" \ghost sn^"R" sn4^"L" \acciaccatura sn8 sn4^"lR" sn16:32^"L" sn:32^"R" sn:32^"L" sn:32^"R" | \ghost sn8^"L" sn^"R"-> \tuplet 3/2 { r8 sn^"L" sn^"R" } sn8^"L" sn16^"R" sn^"L" sn8^"R" sn^"L" | \break
    \tuplet 6/4 { sn16^"R" sn^"R" sn^"L" sn^"L" sn^"R" sn^"R" } sn16^"L" sn32^"R" sn^"L" sn8^"R" r4 r16 sn^"L" sn^"R" sn^"L" | \tuplet 3/2 { \acciaccatura sn8 sn8^"lR"-> \ghost sn^"L" \ghost sn^"R" } sn8^"L" sn^"R" \acciaccatura sn8 sn16^"rL" sn^"R" sn^"L" sn^"R" \tuplet 3/2 { sn8^"L"-> \ghost sn^"R" \ghost sn^"L" } | \break
    r4 sn16:32^"R" sn:32^"L" sn8^"R"-> sn16^"L" sn:32^"R" sn8^"L" sn16^"R" sn^"L" sn^"R" sn^"L" | r4 sn16^"R" \ghost sn^"L" sn^"R" \ghost sn^"L" sn16:32^"R" sn:32^"L" sn8^"R" sn16^"L"-> sn^"R" sn^"L" sn^"R"-> | \break
    r8 sn^"L"-> sn8^"R" sn^"L" sn16^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"R" sn^"L" sn^"L" } | r8 sn16^"R" sn^"L" r4 sn16^"R"-> \ghost sn^"L" \ghost sn^"R" \ghost sn^"L" \tuplet 6/4 { sn16^"R" sn^"L" sn^"R" sn^"L" sn^"R" sn^"L" } | \break
    r16 sn^"R" sn^"L" sn^"R" \tuplet 6/4 { sn16^"L" sn^"R" sn^"L" sn^"R" sn^"L" sn^"R" } sn4^"L" sn16:32^"R" sn:32^"L" sn8^"R" | r4 \acciaccatura sn8 sn4^"rL" r8 sn16^"R" sn^"L" r8 \tuplet 3/2 { sn16^"R" sn^"L" sn^"R" } | \break
    \tuplet 3/2 { r8 sn^"L" sn^"R" } sn16:32^"L" sn:32^"R" sn8^"L" \tuplet 3/2 { \acciaccatura sn8 sn8^"lR" sn^"L" sn^"R" } r4 | sn16^"L" sn^"R" sn^"R" sn^"L" \acciaccatura sn8 sn16^"lR" sn^"L" sn^"R" sn^"R" sn16^"L" sn8^"R" sn16^"L" sn4^"R" |
    \bar "|."
  }
  \layout { }
}
