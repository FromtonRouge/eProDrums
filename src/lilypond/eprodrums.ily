%% Read by LilyPond before each score drawn in eProDrums (option -dinclude-settings).
%%
%% The score is not changed, but:
%% - each note, bar line and staff has an id in the SVG file, to find it in the drawing
%% - the file eprodrums.notes describes what must be played
%%
%% The moments are in whole notes, as they are drawn: the repeats are written once.
%%   music                     beginning of the notes of a score, then its "written" lines
%%   written <moment> <index> <0, or the length since the drawing of a percent repeat> <1 for a grace note> <drum> <articulations>...
%%   length <moment>
%%   score                     beginning of the drawing of a score, then the other lines
%%   signature <moment> <beat count> <beat unit>
%%   tempo <moment> <quarter notes per minute>
%%   pickup <length of the first measure, only if it is not complete>
%%   note <index> <moment>     a drawn note
%%   bar <moment>
%%   repeat <moment> start <count>
%%   repeat <moment> end <count of returns>
%%   repeat <moment> alternative <-1 for the first one, 1 after the last one, 0 between them> <passes>...
%%   repeat <moment> segno | coda | fine
%%   repeat <moment> dal-segno <count of returns>

#(define epd-port (open-output-file "eprodrums.notes"))
#(define epd-count 0)
#(define (epd-print . values)
   (for-each (lambda (value) (display value epd-port) (display " " epd-port)) values)
   (newline epd-port)
   (force-output epd-port))
#(define (epd-main moment) (exact->inexact (ly:moment-main moment)))
#(define (epd-now context) (epd-main (ly:context-current-moment context)))
#(define (epd-set-id! grob id)
   (ly:grob-set-property! grob 'output-attributes (list (cons 'id id))))

%% Number of a note, kept in all its repeats
#(set-object-property! 'epd-index 'music-type? integer?)
#(set-object-property! 'epd-index 'music-doc "Index of a note for eProDrums")

#(define (epd-length music) (ly:moment-main (ly:music-length music)))

#(define (epd-articulations note)
   (map (lambda (event) (ly:music-property event 'articulation-type (ly:music-property event 'name)))
        (ly:music-property note 'articulations '())))

%% @param shift Between the drawing and the first drawing of the note: the percent repeats are not drawn again
#(define (epd-walk music start shift grace)
   (let ((element (ly:music-property music 'element))
         (elements (ly:music-property music 'elements)))
     (cond
      ((music-is-of-type? music 'note-event)
       (apply epd-print "written" (exact->inexact start) (ly:music-property music 'epd-index -1) (exact->inexact shift)
              (if grace 1 0) (ly:music-property music 'drum-type "none") (epd-articulations music)))
      ((music-is-of-type? music 'percent-repeated-music)
       (let ((length (epd-length element)))
         (for-each (lambda (i) (epd-walk element (+ start (* i length)) (+ shift (* i length)) grace))
                   (iota (ly:music-property music 'repeat-count 1)))))
      ((music-is-of-type? music 'tremolo-repeated-music) ; A roll is only one note
       (epd-walk element start shift grace))
      ((or (music-is-of-type? music 'simultaneous-music) (music-is-of-type? music 'event-chord))
       (for-each (lambda (m) (epd-walk m start shift grace)) elements))
      (else
       (let ((grace (or grace (music-is-of-type? music 'grace-music))))
         (if (ly:music? element) (epd-walk element start shift grace))
         (fold (lambda (m time) (epd-walk m time shift grace) (+ time (epd-length m)))
               (if (ly:music? element) (+ start (epd-length element)) start) ; The endings are after the repeated part
               elements))))))

%% Writes the notes of \repeat unfold as many times as they are drawn: each one has its own number
#(define (epd-unfold music)
   (music-map
    (lambda (m)
      (if (music-is-of-type? m 'unfolded-repeated-music)
          (let* ((element (ly:music-property m 'element))
                 (endings (ly:music-property m 'elements))
                 (count (ly:music-property m 'repeat-count 1))
                 (ending-count (length endings)))
            (make-sequential-music
             (append-map
              (lambda (i)
                (append
                 (if (ly:music? element) (list (ly:music-deep-copy element)) '())
                 (if (null? endings) '()
                     (list (ly:music-deep-copy (list-ref endings (max 0 (- i (- count ending-count)))))))))
              (iota count))))
          m))
    music))

#(define (epd-read-music music)
   (let ((music (epd-unfold (ly:music-deep-copy music)))) ; The same variable can be used several times
     (for-some-music
      (lambda (m)
        (if (music-is-of-type? m 'note-event)
            (begin
              (set! epd-count (1+ epd-count))
              (ly:music-set-property! m 'epd-index epd-count)))
        #f)
      music)
     (epd-print "music")
     (epd-walk music 0 0 #f)
     (epd-print "length" (exact->inexact (epd-length music)))
     music))

#(set! toplevel-music-functions (cons epd-read-music toplevel-music-functions))

#(define (epd-engraver context)
   (let ((first #t))
     (make-engraver
      ((initialize engraver) (epd-print "score"))
      (listeners
       ((volta-repeat-start-event engraver event)
        (epd-print "repeat" (epd-now context) "start" (ly:event-property event 'repeat-count 1)))
       ((volta-repeat-end-event engraver event)
        (epd-print "repeat" (epd-now context) "end" (ly:event-property event 'return-count 0)))
       ((alternative-event engraver event)
        (apply epd-print "repeat" (epd-now context) "alternative" (ly:event-property event 'alternative-dir 0)
               (ly:event-property event 'volta-numbers '())))
       ((segno-mark-event engraver event) (epd-print "repeat" (epd-now context) "segno"))
       ((coda-mark-event engraver event) (epd-print "repeat" (epd-now context) "coda"))
       ((fine-event engraver event) (epd-print "repeat" (epd-now context) "fine"))
       ((dal-segno-event engraver event)
        (epd-print "repeat" (epd-now context) "dal-segno" (ly:event-property event 'return-count 0)))
       ((time-signature-event engraver event)
        (let ((fraction (ly:event-property event 'fraction (ly:event-property event 'time-signature '()))))
          (if (pair? fraction)
              (epd-print "signature" (epd-now context) (car fraction) (cdr fraction)))))
       ((tempo-change-event engraver event)
        (let ((count (ly:event-property event 'metronome-count))
              (unit (ly:event-property event 'tempo-unit)))
          (if (and (ly:duration? unit) (or (number? count) (pair? count)))
              (epd-print "tempo" (epd-now context)
                         (exact->inexact (* 4 (if (pair? count) (car count) count) (ly:moment-main (ly:duration->moment unit)))))))))
      ((process-music engraver)
       (if first
           (let ((position (ly:context-property context 'measurePosition ZERO-MOMENT)))
             (set! first #f)
             (if (< (ly:moment-main position) 0)
                 (epd-print "pickup" (exact->inexact (- (ly:moment-main position))))))))
      (acknowledgers
       ((note-head-interface engraver grob source)
        (let ((index (ly:event-property (ly:grob-property grob 'cause) 'epd-index)))
          (if (integer? index) ; Not in a score which is only a legend
              (begin
                (epd-set-id! grob (format #f "note~a" index))
                (epd-print "note" index (epd-now context))))))
       ((bar-line-interface engraver grob source)
        (epd-set-id! grob (format #f "bar~a" (epd-now context)))
        (epd-print "bar" (epd-now context)))
       ((staff-symbol-interface engraver grob source)
        (epd-set-id! grob "staff"))))))

\layout {
  \context {
    \Score
    \consists #epd-engraver
  }
}

%% A page as high as the score: the window scrolls. A score with its own \paper keeps it
\paper {
  indent = 0
  paper-width = 200\mm
  line-width = 186\mm
  left-margin = 7\mm
  top-margin = 3\mm
  bottom-margin = 3\mm
  tagline = ##f
  page-breaking = #ly:one-page-breaking
}
